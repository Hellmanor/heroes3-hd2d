// h3rt ray tracing (DXR 1.1 inline ray queries). The scene is the frame's own triangles in view space (landscape,
// models, the sea, people as cards turned to the sun with an alpha mask from their sprite), traced from the game's
// G-buffer: sun shadows over the whole view, ambient occlusion, one bounce of sunlight, reflections on the water.
// History is reprojected with the game's motion vectors. MIT licence.

struct Trace { // = H3rtTrace
	float4 proj;      // cx, cy, fx, fy
	float2 game;      // game size (px)
	float2 render;    // render size (px)
	float4 sun;       // view direction toward the sun, w strength
	float4 sun_color; // rgb, w angular radius
	float4 rays;      // toward the sun from p, for shadows: xyz + w p
	uint effects;
	float ao_radius, gi_reach, refl_length;
	int ao_rays, gi_rays, shadow_rays;
	float temporal;
	uint world_tris, card_tris, pics;
	float4 up, sky_horizon, sky_zenith;
};
struct Consts { uint frame, reset; float2 fx; Trace rt; };

RaytracingAccelerationStructure scene : register(t0);
Texture2D<float4> geom : register(t1);    // view normal xyz, view depth w
Texture2D<float4> albedo : register(t2);  // colour, a class / 9
Texture2D<float2> motion : register(t3);  // render px to last frame (y down)
Texture2D<float4> prev0 : register(t4);   // last frame: sun, ao, reflection hit, depth
Texture2D<float4> prev1 : register(t5);   // bounced light
Texture2D<float4> prev2 : register(t6);   // reflected light
ByteAddressBuffer pos : register(t7);     // 9 floats per triangle
StructuredBuffer<uint> color : register(t8);
StructuredBuffer<uint> info : register(t9);
StructuredBuffer<uint> masks : register(t10);
StructuredBuffer<Consts> Kb : register(t11);
StructuredBuffer<uint> thumbs : register(t12);
RWTexture2D<float4> cur0 : register(u1);
RWTexture2D<float4> cur1 : register(u2);
RWTexture2D<float4> cur2 : register(u3);
RWTexture2D<unorm float4> outSun : register(u4);
RWTexture2D<float4> outGI : register(u5);
RWTexture2D<float4> outRefl : register(u6);
SamplerState lin : register(s0);

static Consts K;
static uint seed;
float rnd()
{
	seed = seed * 747796405u + 2891336453u;
	uint w = ((seed >> ((seed >> 28u) + 4u)) ^ seed) * 277803737u;
	return float((w >> 22u) ^ w) / 4294967296.0;
}
float3 unpack(uint c) { return float3(c & 255, (c >> 8) & 255, (c >> 16) & 255) / 255.0; }
float3 vertex(uint tri, uint k) { return asfloat(pos.Load3((tri * 9 + k * 3) * 4)); }
float3 tri_normal(uint tri)
{
	float3 a = vertex(tri, 0), b = vertex(tri, 1), c = vertex(tri, 2);
	return normalize(cross(b - a, c - a));
}
void basis(float3 n, out float3 t, out float3 b)
{
	t = normalize(abs(n.y) < 0.99 ? cross(n, float3(0, 1, 0)) : cross(n, float3(1, 0, 0)));
	b = cross(n, t);
}
float3 cosine_dir(float3 n)
{
	float u = rnd(), v = rnd(), r = sqrt(u), a = 6.2831853 * v;
	float3 t, b;
	basis(n, t, b);
	return normalize(t * (r * cos(a)) + b * (r * sin(a)) + n * sqrt(max(0, 1 - u)));
}
float3 cone_dir(float3 d, float radius)
{
	float u = rnd(), v = rnd(), r = radius * sqrt(u), a = 6.2831853 * v;
	float3 t, b;
	basis(d, t, b);
	return normalize(d + t * (r * cos(a)) + b * (r * sin(a)));
}

// a sprite's card: a piece of it (quads: (bl, br, tr) and (bl, tr, tl)); where in the whole the hit is
float2 card_uv(uint tri, float2 bary)
{
	uint i = info[tri], c = color[tri];
	float2 q = (i & 0x40000000u) ? float2(bary.x, bary.x + bary.y) : float2(bary.x + bary.y, bary.y);
	return (q + float2(c & 255, c >> 8 & 255)) / float2(c >> 16 & 255, c >> 24);
}
bool card_solid(uint prim, float2 bary)
{
	uint tri = K.rt.world_tris + prim;
	float2 st = card_uv(tri, bary);
	uint x = min(uint(st.x * 64), 63u), y = min(uint(st.y * 64), 63u);
	return (masks[(info[tri] & 0xffffu) * 128 + y * 2 + (x >> 5)] >> (x & 31)) & 1;
}
// what a hit triangle looks like: its colour, or the sprite's there
float3 surface(uint tri, float2 bary)
{
	uint i = info[tri];
	if (tri < K.rt.world_tris) return unpack(color[tri]);
	float2 st = saturate(card_uv(tri, bary)) * float2(8, 16) - 0.5;
	int2 a = (int2)floor(st);
	float2 f = st - a;
	float4 s = 0;
	for (int k = 0; k < 4; k++) {
		int2 q = clamp(a + int2(k & 1, k >> 1), 0, int2(7, 15));
		uint t = thumbs[(i & 0xffffu) * 128 + q.y * 8 + q.x];
		s += float4(unpack(t), 1) * (t >> 24) / 255.0 * ((k & 1) ? f.x : 1 - f.x) * ((k >> 1) ? f.y : 1 - f.y);
	}
	return s.a > 0.02 ? s.rgb / s.a : 0.3;
}

