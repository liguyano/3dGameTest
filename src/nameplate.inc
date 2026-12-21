// SDL_ttf nameplate baked into the static world mesh at startup.
// Rasterized glyph coverage is converted to colored quad runs, so the existing
// SDL_GPU vertex-color renderer needs no texture/sampler or new shader.
#include <SDL3_ttf/SDL_ttf.h>
#include <filesystem>
#include <cstdlib>
#include <string>
namespace fs=std::filesystem;
static std::vector<fs::path> gameFontPaths(){
    std::vector<fs::path> fonts;
    auto scan=[&](const fs::path& root){
        std::error_code ec;
        if(!fs::is_directory(root,ec))return;
        fs::recursive_directory_iterator it(root,fs::directory_options::skip_permission_denied,ec),end;
        while(it!=end&&!ec){
            if(it->is_regular_file(ec)){
                auto ext=it->path().extension().string();
                for(char& ch:ext)if(ch>='A'&&ch<='Z')ch=char(ch-'A'+'a');
                if(ext==".ttf"||ext==".otf"||ext==".ttc")fonts.push_back(it->path());
            }
            ec.clear();it.increment(ec);
        }
    };
    scan(fs::path(GAME_TTF_ROOT));
    if(const char* base=SDL_GetBasePath())scan(fs::path(base)/"assets"/"fonts");
    scan("assets/fonts");
    if(const char* windir=std::getenv("WINDIR")){
        for(const char* n:{"YuGothM.ttc","meiryo.ttc","msgothic.ttc","msyh.ttc","simsun.ttc","segoeui.ttf","arial.ttf"})
            fonts.push_back(fs::path(windir)/"Fonts"/n);
    }
    return fonts;
}
void buildNameplate(){
    const float x=HX+1.72f,y=1.88f,z=HZ+5.04f,w=.82f,h=.37f;
    boxDraw({x-w*.5f,y,z-.035f,w,h,.065f,.25f,.15f,.075f,false});
    boxDraw({x-w*.5f+.035f,y+.035f,z+.031f,w-.07f,h-.07f,.012f,.64f,.44f,.24f,false});
    if(!TTF_Init()){SDL_Log("TTF_Init: %s",SDL_GetError());return;}
    const auto fonts=gameFontPaths();
    TTF_Font* font=nullptr;
    for(const auto& path:fonts){
        auto u8=path.u8string();
        auto* candidate=TTF_OpenFont(u8.c_str(),96.f);
        if(!candidate)continue;
        if(TTF_FontHasGlyph(candidate,0x4F0A)&&TTF_FontHasGlyph(candidate,0x85E4)){
            font=candidate;SDL_Log("Nameplate font: %s",u8.c_str());break;
        }
        TTF_CloseFont(candidate);
    }
    if(!font){SDL_Log("Nameplate: no font containing both Japanese glyphs; add a TTF/OTF to SDL3_ttf-3.2.2 or assets/fonts");TTF_Quit();return;}
    // UTF-8 bytes for the exact text, independent of compiler source encoding.
    SDL_Surface* glyphs=TTF_RenderText_Blended(font,"\xE4\xBC\x8A\xE8\x97\xA4",0,{255,255,255,255});
    if(glyphs){
        SDL_Surface* rgba=SDL_ConvertSurface(glyphs,SDL_PIXELFORMAT_RGBA32);
        if(rgba){
            if(SDL_LockSurface(rgba)){
                float scale=std::min(.65f/rgba->w,.255f/rgba->h);
                float left=x-rgba->w*scale*.5f,top=y+h*.5f+rgba->h*scale*.5f;
                // Quantize coverage to keep the mesh compact; blend into plaque color.
                for(int row=0;row<rgba->h;++row){
                    auto* pixels=static_cast<const Uint8*>(rgba->pixels)+row*rgba->pitch;
                    for(int col=0;col<rgba->w;){
                        int level=(pixels[col*4+3]+16)/32;
                        int end=col+1;
                        while(end<rgba->w&&(pixels[end*4+3]+16)/32==level)++end;
                        if(level){
                            float a=std::min(1.f,level/8.f);
                            meshColor(.64f*(1-a)+.10f*a,.44f*(1-a)+.065f*a,.24f*(1-a)+.035f*a);
                            float l=left+col*scale,r=left+end*scale,t=top-row*scale,b=t-scale;
                            float front=z+.046f;
                            quad({l,b,front},{r,b,front},{r,t,front},{l,t,front});
                        }
                        col=end;
                    }
                }
                SDL_UnlockSurface(rgba);
            }
            SDL_DestroySurface(rgba);
        }
        SDL_DestroySurface(glyphs);
    }else SDL_Log("Nameplate render failed: %s",SDL_GetError());
    TTF_CloseFont(font);TTF_Quit();
}
