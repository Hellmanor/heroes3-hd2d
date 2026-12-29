// Optional per-sprite map pack. Each file contains a tightly packed RGBA8
// image including the upload's transparent one-pixel border at 4x or 8x.
#pragma once
#include <cstdio>
namespace map_pack {
static GLuint atlas;
static int x, y, row;
struct Region { int x,y,scale; };
static std::unordered_map<uint32_t,Region> regions;
static std::unordered_map<std::string,Region> cache;
static void reset() {
	regions.clear();
	cache.clear();
	x = y = row = 0;
}
static void upload(const SprUpload& u) {
	static const bool enabled = GetFileAttributesA("MapHD") != INVALID_FILE_ATTRIBUTES;
	if (!enabled) return;
	const auto key = pic_key(u.u+1,u.v+1,u.layer);
	regions.erase(key);
	if (u.w <= 2 || u.h <= 2) return;
	uint64_t hash = 14695981039346656037ull;
	for (auto pixel : u.px) hash = (hash ^ pixel) * 1099511628211ull;
	char path[128];
	sprintf_s(path,"MapHD\\%dx%d-%016llx.rgba",u.w,u.h,hash);
#ifdef H3HD_TEST
	if (GetEnvironmentVariableA("H3HD_MAP_CAPTURE",nullptr,0)) {
		FILE* dump = nullptr;
		if (!fopen_s(&dump,path,"wb")) {
			fwrite(u.px.data(),4,u.w*u.h,dump);
			fclose(dump);
		}
		return;
	}
#endif
	auto hit = cache.find(path);
	if (hit != cache.end()) {
		if (hit->second.scale) regions[key] = hit->second;
		return;
	}
	// Remember misses as well, so animated sprites never poll the disk per frame.
	if (cache.size() < 16384) cache.emplace(path, Region{});
	FILE* fp = nullptr;
	if (fopen_s(&fp,path,"rb")) return;
	fseek(fp,0,SEEK_END);
	const long len = ftell(fp);
	rewind(fp);
	const int scale = len == 256LL*u.w*u.h ? 8 : len == 64LL*u.w*u.h ? 4 : 0;
	const int w = u.w*scale, h = u.h*scale;
	constexpr int side = 4096;
	if (!scale || w > side || h > side) { fclose(fp); return; }
	if (x+w > side) { x = 0; y += row; row = 0; }
	if (y+h > side) { fclose(fp); return; }
	std::vector<uint32_t> data(w*h);
	bool ok = fread(data.data(),4,data.size(),fp) == data.size();
	fclose(fp);
	if (!ok) return;
	if (!atlas) {
		glCreateTextures(GL_TEXTURE_2D,1,&atlas);
		glTextureStorage2D(atlas,1,GL_RGBA8,side,side);
		GLint width = 0;
		glGetTextureLevelParameteriv(atlas,0,GL_TEXTURE_WIDTH,&width);
		if (width != side) {
			glDeleteTextures(1,&atlas);
			atlas = 0;
			logf("MapHD atlas allocation failed");
			return;
		}
		glTextureParameteri(atlas,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
	}
	glTextureSubImage2D(atlas,0,x,y,w,h,GL_RGBA,GL_UNSIGNED_BYTE,data.data());
	regions[key] = cache[path] = {x+scale,y+scale,scale};
	logf("MapHD %dx %s",scale,path);
	x += w;
	row = std::max(row,h);
}
static void apply(Inst& pose) {
	if (pose.c[2] < 0) return;
	auto* detail = pose.detail;
	auto it = regions.find(pic_key((int)pose.c[0],(int)pose.c[1],(int)pose.c[2]));
	if (it == regions.end()) return;
	detail[0] = float(it->second.x);
	detail[1] = float(it->second.y);
	detail[2] = 0;
	detail[3] = -float(it->second.scale);
}
}