bool occluded(float3 o, float3 d, float tmax)
{
	RayQuery<RAY_FLAG_ACCEPT_FIRST_HIT_AND_END_SEARCH | RAY_FLAG_SKIP_PROCEDURAL_PRIMITIVES> q;
	RayDesc r = { o, 0.0, d, tmax };
	q.TraceRayInline(scene, 0, 0xFF, r);
	while (q.Proceed())
		if (card_solid(q.CandidatePrimitiveIndex(), q.CandidateTriangleBarycentrics()))
			q.CommitNonOpaqueTriangleHit();
	return q.CommittedStatus() == COMMITTED_TRIANGLE_HIT;
}

bool closest(float3 o, float3 d, float tmax, out float t, out uint tri, out float2 bary)
{
	RayQuery<RAY_FLAG_SKIP_PROCEDURAL_PRIMITIVES> q;
	RayDesc r = { o, 0.0, d, tmax };
	q.TraceRayInline(scene, 0, 0xFF, r);
	while (q.Proceed())
		if (card_solid(q.CandidatePrimitiveIndex(), q.CandidateTriangleBarycentrics()))
			q.CommitNonOpaqueTriangleHit();
	t = tmax, tri = 0, bary = 0;
	if (q.CommittedStatus() != COMMITTED_TRIANGLE_HIT)
		return false;
	t = q.CommittedRayT(), bary = q.CommittedTriangleBarycentrics();
	tri = q.CommittedGeometryIndex() == 0 ? q.CommittedPrimitiveIndex() : K.rt.world_tris + q.CommittedPrimitiveIndex();
	return true;
}

float3 to_sun(float3 p) { return normalize(K.rt.rays.xyz + K.rt.rays.w * p); }

// sunlight arriving at a surface (shadowed), for bounces and reflections
float3 sunlit(float3 p, float3 n)
{
	float ndl = dot(n, K.rt.sun.xyz);
	if (ndl <= 0)
		return 0;
	return occluded(p + n * 2.0, to_sun(p), 1e6) ? 0 : K.rt.sun_color.rgb * K.rt.sun.w * ndl;
}

