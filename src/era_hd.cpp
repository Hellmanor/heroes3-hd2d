// Read the local data-only pack built by tools/import_era_hd.py. Only the index and
// one cropped frame stay in memory, even on large maps in the 32-bit process.
#include "gfx.h"
#include "config.h"
#include "era_hd.h"
#include <algorithm>
#include <unordered_map>

namespace {
struct Entry {
	char name[12];
	uint16_t group, frame, width, height, x, y, w, h;
	uint32_t offset;
};
static_assert(sizeof(Entry) == 32);

std::string key(const char* name, int g, int f)
{
	std::string k;
	k.reserve(16);
	for (int i = 0; i < 12 && name[i] && name[i] != '.'; i++) {
		const char c = name[i];
		k += c >= 'A' && c <= 'Z' ? c + 32 : c;
	}
	k += char(g); k += char(g >> 8);
	k += char(f); k += char(f >> 8);
	return k;
}

struct Pack {
	FILE* file = nullptr;
	std::unordered_map<std::string, Entry> index;
	std::vector<uint32_t> pixels;
	~Pack() { if (file) fclose(file); }

	bool load()
	{
		file = fopen((g_dir + "era_hd.pack").c_str(), "rb");
		if (!file || fseek(file, 0, SEEK_END)) return false;
		const long end = ftell(file);
		rewind(file);
		char magic[8];
		uint32_t count;
		if (end < 12 || !fread(magic, 8, 1, file) || memcmp(magic, "ERAHD001", 8)
			|| !fread(&count, 4, 1, file) || !count || count > 50000) return false;
		index.reserve(count);
		for (uint32_t i = 0; i < count; ++i) {
			Entry e;
			if (!fread(&e, sizeof e, 1, file) || !e.name[0] || !e.w || !e.h ||
				e.width > 1200 || e.height > 1000 || e.x + e.w > e.width || e.y + e.h > e.height ||
				e.offset < 12 + count * sizeof e || uint64_t(e.offset) + 4ull * e.w * e.h > uint64_t(end) ||
				!index.emplace(key(e.name, e.group, e.frame), e).second) return false;
		}
		return true;
	}
};
Pack pack;
// Offsets are in logical DEF pixels. Both texture paths use the same translation.
struct Shift { int x, y; };
std::unordered_map<std::string, Shift> shifts;
static Shift alignFrame(const Entry& e, int W, int H, const uint32_t* dst, int x, int y, int w, int h, int stride) {
	int left=w, top=h, right=0, bottom=0, count=0;
	for(int j=0;j<h;++j) for(int i=0;i<w;++i) if((dst[j*stride+i]>>24)==255) {
		left=std::min(left,i); top=std::min(top,j); right=std::max(right,i+1); bottom=std::max(bottom,j+1); ++count;
	}
	if(!count) return {0,0};
	int l=e.w,t=e.h,r=0,b=0;
	std::vector<Shift> pixels;
	for(int j=0;j<e.h;++j) for(int i=0;i<e.w;++i) if((pack.pixels[j*e.w+i]>>24)>=192) {
		l=std::min(l,i); t=std::min(t,j); r=std::max(r,i+1); b=std::max(b,j+1);
		pixels.push_back({i+e.x-x,j+e.y-y});
	}
	int dx=W-e.width,dy=H-e.height;
	Shift best{dx/2,dy}; int high=-1;
	// Compare padding conventions against the original opaque silhouette.
	for(int u : {dx/2,dx,0,x+(left+right-l-r)/2-e.x,x+left-l-e.x,x+right-r-e.x})
	for(int v : {dy,0,dy/2,y+bottom-b-e.y,y+(top+bottom-t-b)/2-e.y}) {
		if((!dx && u) || (!dy && v)) continue;
		int score=0;
		for(auto q:pixels) {
			int i=q.x+u,j=q.y+v;
			if((unsigned)i<(unsigned)w && (unsigned)j<(unsigned)h && (dst[j*stride+i]>>24)==255) ++score;
		}
		if(score>high) high=score,best={u,v};
	}
	return best;
}
bool loaded, failed;
}

bool era_loaded() { return loaded; }
bool era_failed() { return failed; }

void era_init()
{
	if (!cfg.era_hd) return;
	loaded = pack.load();
	if (loaded && cfg.era_4x) era4_init();
	failed = !loaded;
	if (loaded) logf("ERA HD: %zu frames indexed", pack.index.size());
	else logf("ERA HD: missing or invalid era_hd.pack, keeping original graphics");
}

