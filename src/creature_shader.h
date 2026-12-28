#pragma once
// The first dispatch estimates local displacement in both directions once per pair.
// The second resamples the two premultiplied images at the requested time.
static const char* CREATURE_CS = R"(#version 460 core
layout(local_size_x = 8, local_size_y = 8) in;
layout(binding = 8) uniform sampler2DArray u_atlas;
layout(binding = 10) uniform sampler2DArray u_flow;
layout(rgba16f, binding = 0) writeonly uniform image2D flowOut;
layout(rgba8, binding = 1) writeonly uniform image2D poseOut;
uniform ivec3 src[2]; // atlas x,y,layer
uniform ivec4 crop[2]; // top left in common canvas, width and height
uniform ivec2 size;
uniform int layer;
uniform int rim;
uniform vec2 hub;
uniform float blade;
uniform float phase; // zero for motion estimation

vec4 pixel(int i, vec2 p) {
	vec2 q = p - vec2(crop[i].xy);
	// Fade the half-texel at each crop edge against transparent black.
	vec2 coverage = clamp(min(q, vec2(crop[i].zw) - q) + 0.5, 0.0, 1.0);
	if (min(coverage.x, coverage.y) <= 0.0) return vec4(0);
	q = clamp(q, vec2(0.5), vec2(crop[i].zw) - 0.5);
	return coverage.x * coverage.y * textureLod(u_atlas, vec3((vec2(src[i].xy) + q) / 4096.0, src[i].z), 0.0);
}
vec2 motion(int i, vec2 p) {
	vec4 block[25];
	for (int k = 0; k < 25; ++k)
		block[k] = pixel(i, p + vec2(k % 5 - 2, k / 5 - 2) * 2.0);
	vec2 best = vec2(0.0);
	float error = 1e5;
	for (int stride = 4; stride > 0; stride /= 2) {
		vec2 center = best;
		for (int j = 0; j < 9; ++j) {
			vec2 d = center + vec2(j % 3 - 1, j / 3 - 1) * float(stride);
			float cost = dot(d, d) * 0.014;
			for (int k = 0; k < 25; ++k) {
				vec2 q = p + d + vec2(k % 5 - 2, k / 5 - 2) * 2.0;
				cost += dot(abs(block[k] - pixel(1 - i, q)), vec4(0.3, 0.55, 0.15, 0.7));
			}
			if (cost < error) { error = cost; best = d; }
		}
		if (error < 0.001) break;
	}
	return best;
}
void main() {
	ivec2 id = ivec2(gl_GlobalInvocationID.xy);
	ivec2 tiles = (size + 7) / 8;
	if (phase == 0.0) {
		if (any(greaterThanEqual(id, tiles))) return;
		vec2 p = vec2(id * 8) + 4.0;
		imageStore(flowOut, id, vec4(motion(0, p), motion(1, p)));
		return;
	}
	if (any(greaterThanEqual(id, size + 8))) return;
	vec2 p = vec2(id - 4) + 0.5;
	vec4 c = vec4(0.0);
	if (rim == -2) {
        // Trace both endpoints around the axle. Do not rotate the masonry.
        vec2 r = p-hub;
        float a=phase*0.19634954, b=a-0.19634954;
        vec4 u=pixel(0,hub+mat2(cos(a),sin(a),-sin(a),cos(a))*r);
        vec4 v=pixel(1,hub+mat2(cos(b),sin(b),-sin(b),cos(b))*r);
        vec4 x=pixel(0,p), y=pixel(1,p);
        // Outside the current sail sector use the endpoint whose sail is
        // farther away. This exposes the stationary tower as a blade passes.
        float angle=blade-b;
        vec2 axis=abs(mat2(cos(angle),-sin(angle),sin(angle),cos(angle))*r);
        float edge=min(axis.x,axis.y)-0.20*max(axis.x,axis.y);
        vec2 dx=abs(mat2(cos(blade+0.19634954),-sin(blade+0.19634954),sin(blade+0.19634954),cos(blade+0.19634954))*r);
        vec2 dy=abs(mat2(cos(blade),-sin(blade),sin(blade),cos(blade))*r);
        vec4 back=min(dx.x,dx.y)>min(dy.x,dy.y)?x:y;
        c=mix(mix(u,v,phase),back,smoothstep(0.5,2.5,edge));
        if (min(x.a,y.a)>0.99 && c.a<1.0) c+=(1.0-c.a)*mix(x,y,phase);
    } else if (rim < 0) {
        // Stationary structures change colour in place. Do not advect their edges.
        c = mix(pixel(0,p),pixel(1,p),phase);
    } else if (all(greaterThanEqual(p, vec2(rim))) && all(lessThan(p, vec2(size) - float(rim)))) {
		vec2 uv = clamp(p / 8.0, vec2(0.5), vec2(tiles) - 0.5) / vec2(textureSize(u_flow, 0).xy);
		vec4 v = textureLod(u_flow, vec3(uv, layer), 0.0);
		// Prefer the nearer pose where forward and backward estimates disagree.
		float mismatch = smoothstep(1.0, 6.0, length(v.xy + v.zw));
		vec2 d = mix(v.xy, -v.zw, phase);
		float t = mix(phase, smoothstep(0.15, 0.85, phase), mismatch);
		// A dissolve leaves unmatched limbs at half coverage. The outline
		// filter then turns small flow errors into holes. Warp one silhouette
		// and blend colour only where both endpoints contribute.
		vec4 fromPose = pixel(0, p - phase * d);
		vec4 toPose = pixel(1, p + (1.0 - phase) * d);
		vec4 blended = mix(fromPose, toPose, t);
		float coverage = phase < 0.5 ? fromPose.a : toPose.a;
		c = blended * (coverage / max(blended.a, 1e-6));
		if (rim == 0) {
			// Block motion from a waving flag must not drag the wall underneath.
			vec4 a = pixel(0, p), b = pixel(1, p);
			if (all(equal(a, b)) && a.a > 0.99) c = a;
			else if (min(a.a, b.a) > 0.99 && c.a < 1.0) {
				// Preserve shared coverage even if the flow samples outside the silhouette.
				c += (1.0 - c.a) * mix(a, b, phase);
			}
		}
	}
	imageStore(poseOut, id, c);
}
)";