[numthreads(8, 8, 1)]
void trace(uint2 id : SV_DispatchThreadID)
{
	K = Kb[0];
	if (any(id >= (uint2)K.fx))
		return;
	const Trace R = K.rt;
	float4 g = geom[id];
	float z = g.w;
	float2 uv = (id + 0.5) / K.fx;
	if (z <= 0) { // sky, interface
		cur0[id] = float4(1, 1, 0, 0), cur1[id] = 0, cur2[id] = 0;
		outSun[id] = 1, outGI[id] = float4(0, 0, 0, 1), outRefl[id] = 0;
		return;
	}
	seed = (id.x * 1973u + id.y * 9277u + K.frame * 26699u) | 1u;
	float3 n = normalize(g.xyz);
	float2 gp = uv * R.game - 0.5;
	float3 p = float3((gp.x - R.proj.x) * z / R.proj.z, (R.proj.y - gp.y) * z / R.proj.w, z);
	uint cls = (uint)round(albedo[id].a * 9);
	float3 o = p + n * (1.0 + z * 0.0015);
	if (cls == 4) // water: lift origin along flat up normal so steep FFT wave normals never dip into the sea plane
		o = p + R.up.xyz * (1.5 + z * 0.0015);
	else if (cls == 3) // sprites face the camera, their casters the sun: start past them
		o = p + to_sun(p) * (length(g.xyz) - 1.0);
	// the landscape is traced as flat pieces of the smooth surface that is drawn: across a hollow they pass above it, and
	// every ray from below them would be blocked. Start on top of them
	float up;
	uint piece;
	float2 bc;
	float3 rise = cls == 3 ? R.up.xyz : n; // (nor may a sprite's lowest rows, flat on the ground, lie under a slope)
	if ((cls == 1 || cls == 3) && closest(p, rise, 48, up, piece, bc) && piece < R.world_tris && dot(tri_normal(piece), rise) > 0.5)
		o += rise * up;

	float sun = 1;
	if ((R.effects & 1) && R.shadow_rays > 0 && (cls == 3 || dot(n, R.sun.xyz) > -0.05)) {
		// 4-sector stratified sun disk with R2 low-discrepancy temporal offset cuts single-frame penumbra speckle before DLSS 5.
		int srays = max(R.shadow_rays, 4);
		float3 st, sb, ts = to_sun(p);
		basis(ts, st, sb);
		uint pseed = (id.x * 1973u + id.y * 9277u) | 1u;
		float base_a = 6.2831853 * frac(float(pseed & 65535u) / 65536.0 + float(K.frame & 1023u) * 0.61803399);
		float base_u = frac(float((pseed >> 16u) & 65535u) / 65536.0 + float(K.frame & 1023u) * 0.75487766);
		float hits = 0;
		for (int i = 0; i < srays; i++) {
			float u = (float(i) + frac(base_u + float(i) * 0.56984029)) / float(srays);
			float a = base_a + 6.2831853 * float(i) / float(srays);
			float r = R.sun_color.w * sqrt(u);
			float3 sd = normalize(ts + st * (r * cos(a)) + sb * (r * sin(a)));
			hits += occluded(o, sd, 1e6) ? 1 : 0;
		}
		sun = 1 - hits / srays;
	}
	float ao = 1;
	if ((R.effects & 2) && R.ao_rays > 0) {
		float occ = 0;
		for (int i = 0; i < R.ao_rays; i++) {
			float t;
			uint tri;
			if (closest(o, cosine_dir(n), R.ao_radius, t, tri, bc))
				occ += 1 - t / R.ao_radius;
		}
		ao = 1 - occ / R.ao_rays;
	}
	float3 gi = 0;
	if ((R.effects & 4) && R.gi_rays > 0) {
		for (int i = 0; i < R.gi_rays; i++) {
			float3 d = cosine_dir(n);
			float t;
			uint tri;
			if (closest(o, d, R.gi_reach, t, tri, bc)) {
				float3 hn = tri_normal(tri);
				if (dot(hn, d) > 0)
					hn = -hn;
				gi += surface(tri, bc) * sunlit(o + d * t, hn) * (1 - t / R.gi_reach);
			}
		}
		gi /= R.gi_rays;
	}
	float3 refl = 0;
	float rhit = 0;
	if ((R.effects & 8) && cls == 4) {
		// Smooth high-frequency FFT wave normals toward up so reflection rays don't jitter wildly across reefs/sky.
		float3 rn = normalize(lerp(n, R.up.xyz, 0.52));
		float3 d = reflect(normalize(p), rn);
		float dup = dot(d, R.up.xyz);
		if (dup < 0.02)
			d = normalize(d + R.up.xyz * (0.02 - dup));
		float t;
		uint tri;
		float3 sky = lerp(R.sky_horizon.rgb, R.sky_zenith.rgb, sqrt(saturate(dot(d, R.up.xyz))));
		if (closest(o, d, R.refl_length, t, tri, bc)) {
			float3 hn = tri_normal(tri);
			if (dot(hn, d) > 0)
				hn = -hn;
			float far = smoothstep(0.7, 1.0, t / R.refl_length);
			float3 lit = tri >= R.world_tris ? R.sun_color.rgb * R.sun.w * 0.5 : sunlit(o + d * t, hn); // (a sprite's front lies on its own back)
			refl = lerp(surface(tri, bc) * (0.45 * R.sky_zenith.w + 0.6 * lit), sky, far);
			rhit = 1 - far;
		} else
			refl = sky;
	}

	// history: where this point was last frame
	float2 mv = motion.SampleLevel(lin, uv, 0) / R.render;
	float2 puv = uv + mv;
	int2 dim = (int2)K.fx;
	bool nearWater = cls == 4;
	if (!nearWater) {
		int2 iid = (int2)id;
		nearWater = (uint)round(albedo[int2(min(iid.x + 1, dim.x - 1), iid.y)].a * 9) == 4
			|| (uint)round(albedo[int2(max(iid.x - 1, 0), iid.y)].a * 9) == 4
			|| (uint)round(albedo[int2(iid.x, min(iid.y + 1, dim.y - 1))].a * 9) == 4
			|| (uint)round(albedo[int2(iid.x, max(iid.y - 1, 0))].a * 9) == 4;
	}
	float tol = nearWater ? 0.15 : 0.09;
	float w = 1.0, wRefl = 1.0;
	float4 h0 = 0, h1 = 0, h2 = 0;
	if (!K.reset && all(puv > 0) && all(puv < 1)) {
		h0 = prev0.SampleLevel(lin, puv, 0), h1 = prev1.SampleLevel(lin, puv, 0), h2 = prev2.SampleLevel(lin, puv, 0);
		float dz = h0.w > 0 ? abs(h0.w - z) / max(z, 1e-3) : 1e6;
		// Bilinear depth blending across reef/water/sky edges causes false history rejections under jitter; try nearest texel.
		if (dz > tol) {
			int2 pid = clamp((int2)floor(puv * K.fx), int2(0, 0), dim - 1);
			float4 n0 = prev0[pid];
			float ndz = n0.w > 0 ? abs(n0.w - z) / max(z, 1e-3) : 1e6;
			if (ndz < dz)
				h0 = n0, h1 = prev1[pid], h2 = prev2[pid], dz = ndz;
		}
		if (h0.w > 0 && dz < tol * 2.0) {
			float speed = length(mv * R.render);
			float calm = lerp(min(R.temporal, 0.07), R.temporal, smoothstep(0.25, 1.5, speed));
			float ramp = smoothstep(tol * 0.55, tol * 2.0, dz);
			w = lerp(calm, 0.60, ramp);
			wRefl = cls == 4 ? lerp(min(calm, 0.06), 0.65, ramp) : w;
		}
	}
	float4 c0 = float4(lerp(h0.x, sun, w), lerp(h0.y, ao, w), lerp(h0.z, rhit, wRefl), z);
	float4 c1 = float4(lerp(h1.rgb, gi, w), 1);
	float4 c2 = float4(lerp(h2.rgb, refl, wRefl), 1);
	cur0[id] = c0, cur1[id] = c1, cur2[id] = c2;
}

