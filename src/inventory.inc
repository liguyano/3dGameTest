// Inventory model and resolution-independent screen-space UI geometry.
#include <array>
#include <cstdio>
#include <string>
#include <cstring>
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
    const char* name(int id)const{
        switch(id){case 1:return "WOOD";case 2:return "STONE";case 3:return "APPLE";case 4:return "SWORD";case 5:return "WOOL";case 6:return "BREAD";case 7:return "RIFLE";default:return "EMPTY";}
    }
    int limit(int id)const{return (id==4||id==7)?1:64;}
    Rect slotRect(int i)const{
        if(i<9)return {246.f+52*i,474,48,48};
        return {246.f+52*((i-9)%9),154.f+52*((i-9)/9),48,48};
    }
    void rect(float x,float y,float w,float h,V color){
        auto p=[&](float a,float b){return V{2*(ox+a*scale)/screenW-1,1-2*(oy+b*scale)/screenH,0};};
        V a=p(x,y),b=p(x+w,y),c=p(x+w,y+h),d=p(x,y+h);
        for(V v:{a,b,c,a,c,d})mesh.push_back({v,{0,0,0},color,-1});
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
        case ':':return "00000001000010000000001000010000000";
        default:return "00000000000000000000000000000000000";
        }
    }
    void text(float x,float y,const char* s,float p,V color){
        for(;*s;++s,x+=6*p){const char* g=glyph(*s);for(int j=0;j<7;++j)for(int i=0;i<5;++i)if(g[j*5+i]=='1')rect(x+i*p,y+j*p,p,p,color);}
    }
    void icon(int id,float x,float y){
        const V brown{.45f,.25f,.12f},tan{.76f,.50f,.24f},gray{.55f,.58f,.59f},light{.82f,.84f,.81f};
        switch(id){
        case 1:rect(x+3,y+8,28,19,brown);rect(x+3,y+8,8,19,tan);rect(x+12,y+11,19,3,tan);rect(x+12,y+20,19,2,tan);break;
        case 2:rect(x+6,y+9,23,21,gray);rect(x+10,y+5,15,5,light);rect(x+6,y+9,5,17,light);rect(x+16,y+22,13,8,{.32f,.35f,.36f});break;
        case 3:rect(x+8,y+10,21,21,{.76f,.12f,.10f});rect(x+4,y+14,29,12,{.86f,.20f,.15f});rect(x+17,y+4,3,7,brown);rect(x+20,y+4,9,4,{.28f,.60f,.23f});break;
        case 4:for(int i=0;i<6;++i)rect(x+8+i*4,y+23-i*4,7,7,light);rect(x+4,y+21,14,4,tan);rect(x+9,y+26,4,9,brown);break;
        case 5:rect(x+5,y+10,26,19,light);rect(x+10,y+5,16,7,{.96f,.94f,.87f});rect(x+9,y+13,8,8,{.95f,.94f,.90f});break;
        case 7:rect(x+1,y+12,29,6,gray);rect(x+4,y+16,10,5,{.27f,.29f,.31f});rect(x+14,y+18,5,11,gray);rect(x+28,y+13,8,3,light);rect(x+14,y+8,9,4,gray);break;
        case 6:rect(x+4,y+11,28,17,tan);rect(x+8,y+7,20,7,{.89f,.65f,.32f});for(int i=0;i<3;++i)rect(x+9+7*i,y+12,3,8,{.96f,.79f,.46f});break;
        }
    }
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
    Inventory(){items[0]={4,1};items[1]={1,24};items[2]={2,16};items[3]={3,5};items[4]={6,3};items[5]={7,1};items[9]={5,12};items[10]={1,32};}
    bool swordEquipped() const {return items[selected].id==4 && items[selected].count>0;}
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
    const std::vector<Vertex>& draw(int w,int h,int rounds=0,int reserve=0,bool reloading=false,bool hit=false){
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
            rect(473,269,14,2,paper);rect(479,263,2,14,paper);
            text(246,453,name(items[selected].id),1.5f,paper);
            text(624,453,"B INVENTORY",1.5f,paper);
            if(rifleEquipped()){
                char ammo[64];std::snprintf(ammo,sizeof(ammo),"AMMO %d / %d",rounds,reserve);
                text(744,480,ammo,1.5f,paper);
                text(744,502,reloading?"RELOADING":"R RELOAD",1.5f,paper);
                if(hit){rect(470,260,6,2,{1,.7f,.2f});rect(484,278,6,2,{1,.7f,.2f});rect(484,260,6,2,{1,.7f,.2f});rect(470,278,6,2,{1,.7f,.2f});}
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
