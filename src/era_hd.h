#pragma once
#include <cstdint>

// Game thread only. Keep the pack fixed for the lifetime of the sprite and terrain caches.
void era_init();
bool era_loaded();
bool era_has(const char*,int,int);
int era_complete(const char* name, int group, int count);
bool era_failed();
struct EraTile { int id = 0, x = 0, y = 0;
    const uint8_t* animated = nullptr; // immutable, process lifetime
    int stride=0, rows=0, dx=0, dy=0;
};
bool era4_loaded();
bool era4_has(const char*,int,int);
bool era4_failed();
void era4_init();
void era4_bind();
void era4_uv(EraTile tile, float* uv);
struct EraFrame {
	EraTile tile(int x = 0, int y = 0) const;
	const char* name;
	int group, frame, width, height;
	bool tints = false; // the game may have changed its colours (a stack turned to stone, a clone): then they stay

	// x,y locate the cropped destination in the original DEF canvas.
	void paint(uint32_t* dst, int x, int y, int w, int h, int stride,
		const uint8_t* indices = nullptr, int indexStride = 0, bool terrain = false) const;
};