// 3x3 depth-, normal-, and class-aware bilateral denoise from cur history (bound via prev0..2 SRVs) to outSun/outGI/outRefl.
// Keeps temporal history unfiltered so repeated frames never drift/blur, while removing single-frame speckle before DLSS 5.
[numthreads(8, 8, 1)]
void denoise(uint2 id : SV_DispatchThreadID)
{
	K = Kb[0];
	if (any(id >= (uint2)K.fx))
		return;
	float4 g = geom[id];
	float z = g.w;
	if (z <= 0) {
		outSun[id] = 1, outGI[id] = float4(0, 0, 0, 1), outRefl[id] = 0;
		return;
	}
	float3 n = normalize(g.xyz);
	uint cls = (uint)round(albedo[id].a * 9);
	int2 dim = (int2)K.fx;
	float4 c0 = prev0[id], c1 = prev1[id], c2 = prev2[id];

	static const float gk[3] = { 0.5, 1.0, 0.5 };
	float sumSun = 0, wSun = 0;
	float sumAO = 0, wGI = 0;
	float3 sumGI = 0;
	float3 sumRefl = 0;
	float sumRhit = 0, wRefl = 0;

	[unroll]
	for (int oy = -1; oy <= 1; oy++) {
		[unroll]
		for (int ox = -1; ox <= 1; ox++) {
			int2 q = clamp((int2)id + int2(ox, oy), int2(0, 0), dim - 1);
			float4 qg = geom[q];
			float qz = qg.w;
			if (qz <= 0) continue;
			uint qcls = (uint)round(albedo[q].a * 9);
			float sp = gk[ox + 1] * gk[oy + 1];
			float dz = abs(qz - z) / max(z, 1.0);
			bool bothWater = (cls == 4 && qcls == 4);
			float wz = exp(-dz * dz * (bothWater ? 250.0 : 600.0));
			float3 qn = normalize(qg.xyz);
			float wn = bothWater ? 1.0 : pow(saturate(dot(n, qn)), 4.0);
			float4 p0 = prev0[q];
			float4 p1 = prev1[q];

			float wcSun = qcls == cls ? 1.0 : (((cls == 4) != (qcls == 4)) ? 0.15 : 0.25);
			float ws = sp * wz * (bothWater ? 1.0 : lerp(0.35, 1.0, wn)) * wcSun;
			sumSun += p0.x * ws;
			wSun += ws;

			float wcGI = qcls == cls ? 1.0 : 0.10;
			float wg = sp * wz * wn * wcGI;
			sumAO += p0.y * wg;
			sumGI += p1.rgb * wg;
			wGI += wg;

			if (bothWater) {
				float wr = sp * wz;
				sumRefl += prev2[q].rgb * wr;
				sumRhit += p0.z * wr;
				wRefl += wr;
			}
		}
	}

	outSun[id] = float4(wSun > 1e-5 ? sumSun / wSun : c0.x, 0, 0, 1);
	outGI[id] = float4(wGI > 1e-5 ? sumGI / wGI : c1.rgb, wGI > 1e-5 ? sumAO / wGI : c0.y);
	outRefl[id] = (cls == 4 && wRefl > 1e-5) ? float4(sumRefl / wRefl, sumRhit / wRefl) : float4(c2.rgb, c0.z);
}