void EraFrame::paint(uint32_t* dst, int x, int y, int w, int h, int stride,
	const uint8_t* indices, int indexStride, bool terrain) const
{
	if (!loaded || !name || group < 0 || frame < 0 || group > 65535 || frame > 65535) return;
	auto it = pack.index.find(key(name, group, frame));
	if (it == pack.index.end()) return;
	const auto& e = it->second;
	auto& src = pack.pixels;
	src.resize(size_t(e.w) * e.h);
	if (fseek(pack.file, e.offset, SEEK_SET) || fread(src.data(), 4, src.size(), pack.file) != src.size()) return;
	if (width != e.width || height != e.height) {
		const auto id=key(name,group,frame);
		auto itShift=shifts.find(id);
		if(itShift==shifts.end()) itShift=shifts.emplace(id,alignFrame(e,width,height,dst,x,y,w,h,stride)).first;
		x-=itShift->second.x; y-=itShift->second.y;
		if(g_test && !frame) logf("Align %.12s %dx%d -> %dx%d shift %d,%d",name,e.width,e.height,width,height,itShift->second.x,itShift->second.y);
	}
	const int left = std::max<int>(x, e.x), top = std::max<int>(y, e.y);
	const int right = std::min(x + w, e.x + e.w), bottom = std::min(y + h, e.y + e.h);
	if (left >= right || top >= bottom) return;
	const auto owner = [](uint32_t c) { return (c & 0xffffff) == 0xffff; }; // pure yellow there: the owner's colour goes here
	if (tints) {
		float a[4] = {}, b[4] = {}, far_ = 0;
		for (int row = top; row < bottom; row++) for (int col = left; col < right; col++) {
			const uint32_t p = dst[(row - y) * stride + col - x], c = src[(row - e.y) * e.w + col - e.x];
			if ((p >> 24) == 255 && (c >> 24) > 191) for (int k = 0; k < 3; k++) a[k] += p >> 8 * k & 255, a[3] += p >> 8 * k & 255, b[k] += c >> 8 * k & 255, b[3] += c >> 8 * k & 255;
		}
		for (int k = 0; k < 3; k++) far_ = std::max(far_, fabsf(a[k] / std::max(a[3], 1.f) - b[k] / std::max(b[3], 1.f)));
		if (g_test) logf("ERA HD: %.12s %d/%d is %.3f off, light %.2f", name, group, frame, far_, a[3] / std::max(b[3], 1.f));
		if (far_ > .06f) return;
	}
	int used = 0;
	for (int row = top; row < bottom; row++) for (int col = left; col < right; col++) {
		uint32_t& p = dst[(row - y) * stride + col - x];
		const uint32_t c = src[(row - e.y) * e.w + col - e.x];
		// Preserve team colours, transparent edges, HD-2D shadows and water/road masks.
		if ((terrain ? !(p >> 24) : (p >> 24) != 255) || (c >> 24) < 192 || owner(c)) continue;
		if (indices && indices[(row - y) * indexStride + col - x] == 5) continue;
		p = (p & 0xff000000) | (c & 0xffffff);
		++used;
	}
	if (g_test && used && !frame) logf("ERA HD: %.12s %d/%d (%d pixels)", name, group, frame, used);
}

namespace {
// The game thread only reads the immutable directory. Texture I/O belongs to the renderer.
struct Large {
	Entry e;
	uint32_t high;
	int u = -1, v = 0;
};
struct DetailPack {
	FILE* file = nullptr;
	std::vector<Large> entries;
	std::unordered_map<std::string,int> ids;
	bool valid = false;
	~DetailPack() { if (file) fclose(file); }
} detail;
GLuint detailTexture;
constexpr int SIDE = 8192;
int nextX, nextY, rowHeight;
bool full;
}

