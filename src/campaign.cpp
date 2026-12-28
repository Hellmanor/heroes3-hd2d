#include "gfx.h"
#include <atomic>
#include <algorithm>
#include <fstream>
#define STB_IMAGE_STATIC
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#define STB_IMAGE_IMPLEMENTATION
#include <stb/stb_image.h>

namespace {
std::atomic<int> hover{-1}, selection{-1};
std::atomic<bool> visible{false};
void (__thiscall* selector)(void*);

// HotA redirects CSSsod to its own logo. Resolve these three UI controls
// against the user's base sprite archive, without changing archive priority.
struct Button {
    int w=0,h=0;
    std::vector<uint32_t> frames[4];
    bool load(const std::vector<unsigned char>& b) {
        auto word=[&](size_t o) { unsigned v=0; if(o+4<=b.size())memcpy(&v,b.data()+o,4);return v; };
        if (b.size()<868 || word(12)!=1 || word(788)!=4)return false;
        int W=word(4),H=word(8);
        if(W<50 || W>400 || H<40 || H>180)return false;
        h=std::min(72,224*H/W); w=(W*h+H/2)/H;
        for(int frame=0;frame<4;++frame){
            size_t pos=word(852+4*frame);
            if(pos+32>b.size() || word(pos+4)!=1)return false;
            unsigned width=word(pos+16),height=word(pos+20),ox=word(pos+24),oy=word(pos+28);
            if(width>unsigned(W)||height>unsigned(H)||ox>W-width||oy>H-height)return false;
            pos+=32;
            std::vector<unsigned char> indices(W*H);
            for(unsigned y=0;y<height;++y){
                size_t p=pos+word(pos+4*y);
                for(unsigned x=0;x<width;){
                    if(p+2>b.size())return false;
                    unsigned c=b[p++],len=b[p++]+1;
                    if(len>width-x || (c==255 && p+len>b.size()))return false;
                    while(len--)indices[(y+oy)*W+ox+x++]=c==255?b[p++]:c;
                }
            }
            // Area sampling in premultiplied colour preserves fine gold type.
            auto& out=frames[frame];out.resize(w*h);
            for(int y=0;y<h;++y)for(int x=0;x<w;++x){
                unsigned r=0,g=0,blue=0,a=0;
                for(int j=0;j<4;++j)for(int i=0;i<4;++i){
                    unsigned c=indices[((8*y+2*j+1)*H/(8*h))*W+(8*x+2*i+1)*W/(8*w)];
                    if(c>=8){ r+=b[16+3*c];g+=b[17+3*c];blue+=b[18+3*c];a+=255; }
                    else if(c)a+=96;
                }
                out[y*w+x]=((a/16)<<24)|((r/16)<<16)|((g/16)<<8)|(blue/16);
            }
        }
        return true;
    }
    void draw(uint32_t* dst,int stride,int state)const {
        for(int y=0;y<h;++y)for(int x=0;x<w;++x){
            unsigned c=frames[state][y*w+x],a=255-(c>>24);
            if(a==255)continue;
            auto& pixel=dst[y*stride+x];
            unsigned bg=pixel;
            pixel=(bg&0xff000000)|(c&0xffffff);
            for(int shift:{0,8,16})pixel+=(((bg>>shift&255)*a/255)<<shift);
        }
    }
};
Button buttons[3];
// Load only the named resource. Neither archive is modified.
bool resource(const char* archive,const char* name,std::vector<unsigned char>& data){
    std::string path=archive;
    if(path.size()<3 || path[1]!=':') path=g_dir+path;
    std::ifstream file(path,std::ios::binary);
    unsigned header[23]={};
    if(!file.read((char*)header,92)||memcmp(header,"LOD",3)||header[2]>50000)return false;
    struct Entry {char name[16];unsigned offset,size,type,packed;};
    std::vector<Entry> list(header[2]);
    if(!file.read((char*)list.data(),list.size()*sizeof(Entry)))return false;
    for(const auto& e:list)if(!_strnicmp(e.name,name,16)){
        if(!e.size||e.size>1500000||e.packed>1500000)return false;
        file.seekg(e.offset);
        data.resize(e.size);
        if(!e.packed)return !!file.read((char*)data.data(),e.size);
        std::vector<char> packed(e.packed);
        return file.read(packed.data(),e.packed) &&
            stbi_zlib_decode_buffer((char*)data.data(),e.size,packed.data(),e.packed)==(int)e.size;
    }
    return false;
}
struct Heading {
    std::vector<uint32_t> english,polish;
    bool read(const char* name,std::vector<uint32_t>& out){
        std::vector<unsigned char> data;
        unsigned header[]={1440000,800,600};
        if(!resource("Data\\HotA_lng.lod",name,data)||data.size()!=1440012||memcmp(data.data(),header,12))return false;
        out.resize(800*64);
        for(size_t i=0;i<out.size();++i)memcpy(&out[i],data.data()+12+3*i,3);
        return true;
    }
    bool matches(const uint32_t* src,int stride)const{
        int hits=0;
        for(int y=16;y<48;y+=8)for(int x=184;x<620;x+=32)
            hits+=((src[y*stride+x]&0xffffff)==english[y*800+x]);
        return hits>=48;
    }
} title;
std::atomic<bool> headingReady{false};

// Render antialiased Polish type once for each state at menu resolution.
bool localize(Button& b,int id){
    const wchar_t* words[][2]={{L"ODRODZENIE",L"ERATHII"},{L"OSTRZE",L"ARMAGEDONU"},{L"CIE\u0143",L"\u015aMIERCI"}};
    constexpr int W=208,H=72,S=4;
    BITMAPINFO bi={};bi.bmiHeader={sizeof(BITMAPINFOHEADER),W*S,-H*S,1,32,BI_RGB};
    HDC dc=CreateCompatibleDC(nullptr);
    void* bits=nullptr;
    auto bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&bits,nullptr,0);
    auto font=CreateFontW(-20*S,0,0,0,FW_BOLD,0,0,0,EASTEUROPE_CHARSET,0,0,ANTIALIASED_QUALITY,0,L"Times New Roman");
    if(!dc||!font||!bmp||!bits){DeleteDC(dc);DeleteObject(font);DeleteObject(bmp);return false;}
    auto old=SelectObject(dc,bmp),oldfont=SelectObject(dc,font);
    SetBkMode(dc,TRANSPARENT); SetTextColor(dc,RGB(255,255,255));
    SetTextAlign(dc,TA_CENTER|TA_BASELINE);
    for(int state=0;state<4;++state){
        int shift=state==1?1:0;
        PatBlt(dc,0,0,W*S,H*S,BLACKNESS);
        for(int j=0;j<2;++j) TextOutW(dc,(W/2+shift)*S,(32+j*20+shift)*S,words[id][j],(int)wcslen(words[id][j]));
        GdiFlush();
        int alpha[H][W]={};
        for(int y=0;y<H;++y)for(int x=0;x<W;++x){
            for(int j=0;j<S;j++)for(int k=0;k<S;k++)
                alpha[y][x]+=((unsigned*)bits)[(y*S+j)*W*S+x*S+k]&255;
            alpha[y][x]/=S*S;
        }
        auto& out=b.frames[state];
        auto emblem=std::move(out);
        out.assign(W*H,0);
        const int top[]={22,14,20},bottom[]={58,52,58};
        for(int y=0;y<H;++y)for(int x=0;x<W;++x){
            int u=x-(W-b.w)/2;
            auto& dst=out[y*W+x];
            // Feather the cut edges of the baked English label into a dark teal backing.
            int distance=std::max(top[id]-y,y-bottom[id]+1);
            if(u>=0 && u<b.w && distance>0){
                unsigned original=emblem[y*b.w+u];
                int weight=std::min(distance,6);
                for(int bit=0;bit<=24;bit+=8)
                    dst|=(((original>>bit)&255)*weight/6)<<bit;
            }
            const int widths[][2]={{72,49},{46,81},{32,51}};
            int dx=abs(x-W/2);
            int coverage=0;
            for(int line=0;line<2;line++){
                int edge=widths[id][line]-dx;
                int vertical=11-abs(y-25-line*20);
                coverage=std::max(coverage,std::min(edge,vertical)+3);
            }
            int backing=std::min(coverage,6)*35;
            if(backing>0){
                unsigned under=dst;
                dst=0;
                for(int bit=0;bit<=24;bit+=8)
                    dst|=((((under>>bit)&255)*(255-backing)+((0xff142628u>>bit)&255)*backing)/255)<<bit;
            }
            if(x<4||x>=W-4||y<4||y>=H-4)continue;
            int shade=0;
            for(int j=-3;j<=3;j++)for(int k=-3;k<=3;k++)
                shade=std::max(shade,alpha[y-1+j][x-1+k]*(16-j*j-k*k)/16);
            int a=alpha[y][x];
            if(!shade&&!a)continue;
            int row=y-shift-(y<=33?18:38);
            int t=std::clamp(abs(row-7)*10,0,87);
            int red=255-t/3,green=247-t,blue=202-t*2;
            if(state==2){green=255-t/2;blue=230-t;}
            int opacity=a+(255-a)*shade/255;
            unsigned under=dst;
            dst=(unsigned(opacity)<<24)|((red*a/255)<<16)|((green*a/255)<<8)|(blue*a/255);
            for(int bit=0;bit<=24;bit+=8)
                dst+=((((under>>bit)&255)*(255-opacity))/255)<<bit;
        }
    }
    SelectObject(dc,oldfont);SelectObject(dc,old);
    DeleteObject(font);DeleteObject(bmp);DeleteDC(dc);
    b.w=W;
    return true;
}
bool loadButtons(){
    headingReady=title.read("CAMPBACK.pcx",title.english)&&title.read("campbkx2.pcx",title.polish);
    std::string classic;
    std::ifstream config(g_dir+"classic-sprites.txt");
    std::getline(config,classic);
    const char* names[]={"CSSroe.def","CSSarm.def","CSSsod.def"};
    for(int i=0;i<3;i++){
        std::vector<unsigned char> data;
        // A localized classic sprite archive already contains the lettering.
        Button native{};
        if(!classic.empty() && resource(classic.c_str(),names[i],data) && native.load(data)){
            buttons[i]=std::move(native);
            continue;
        }
        if(!resource("Data\\H3sprite.lod",names[i],data)||!buttons[i].load(data))return false;
        localize(buttons[i],i);
    }
    return true;
}
void __fastcall selectEdition(void* self,void*) {
    static const bool ready=loadButtons();
    if(g_test)logf("Edition buttons %d",int(ready));
    selection=-1; hover=-1; visible=ready;
    selector(self);
    visible=false;
    const int id=selection.exchange(-1);
    auto manager=*(char**)0x6992d0;
    if(manager && id>=0 && id<3){
        int& choice=*(int*)(manager+0x38);
        if(g_test)logf("Edition %d choice %d",id,choice);
        if(choice==3)choice=2-id;
    }
}
} // namespace
void campaignInit() {
    if(!g_polish)return;
    const unsigned char expected[]={0x56,0x8b,0xf1,0x8b,0x0d,0x14,0x94,0x69,0};
    if(memcmp((void*)0x457180,expected,sizeof expected))return;
    selector=(decltype(selector))hook(0x457180,(void*)selectEdition,9);
}
void campaignInput(UINT msg,LPARAM& lp) {
    if(!visible || (msg!=WM_MOUSEMOVE && msg!=WM_LBUTTONDOWN && msg!=WM_LBUTTONUP))return;
    int x=(short)LOWORD(lp)-(g_game_w-800)/2,y=(short)HIWORD(lp)-(g_game_h-600)/2;
    int id=x>=520 && x<775 && y>=135 && y<351?(y-135)/72:-1;
    if(id>=0 && abs(x-647)>buttons[id].w/2)id=-1;
    hover=id;
    if(msg==WM_LBUTTONDOWN)selection=id;
    if(msg==WM_LBUTTONUP && selection!=id)selection=-1;
    if(id>=0 && msg!=WM_MOUSEMOVE)
        lp=MAKELPARAM((g_game_w-800)/2+650,(g_game_h-600)/2+410);
}
const uint32_t* campaignScreen(const uint32_t* src,int w,int h) {
    extern const uint32_t* nativeCaptions(const uint32_t*,int,int);
    // The edition selector has a looping Bink background, not a cutscene.

    if(w<800 || h<600)return src;
    static std::vector<uint32_t> result;
    if(!visible){
        int offset=(h-600)/2*w+(w-800)/2;
        if(!headingReady || !title.matches(src+offset,w))
            return movie_playing() ? nativeCaptions(src,w,h) : src;
        result.assign(src,src+size_t(w)*h);
        for(int y=0;y<64;++y)for(int x=0;x<800;++x){
            int k=offset+y*w+x;
            if((src[k]&0xffffff)==title.english[y*800+x])
                result[k]=(src[k]&0xff000000)|title.polish[y*800+x];
        }
        return result.data();
    }
    result.assign(src,src+size_t(w)*h);
    for(int i=0;i<3;++i){
        auto& b=buttons[i];
        int x=(w-800)/2+647-b.w/2,y=(h-600)/2+135+72*i+(72-b.h)/2;
        b.draw(result.data()+y*w+x,w,selection==i?1:hover==i?2:0);
    }
    return result.data();
}
