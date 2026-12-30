// Inventory model and resolution-independent screen-space UI geometry.
#include "fonts.h"
#include "furniture.h"
#include <array>
#include <cstdio>
#include <string>
#include <cstring>
#include <map>
#include <utility>
struct ItemStack { int id=0,count=0; };
class Inventory {
    static constexpr int slots=36;
    std::array<ItemStack,slots> items{};
    ItemStack held{};
    int selected=0, hover=-1;
    float mouseX=0,mouseY=0;
    struct Rect {float x,y,w,h; bool contains(float px,float py)const{return px>=x&&py>=y&&px<x+w&&py<y+h;}};
    float scale=1,ox=0,oy=0;
    int screenW=960,screenH=540;
    std::vector<Vertex> mesh;
    struct TextRun {int x0,x1,y,coverage;};
    struct RasterText {
        std::vector<TextRun> runs;
        int left=0,top=0,width=0,height=0;
        bool valid=false;
    };
    bool fontSearched=false,ttfActive=false;
    std::string fontPath;
    std::map<int,TTF_Font*> uiFonts;
    std::map<std::pair<int,std::string>,RasterText> textCache;
    TTF_Font* uiFont(int size){
        if(!fontSearched){
            fontSearched=true;
            if(!TTF_Init()){SDL_Log("UI TTF_Init: %s",SDL_GetError());return nullptr;}
            ttfActive=true;
            for(const auto& path:gameFontPaths()){
                auto utf8=path.u8string();
                TTF_Font* candidate=TTF_OpenFont(utf8.c_str(),float(size));
                if(!candidate)continue;
                // Each current UI label can be rendered by this font.
                bool supported=true;
                for(char c='A';c<='Z';++c)if(!TTF_FontHasGlyph(candidate,Uint32(c)))supported=false;
                for(char c='0';c<='9';++c)if(!TTF_FontHasGlyph(candidate,Uint32(c)))supported=false;
                for(char c: {' ','/','-',':'})if(!TTF_FontHasGlyph(candidate,Uint32(c)))supported=false;
                if(supported){
                    fontPath=utf8;uiFonts.emplace(size,candidate);
                    SDL_Log("UI TTF font: %s",fontPath.c_str());break;
                }
                TTF_CloseFont(candidate);
            }
            if(fontPath.empty())SDL_Log("UI: no suitable TTF font; using bitmap fallback");
        }
        if(fontPath.empty())return nullptr;
        auto found=uiFonts.find(size);
        if(found!=uiFonts.end())return found->second;
        TTF_Font* font=TTF_OpenFont(fontPath.c_str(),float(size));
        uiFonts.emplace(size,font);
        if(!font)SDL_Log("UI font size %d: %s",size,SDL_GetError());
        return font;
    }
    const RasterText& rasterText(const char* str,int size){
        auto key=std::make_pair(size,std::string(str));
        auto found=textCache.find(key);
        if(found!=textCache.end())return found->second;
        // Bound memory for changing HUD numbers and window sizes.
        if(textCache.size()>=256)textCache.clear();
        RasterText result;
        if(TTF_Font* font=uiFont(size)){
            SDL_Surface* glyphs=TTF_RenderText_Blended(font,str,0,{255,255,255,255});
            SDL_Surface* rgba=glyphs?SDL_ConvertSurface(glyphs,SDL_PIXELFORMAT_RGBA32):nullptr;
            if(rgba&&SDL_LockSurface(rgba)){
                int left=rgba->w,top=rgba->h,right=0,bottom=0;
                for(int y=0;y<rgba->h;++y){
                    auto* row=static_cast<const Uint8*>(rgba->pixels)+size_t(y)*rgba->pitch;
                    for(int x=0;x<rgba->w;){
                        int coverage=(row[4*x+3]+8)/17;
                        int end=x+1;
                        while(end<rgba->w&&(row[4*end+3]+8)/17==coverage)++end;
                        if(coverage){
                            result.runs.push_back({x,end,y,coverage});
                            left=std::min(left,x);right=std::max(right,end);
                            top=std::min(top,y);bottom=std::max(bottom,y+1);
                        }
                        x=end;
                    }
                }
                if(right>left&&bottom>top){
                    result.left=left;result.top=top;
                    result.width=right-left;result.height=bottom-top;
                    result.valid=true;
                }
                SDL_UnlockSurface(rgba);
            }
            if(rgba)SDL_DestroySurface(rgba);
            if(glyphs)SDL_DestroySurface(glyphs);
        }
        return textCache.emplace(std::move(key),std::move(result)).first->second;
    }
    const char* name(int id)const{
        if(Furniture::item(id))return Furniture::names[id-Furniture::firstId];
        switch(id){case 1:return "WOOD";case 2:return "STONE";case 3:return "APPLE";case 4:return "SWORD";case 5:return "WOOL";case 6:return "BREAD";case 7:return "RIFLE";case 8:return "FLASHLIGHT";case 9:return "BOW";default:return "EMPTY";}
    }
    int limit(int id)const{return (id==4||id==7||id==8||id==9||Furniture::item(id))?1:64;}
    Rect slotRect(int i)const{
        if(i<9)return {246.f+52*i,474,48,48};
        return {246.f+52*((i-9)%9),154.f+52*((i-9)/9),48,48};
    }
    void rect(float x,float y,float w,float h,V color,float opacity=1.f){
        auto p=[&](float a,float b){return V{2*(ox+a*scale)/screenW-1,1-2*(oy+b*scale)/screenH,0};};
        V a=p(x,y),b=p(x+w,y),c=p(x+w,y+h),d=p(x,y+h);
        // Reserve the range (-1,-.5) for antialiased UI coverage; -1 stays opaque.
        for(V v:{a,b,c,a,c,d})mesh.push_back({v,{0,0,0},color,-.5f-.5f*opacity});
    }
    void frame(Rect r,V edge,V fill,float border=2){
        rect(r.x,r.y,r.w,r.h,edge);rect(r.x+border,r.y+border,r.w-2*border,r.h-2*border,fill);
    }
    static const char* glyph(char c){
        switch(c){
        case 'A':return "01110100011000111111100011000110001";
        case 'B':return "11110100011000111110100011000111110";
        case 'C':return "01111100001000010000100001000001111";
        case 'D':return "11110100011000110001100011000111110";
        case 'E':return "11111100001000011110100001000011111";
        case 'F':return "11111100001000011110100001000010000";
        case 'G':return "01111100001000010111100011000101111";
        case 'H':return "10001100011000111111100011000110001";
        case 'I':return "11111001000010000100001000010011111";
        case 'J':return "00111000100001000010100101001001100";
        case 'K':return "10001100101010011000101001001010001";
        case 'L':return "10000100001000010000100001000011111";
        case 'M':return "10001110111010110101100011000110001";
        case 'N':return "10001110011010110011100011000110001";
        case 'O':return "01110100011000110001100011000101110";
        case 'P':return "11110100011000111110100001000010000";
        case 'Q':return "01110100011000110001101011001001101";
        case 'R':return "11110100011000111110101001001010001";
        case 'S':return "01111100001000001110000010000111110";
        case 'T':return "11111001000010000100001000010000100";
        case 'U':return "10001100011000110001100011000101110";
        case 'V':return "10001100011000110001100010101000100";
        case 'W':return "10001100011000110101101011101110001";
        case 'X':return "10001100010101000100010101000110001";
        case 'Y':return "10001100010101000100001000010000100";
        case 'Z':return "11111000010001000100010001000011111";
        case '0':return "01110100011001110101110011000101110";
        case '1':return "00100011000010000100001000010001110";
        case '2':return "01110100010000100010001000100011111";
        case '3':return "11110000010000101110000010000111110";
        case '4':return "00010001100101010010111110001000010";
        case '5':return "11111100001000011110000010000111110";
        case '6':return "01110100001000011110100011000101110";
        case '7':return "11111000010001000100010000100001000";
        case '8':return "01110100011000101110100011000101110";
        case '9':return "01110100011000101111000010000101110";
        case '/':return "00001000010001000100010001000010000";
        case '-':return "00000000000000011111000000000000000";
        case '|':return "00100001000010000100001000010000100";
        case ':':return "00000001000010000000001000010000000";
        default:return "00000000000000000000000000000000000";
        }
    }
    void text(float x,float y,const char* s,float p,V color){
        if(!*s)return;
        // Rasterize for the screen resolution, with a cost limit at very high DPI.
        const int size=std::clamp(int(std::lround(11.f*p*std::min(scale,2.f))),8,80);
        const auto& raster=rasterText(s,size);
        if(raster.valid&&mesh.size()+6*raster.runs.size()<100000){
            // Fit inside the old logical label footprint; clipping is avoided
            // even when a user supplies a font with wider glyphs.
            float k=std::min(7.f*p/raster.height,6.f*p*float(std::strlen(s))/raster.width);
            for(const auto& run:raster.runs)
                rect(x+(run.x0-raster.left)*k,y+(run.y-raster.top)*k,
                     (run.x1-run.x0)*k,k,color,float(run.coverage)/15.f);
            return;
        }
        // Built-in pixel font is only the fallback if TTF is unavailable or
        // this frame's UI geometry would exceed the renderer's vertex budget.
        for(;*s;++s,x+=6*p){const char* g=glyph(*s>='a'&&*s<='z'?*s-32:*s);for(int j=0;j<7;++j)for(int i=0;i<5;++i)if(g[j*5+i]=='1')rect(x+i*p,y+j*p,p,p,color);}
    }
#include "item_icons.inc"
    void stack(ItemStack s,float x,float y){
        if(!s.id)return;
        icon(s.id,x+6,y+3);
        if(s.count>1){char n[8];std::snprintf(n,sizeof(n),"%d",s.count);text(x+45-6*std::strlen(n)*1.5f,y+34,n,1.5f,{1,1,.92f});}
    }
    void layout(int w,int h){
        screenW=std::max(w,1);screenH=std::max(h,1);
        scale=std::min(screenW/960.f,screenH/540.f);
        ox=(screenW-960*scale)/2;oy=(screenH-540*scale)/2;
    }
    int hit()const{for(int i=0;i<slots;++i)if((open||i<9)&&slotRect(i).contains(mouseX,mouseY))return i;return -1;}
public:
    // Provide normalized paint strokes for lettering on static world signs.
    template<class Paint>
    void signText(const char* label,const char* fallback,float w,float h,Paint paint){
        auto* font=uiFont(36);
        const char* cursor=label;
        while(font && *cursor){
            if(!TTF_FontHasGlyph(font,SDL_StepUTF8(&cursor,nullptr))){label=fallback;break;}
        }
        const auto& raster=rasterText(label,36);
        if(raster.valid){
            float k=std::min(w/raster.width,h/raster.height);
            for(const auto& r:raster.runs)if(r.coverage>=5)
                paint((r.x0-raster.left-raster.width*.5f)*k,
                      (raster.height*.5f-r.y+raster.top-1)*k,(r.x1-r.x0)*k,k);
            return;
        }
        float k=std::min(w/(6*std::strlen(fallback)),h/7);
        float x=-.5f*k*(6*std::strlen(fallback)-1);
        for(;*fallback;++fallback,x+=6*k){
            const char* bits=glyph(*fallback);
            for(int j=0;j<7;++j)for(int i=0;i<5;++i)
                if(bits[5*j+i]=='1')paint(x+i*k,(2.5f-j)*k,k,k);
        }
    }
    void drawInteraction(const char* label,bool watching=false,bool killed=false,float kick=0){
        float dy=watching?63.f:0.f;
        const V gold{1,.81f,.49f},ink{.075f,.065f,.055f};
        constexpr float size=1.8f;
        float width=48.f+6*size*std::strlen(label);
        float x=480-width*.5f;
        rect(x,308+dy,width,34,ink,.84f);
        rect(x+6,313+dy,24,24,gold);
        text(x+13,318+dy,"E",2.f,ink);
        text(x+39,319+dy,label,size,{1,.96f,.86f});
    }
    void drawChat(bool active,const std::string& input,const std::string& reply){
        const V ink{.055f,.064f,.082f},gold{1,.80f,.46f},paper{1,.97f,.91f};
        if(active){
            rect(18,403,602,34,ink,.90f);
            rect(18,403,3,34,gold);
            text(31,413,"CHAT",1.85f,gold);
            text(94,413,(input+(SDL_GetTicks()%1000<550?"|":"")).c_str(),1.75f,paper);
        }
        if(active || !reply.empty()){
            float y=active?372.f:405.f;
            rect(18,y,602,28,ink,.78f);
            text(31,y+8,reply.empty()?"/time   /time night   /time 18:30":reply.c_str(),1.65f,gold);
        }
    }
    enum class WorldAction { Spawn, House, Town, Station, Farm, Explore, Flight, Preset, Adjust, Close };
    struct WorldButton { Rect box; const char* label; WorldAction action; int minutes; };
    inline static constexpr WorldButton worldButtons[]={
        {{210,169,190,36},"SPAWN",WorldAction::Spawn,0},
        {{210,210,190,36},"HOUSE",WorldAction::House,0},
        {{210,251,190,36},"FARMLAND",WorldAction::Farm,0},
        {{210,292,190,36},"EXPLORE",WorldAction::Explore,0},
        {{210,333,190,36},"FLIGHT",WorldAction::Flight,0},
        {{210,374,80,36},"TOWN",WorldAction::Town,0},
        {{298,374,102,36},"STATION",WorldAction::Station,0},
        {{440,169,150,42},"SUNRISE",WorldAction::Preset,360},
        {{600,169,150,42},"DAY",WorldAction::Preset,540},
        {{440,221,150,42},"NOON",WorldAction::Preset,720},
        {{600,221,150,42},"SUNSET",WorldAction::Preset,1080},
        {{440,273,150,42},"NIGHT",WorldAction::Preset,1260},
        {{600,273,150,42},"MIDNIGHT",WorldAction::Preset,0},
        {{440,350,70,42},"-1 H",WorldAction::Adjust,-60},
        {{520,350,70,42},"+1 H",WorldAction::Adjust,60},
        {{600,350,70,42},"-1 M",WorldAction::Adjust,-1},
        {{680,350,70,42},"+1 M",WorldAction::Adjust,1},
        {{600,414,150,38},"RESUME",WorldAction::Close,0}
    };
    const WorldButton* worldHit()const{
        for(const auto& b:worldButtons)if(b.box.contains(mouseX,mouseY))return &b;
        return nullptr;
    }
    const std::vector<Vertex>& drawWorld(int w,int h,const std::string& time,bool fly){
        layout(w,h);mesh.clear();
        V gold{.73f,.56f,.31f},paper{.95f,.87f,.69f};
        frame({180,65,600,410},gold,{.16f,.13f,.10f},3);
        text(210,87,"WORLD",4,paper);
        text(210,138,"TELEPORT",2,gold);
        text(440,138,"TIME",2,gold);
        text(630,114,time.c_str(),4,paper);
        rect(419,137,1,255,gold);
        text(440,326,"ADJUST TIME",1.8f,gold);
        const auto* hot=worldHit();
        for(const auto& b:worldButtons){
            auto r=b.box;
            frame(r,gold,&b==hot?V{.42f,.34f,.21f}:V{.26f,.21f,.16f});
            text(r.x+12,r.y+13,b.label,2,paper);
            if(b.action==WorldAction::Flight)
                text(r.x+135,r.y+13,fly?"ON":"OFF",2,fly?V{.55f,.91f,.56f}:gold);
        }
        text(210,426,"P / ESC   BACK TO GAME",1.8f,gold);
        return mesh;
    }
    int settingsClick(float x,float y,int w,int h){
        layout(w,h);x=(x-ox)/scale;y=(y-oy)/scale;
        for(int i=0;i<5;++i)if(Rect{280.f,150.f+i*57.f,400.f,46.f}.contains(x,y))return i;
        return -1;
    }
    const std::vector<Vertex>& drawSettings(int w,int h,bool shadows,bool texture,bool wire,bool fullscreen){
        layout(w,h);mesh.clear();
        V gold{.73f,.56f,.31f},paper{.91f,.82f,.65f};
        frame({250,65,460,430},gold,{.16f,.13f,.10f},3);
        text(280,88,"SETTINGS",4,paper);
        text(280,126,"GRAPHICS",2,gold);
        const char* labels[]={"SUN SHADOWS","GRASS TEXTURE","WIREFRAME","FULLSCREEN","RESUME GAME"};
        bool values[]={shadows,texture,wire,fullscreen};
        for(int i=0;i<5;++i){
            float y=150.f+i*57.f;
            frame({280,y,400,46},gold,{.26f,.21f,.16f});
            text(296,y+15,labels[i],2,paper);
            if(i<4){
                rect(602,y+8,62,30,values[i]?V{.20f,.43f,.23f}:V{.40f,.22f,.19f});
                text(613,y+16,values[i]?"ON":"OFF",2,paper);
            }
        }
        text(280,455,"ESC BACK TO GAME",2,paper);
        return mesh;
    }
    bool open=false;
    void shutdownText(){
        for(auto& entry:uiFonts)if(entry.second)TTF_CloseFont(entry.second);
        uiFonts.clear();textCache.clear();fontPath.clear();
        if(ttfActive){TTF_Quit();ttfActive=false;}
    }
    ~Inventory(){shutdownText();}
    Inventory(const Inventory&)=delete;
    Inventory& operator=(const Inventory&)=delete;
    Inventory(){items[0]={4,1};items[1]={1,24};items[2]={2,16};items[3]={3,5};items[4]={6,3};items[5]={7,1};items[6]={8,1};items[7]={9,1};items[9]={5,12};items[10]={1,32};}
    int selectedId() const {return items[selected].id;}
    bool storeFurniture(int id){
        for(auto& slot:items)if(!slot.id){
            slot={id,1};
            return true;
        }
        return false;
    }
    void consumeFurniture(){if(Furniture::item(selectedId()))items[selected]={};}
    void pickupBar(float progress){
        rect(431,290,98,9,{.07f,.055f,.04f},.93f);
        rect(433,292,94,5,{.31f,.25f,.18f});
        rect(433,292,94*std::clamp(progress,0.f,1.f),5,{1.f,.78f,.35f});
    }
    void furnitureHint(const std::string& label){
        float w=24+9*label.size();
        rect(480-w*.5f,355,w,28,{.075f,.065f,.055f},.88f);
        text(492-w*.5f,364,label.c_str(),1.5f,{1,.81f,.49f});
    }
    bool swordEquipped() const {return items[selected].id==4 && items[selected].count>0;}
    bool flashlightEquipped() const {return items[selected].id==8 && items[selected].count>0;}
    bool bowEquipped() const {return items[selected].id==9 && items[selected].count>0;}
    bool rifleEquipped() const {return items[selected].id==7 && items[selected].count>0;}
    void select(int i){selected=(i+9)%9;}
    void scroll(int delta){select(selected-delta);}
    void pointer(float x,float y,int w,int h){layout(w,h);mouseX=(x-ox)/scale;mouseY=(y-oy)/scale;hover=hit();}
    bool close(){
        if(held.id){
            for(auto& s:items)if(s.id==held.id&&s.count<limit(s.id)){int n=std::min(held.count,limit(s.id)-s.count);s.count+=n;held.count-=n;if(!held.count){held={};break;}}
            if(held.id)for(auto& s:items)if(!s.id){s=held;held={};break;}
            if(held.id)return false;
        }
        open=false;return true;
    }
    void click(bool right){
        int i=hit();if(i<0)return;
        auto& s=items[i];
        if(!open){if(i<9)select(i);return;}
        if(right){
            if(!held.id&&s.id){held={s.id,(s.count+1)/2};s.count-=held.count;if(!s.count)s={};}
            else if(held.id&&(!s.id||s.id==held.id)&&s.count<limit(held.id)){s.id=held.id;++s.count;if(!--held.count)held={};}
        }else if(held.id&&s.id==held.id){int n=std::min(held.count,limit(s.id)-s.count);s.count+=n;held.count-=n;if(!held.count)held={};}
        else std::swap(s,held);
    }
    const std::vector<Vertex>& draw(int w,int h,int rounds=0,int reserve=0,bool reloading=false,bool hit=false,bool flashlightOn=false,bool watching=false,bool killed=false,float kick=0,float bowDraw=0){
        layout(w,h);mesh.clear();
        V gold{.73f,.56f,.31f},rim{.36f,.27f,.19f},dark{.16f,.13f,.10f},paper{.91f,.82f,.65f};
        if(open){
            frame({224,82,512,355},gold,{.24f,.19f,.14f},4);
            rect(232,90,496,46,{.34f,.25f,.17f});
            text(250,104,"INVENTORY",3,paper);text(630,112,"27 SLOTS",1.5f,paper);
            text(246,321,"LEFT CLICK MOVE / MERGE",1.5f,paper);
            text(246,339,"RIGHT CLICK SPLIT / PLACE ONE",1.5f,paper);
            text(246,373,"B / ESC CLOSE",1.5f,paper);
            if(hover>=0&&items[hover].id){text(246,396,name(items[hover].id),2,paper);}
        }else{
            if(!watching&&rifleEquipped()){
                float gap=3+5*kick;
                rect(479,269,2,2,paper);
                for(float side:{-1.f,1.f}){
                    float offset=side*(gap+2);
                    rect(478+offset,269.3f,4,1.4f,paper);
                    rect(479.3f,268+offset,1.4f,4,paper);
                }
            }else if(!watching){rect(473,269,14,2,paper);rect(479,263,2,14,paper);}
            if(hit&&!watching){
                V marker=killed?V{1,.19f,.09f}:V{1,.86f,.43f};
                for(float dx:{-1.f,1.f})for(float dy:{-1.f,1.f})
                    for(int j=5;j<(killed?13:10);++j)rect(479+j*dx,269+j*dy,2,2,marker);
            }
            text(246,453,name(items[selected].id),1.5f,paper);
            text(624,453,"B INVENTORY",1.5f,paper);
            if(bowEquipped()&&!watching){
                text(744,480,"HOLD LMB TO DRAW",1.5f,paper);
                text(744,502,"RELEASE TO FIRE",1.5f,paper);
                if(bowDraw>0){
                    rect(448,295,64,6,dark);
                    rect(450,297,60*bowDraw,2,bowDraw>=1?V{.55f,1,.48f}:gold);
                }
            }
            if(flashlightEquipped()){
                text(744,480,flashlightOn?"LIGHT ON":"LIGHT OFF",1.5f,paper);
                text(744,502,"F / CLICK",1.5f,paper);
            }
            if(rifleEquipped()){
                char ammo[64];std::snprintf(ammo,sizeof(ammo),"AMMO %d / %d",rounds,reserve);
                text(744,480,ammo,1.5f,paper);
                text(744,502,reloading?"RELOADING":"R RELOAD",1.5f,paper);
            }
        }
        frame({238,466,480,64},rim,dark,3);
        for(int i=0;i<slots;++i){
            if(i>=9&&!open)break;
            Rect r=slotRect(i);
            V edge=(i==selected||open&&i==hover)?gold:rim;
            frame(r,edge,{.21f,.18f,.15f},i==selected?3:2);
            stack(items[i],r.x,r.y);
            if(i<9){char n[2]={char('1'+i),0};text(r.x+4,r.y+4,n,1.5f,paper);}
        }
        if(open&&held.id)stack(held,mouseX+7,mouseY+7);
        return mesh;
    }
};