bool era4_loaded() { return detail.valid; }
static bool attempted;
bool era4_failed() { return attempted && !detail.valid; }
void era4_init()
{
	attempted = true;
	FILE* f = detail.file = fopen((g_dir + "era_4x.pack").c_str(), "rb");
	if (!f || _fseeki64(f, 0, SEEK_END)) return;
	const auto end = _ftelli64(f);
	rewind(f);
	char magic[8];
	uint32_t n;
	if (end < 12 || !fread(magic, 8, 1, f) || memcmp(magic,"ERA4X001",8) ||
		!fread(&n,4,1,f) || !n || n > 50000) return;
	detail.entries.resize(n + 1);
	for (uint32_t i = 1; i <= n; ++i) {
		auto& a = detail.entries[i];
		auto& e = a.e;
		if (!fread(&e, sizeof e, 1, f) || !fread(&a.high,4,1,f)) return;
		const uint64_t offset = (uint64_t(a.high) << 32) | e.offset;
		if (!e.w || !e.h || e.width > 1200 || e.height > 1000 || e.x+e.w > e.width || e.y+e.h > e.height ||
			offset < 12 + 36*n || offset > uint64_t(end) || 64ull*e.w*e.h > uint64_t(end)-offset ||
			!detail.ids.emplace(key(e.name,e.group,e.frame),i).second) return;
	}
	detail.valid = true;
	logf("ERA 4x: %u frames", n);
}

bool era4_has(const char* n,int g,int f) { return detail.valid && detail.ids.count(key(n,g,f)); }
bool era_has(const char* n,int g,int f) { return loaded && pack.index.count(key(n,g,f)); }

// Select one quality for a whole map loop. Called once per group, not per draw.
int era_complete(const char* name, int group, int count)
{
    if (!loaded || !name || count < 1) return 0;
    bool full = detail.valid;
    for (int i=0; i<count; ++i) {
        const auto id = key(name, group, i);
        if (!pack.index.count(id)) return 0;
        if (full && !detail.ids.count(id)) full = false;
    }
    return full ? 2 : 1;
}

EraTile EraFrame::tile(int x, int y) const
{
	if (!detail.valid || !name) return {};
	auto it = detail.ids.find(key(name,group,frame));
	if (it == detail.ids.end()) return {};
	const Entry& e = detail.entries[it->second].e;
    const int originalX=x, originalY=y;
	if (e.width != width || e.height != height) {
		auto shift=shifts.find(key(name,group,frame));
		if(shift==shifts.end()) return {};
		x-=shift->second.x; y-=shift->second.y;
	}
	return {it->second, x-e.x, y-e.y,nullptr,0,0,originalX-x,originalY-y};
}

void era4_bind()
{
	if (!detail.valid) return;
	if (!detailTexture) {
		glCreateTextures(GL_TEXTURE_2D,1,&detailTexture);
		glTextureStorage2D(detailTexture,1,GL_RGBA8,SIDE,SIDE);
		glTextureParameteri(detailTexture,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
		glTextureParameteri(detailTexture,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
	}
	if (full) {
		for (auto& a : detail.entries) a.u = -1;
		nextX = nextY = rowHeight = 0;
		full = false;
	}
	glBindTextureUnit(16,detailTexture);
}

void era4_uv(EraTile tile, float* uv)
{
	if (!tile.id || !detailTexture) return;
	if (tile.id < 0) { uv[2] = -1.f; return; }
	auto& a = detail.entries[tile.id];
	const auto& e = a.e;
	const int w = e.w*4, h = e.h*4;
	if (a.u < 0) {
		if (full) return;
		if (nextX+w > SIDE) nextX = 0, nextY += rowHeight, rowHeight = 0;
		if (nextY+h > SIDE) { full = true; return; }
		static std::vector<uint32_t> px;
		px.resize(size_t(w)*h);
		if (_fseeki64(detail.file,(uint64_t(a.high)<<32)|e.offset,SEEK_SET) ||
			fread(px.data(),4,px.size(),detail.file) != px.size()) return;
		// Leave holes for the native moving parts of a static replacement.
        if (tile.animated)
            for (int y=0;y<h;++y) for (int x=0;x<w;++x) {
                int i=e.x+x/4+tile.dx, j=e.y+y/4+tile.dy;
                if ((unsigned)i >= (unsigned)tile.stride || (unsigned)j >= (unsigned)tile.rows ||
                    tile.animated[j*tile.stride+i]) px[y*w+x]=0;
            }
        a.u = nextX; a.v = nextY;
		nextX += w; rowHeight = std::max(rowHeight,h);
		glTextureSubImage2D(detailTexture,0,a.u,a.v,w,h,GL_RGBA,GL_UNSIGNED_BYTE,px.data());
		if (g_test && !e.frame) logf("ERA 4x: %.12s %dx%d",e.name,w,h);
	}
	uv[0] = float(a.u); uv[1] = float(a.v); uv[2] = float(w); uv[3] = float(h);
	uv[4] = float(tile.x); uv[5] = float(tile.y);
}
