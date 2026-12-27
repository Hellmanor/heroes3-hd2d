// Let the game render movie captions once, including its own scrolling and timing.
#include "gfx.h"
#include <atomic>
#include <vector>

namespace {
unsigned clipId;
bool fullHeight;
template<int Codec> struct Movie {
    using Call = int (WINAPI*)(const unsigned*);
    using Close = void (WINAPI*)(const unsigned*);
    inline static Call frame;
    inline static Close close;
    inline static std::atomic<const unsigned*> playing{nullptr};

    static int WINAPI draw(const unsigned* p) {
        if (p && playing.exchange(p) != p) {
            ++clipId;
            fullHeight = Codec == 0 && p[1] == 800 && p[2] == 600;
            if (g_test) logf("Native movie %d started", Codec);
        }
        return frame(p);
    }
    static void WINAPI finish(const unsigned* p) {
        const unsigned* expected = p;
        if (playing.compare_exchange_strong(expected, nullptr) && g_test)
            logf("Native movie %d ended", Codec);
        close(p);
    }
    static void watch(const char* endName, const char* frameName) {
        if (import_over(nullptr,endName,(void*)finish,(void**)&close))
            import_over(nullptr,frameName,(void*)draw,(void**)&frame);
    }
};
}
bool movie_playing() {
    return Movie<0>::playing.load() || Movie<1>::playing.load();
}
void classic_init() {
    extern void campaignInit();
    campaignInit();
    if (!g_polish) return;
    Movie<0>::watch("_SmackClose@4","_SmackDoFrame@4");
    Movie<1>::watch("_BinkClose@4","_BinkDoFrame@4");
}

// On the game's presentation thread, preserve only the original caption strip.
// Full-height Smacker frames repaint this bar between scrolling text updates.
const uint32_t* nativeCaptions(const uint32_t* src, int w, int h) {
    if (!Movie<0>::playing.load() || !fullHeight || w<800 || h<600) return src;
    static unsigned lastClip;
    static std::vector<uint32_t> strip, frame;
    constexpr int width=792, height=92;
    if (lastClip!=clipId) {
        strip.clear();
        lastClip=clipId;
    }
    const int start=((h-600)/2+504)*w+(w-800)/2+4;
    int lit=0, gold=0;
    for (int y=0;y<height;y++) {
        const auto* row=src+start+y*w;
        for (int x=0;x<width;x++) {
            auto c=row[x];
            lit+=!!(c&0xe0e0e0);
            gold+=((c>>16&255)>150 && (c>>8&255)>100 && (c&255)<150);
        }
    }
    if (gold>12 && lit<width*height/3) {
        if (strip.empty() && g_test) logf("Native movie caption captured");
        strip.resize(width*height);
        for(int y=0;y<height;y++)
            memcpy(strip.data()+y*width,src+start+y*w,width*4);
    } else if (!lit && !strip.empty()) {
        if (g_test) LOGONCE("Native movie blank strip restored");
        frame.assign(src,src+size_t(w)*h);
        for(int y=0;y<height;y++)
            memcpy(frame.data()+start+y*w,strip.data()+y*width,width*4);
        return frame.data();
    }
    return src;
}
