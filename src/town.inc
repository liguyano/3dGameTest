namespace Town {
constexpr V beam{.29f,.145f,.08f}, oak{.66f,.39f,.19f}, paper{1,.91f,.68f},
            tile{.18f,.23f,.27f}, jade{.09f,.44f,.38f}, red{.82f,.2f,.12f};
constexpr V white{.96f,.97f,.95f}, steel{.55f,.6f,.62f}, glass{.25f,.45f,.56f};
constexpr float frontage=3.8f;

// The renderer treats zero normals as self-lit surfaces.
void illuminate(size_t first){
    for(size_t i=first;i<sceneVertices.size();++i)sceneVertices[i].normal={};
}
enum Shop { Market, Cafe, Books, Bakery, Inn };
struct Building {
    float facing,z;
    Shop kind;
    const char *name,*english;
    V accent;

    // u is right when looking into the shop, depth runs in from the threshold.
    V point(float u,float y,float depth)const{
        return {-facing*(frontage+depth),y,z-facing*u};
    }
    void box(float u,float y,float depth,float width,float h,float d,V c,bool solid=false)const{
        V p=point(u,y,depth);
        Block b{p.x-d/2,y,p.z-width/2,d,h,width,c.x,c.y,c.z,solid};
        boxDraw(b);
        if(solid)house.push_back(b);
    }

    void light(float u,float y,float d,float w,float h,float depth,V c)const{
        auto first=sceneVertices.size();
        box(u,y,d,w,h,depth,c);
        illuminate(first);
    }
    void signage(Inventory& letters)const{
        bool mart=kind==Market;
        V panel=mart?white:accent;
        box(0,2.56f,-.29f,6.72f,.79f,.68f,tile);
        light(0,2.59f,-.65f,6.7f,.72f,.05f,panel);
        if(mart){
            light(0,3.16f,-.69f,6.7f,.15f,.035f,jade);
            light(0,2.59f,-.69f,6.7f,.09f,.035f,{.07f,.37f,.82f});
        }
        auto first=sceneVertices.size();
        meshTint=mart?V{.025f,.29f,.38f}:white;
        letters.signText(name,english,5.8f,mart?.38f:.45f,[&](float u,float v,float w,float h){
            auto p=[&](float a,float b){return point(a,2.92f+b,-.685f);};
            quad(p(u,v),p(u+w,v),p(u+w,v+h),p(u,v+h));
        });
        illuminate(first);

        // Double-sided blade signs facing pedestrians on the approach.
        float edge=2.93f*facing;
        box(edge,3.2f,-.87f,.14f,.11f,1.84f,tile);
        box(edge,2.46f,-1.37f,.19f,1.64f,.8f,tile);
        const char* labels[][3]={{"2","4","H"},{u8"喫",u8"茶",u8"店"},{u8"本",u8"屋",""},
                                {u8"パ",u8"ン",""},{u8"ホ",u8"テ",u8"ル"}};
        for(float face:{-1.f,1.f}){
            light(edge+.1f*face,2.51f,-1.37f,.025f,1.54f,.73f,accent);
            first=sceneVertices.size();
            meshTint=white;
            for(int j=0;j<3;++j){
                const char* label=labels[kind][j];
                if(!*label)break;
                letters.signText(label,"-",.49f,.36f,[&](float u,float v,float w,float h){
                    auto p=[&](float a,float b){return point(edge+.12f*face,3.76f-.48f*j+b,-1.37f+face*a);};
                    quad(p(u,v),p(u+w,v),p(u+w,v+h),p(u,v+h));
                });
            }
            illuminate(first);
        }
    }
    void upstairs(int floor,V wall)const{
        float y=3.36f+floor*2.85f;
        box(0,y,2.65f,6.6f,2.85f,5.3f,wall,true);
        for(float s:{-1.f,1.f}){
            float u=s*1.56f;
            box(u,y+.26f,-.045f,2.52f,2.14f,.11f,tile);
            for(float a:{-.6f,.6f}){
                box(u+a,y+.34f,-.11f,1.13f,1.98f,.04f,glass);
                box(u+a,y+2.04f,-.14f,1.13f,.26f,.03f,{.46f,.65f,.73f});
            }
            for(float d:{1.29f,3.93f}){
                box(s*3.32f,y+.94f,d,.09f,1.36f,1.5f,tile);
                for(float a:{-.35f,.35f})box(s*3.38f,y+1,d+a,.05f,1.24f,.63f,glass);
            }
        }
        box(0,y,-.47f,6.67f,.18f,1.02f,white,true);
        box(0,y+.18f,-.9f,6.64f,.64f,.12f,wall,true);
        box(0,y+1.14f,-.9f,6.67f,.065f,.09f,tile);
        for(int i=-6;i<=6;++i)box(.54f*i,y+.82f,-.9f,.04f,.32f,.04f,tile);
        for(float a:{-3.26f,3.26f})box(a,y+.18f,-.43f,.1f,.96f,.93f,wall);
        box(2.37f,y+.19f,-.41f,.96f,.71f,.47f,white);
    }
    void vending()const{
        box(2.52f,.09f,-.52f,1.12f,1.94f,.73f,red,true);
        light(2.52f,.97f,-.9f,1,.92f,.045f,{.84f,.94f,1});
        for(int j=0;j<3;++j)for(int i=0;i<6;++i){
            float x=2.12f+i*.16f,y=1.06f+j*.29f;
            V colors[]={red,jade,{.98f,.68f,.04f},glass};
            light(x,y,-.94f,.102f,.171f,.05f,colors[(i+j)%4]);
            light(x,y+.17f,-.94f,.062f,.034f,.04f,white);
            light(x,y-.061f,-.94f,.08f,.031f,.03f,tile);
        }
        box(2.87f,.57f,-.91f,.28f,.31f,.063f,tile);
        light(2.87f,.77f,-.95f,.19f,.053f,.03f,jade);
        box(2.52f,.21f,-.91f,.74f,.2f,.06f,tile);
    }
    void facade(Inventory& letters)const{
        V wall=kind==Cafe?V{.88f,.84f,.72f}:kind==Inn?V{.7f,.73f,.76f}:white;
        box(0,0,2.65f,6.6f,.105f,5.4f,kind==Market?white:oak,true);
        box(0,.105f,5.22f,6.6f,3.2f,.16f,wall,true);
        box(0,3.14f,2.65f,6.6f,.22f,5.4f,white,true);
        for(float s:{-1.f,1.f}){
            box(3.22f*s,.105f,2.6f,.16f,3.2f,5.2f,wall,true);
            box(3.3f*s,.11f,2.63f,.09f,.26f,5.35f,steel);
            for(float d:{1.38f,3.9f}){
                box(3.32f*s,1.14f,d,.12f,1.12f,1.8f,tile);
                for(float a:{-.43f,.43f})box(3.39f*s,1.19f,d+a,.04f,1.02f,.78f,glass);
            }
            box(2.1f*s,.105f,0,2.4f,.2f,.16f,tile,true);
            for(float u:{.9f,2.08f,3.22f})box(u*s,.105f,0,.077f,2.48f,.13f,tile,true);
            V p=point(2.08f*s,.3f,0);
            house.push_back({p.x-.02f,p.y,p.z-1.17f,.04f,2.26f,2.34f,.47f,.75f,.88f,true,true});
            box(2.08f*s,1.05f,0,2.35f,.058f,.066f,accent);
            box(2.08f*s,2.17f,0,2.35f,.065f,.098f,tile);
            for(float d:{1.2f,3.6f})light(1.52f*s,3.09f,d,2,.045f,.26f,white);
            if(kind==Cafe||kind==Bakery){
                box(2.43f*s,.09f,-.47f,1.21f,.42f,.58f,steel,true);
                for(int i=-2;i<=2;++i)box(2.43f*s+i*.23f,.51f,-.47f,.239f,.39f-.07f*std::abs(i),.5f,{.21f,.52f,.23f});
            }
        }
        int levels=kind==Inn?2:kind==Market?0:1;
        for(int i=0;i<levels;++i)upstairs(i,wall);
        float roof=3.36f+levels*2.85f;
        box(0,roof,2.4f,6.94f,.19f,6.25f,steel);
        box(0,roof+.19f,2.65f,6.52f,.13f,5.28f,wall);
        box(-1.9f,roof+.32f,3,1.48f,.94f,1.03f,white);
        for(int i=0;i<6;++i)box(-1.9f,roof+.43f+.12f*i,2.47f,1.25f,.055f,.04f,steel);
        signage(letters);
        if(kind==Market)vending();
    }
    void shelves()const{
        constexpr V goods[]={red,jade,paper,{.96f,.63f,.1f},{.2f,.42f,.78f}};
        for(float u:{-1.44f,1.44f}){
            box(u,.11f,4.86f,2.77f,2.03f,.49f,beam,true);
            for(int row=0;row<4;++row){
                float y=.25f+row*.46f;
                box(u,y,4.53f,2.77f,.06f,.38f,oak);
                for(int i=0;i<10;++i){
                    float a=u+(i-4.5f)*.26f;
                    float h=.22f+.045f*((i+row)%4);
                    V c=goods[(i/2+row*2)%5];
                    box(a,y+.06f,4.49f,.21f,h,.2f,c);
                    box(a,y+.13f,4.38f,.19f,.045f,.03f,paper);
                }
            }
        }
    }
    // Low-poly produce and loaves share a small eight-sided mesh profile.
    void food(float u,float y,float d,V size,V color)const{
        V p=point(u,y,d);
        meshPush();meshTranslate(p.x,p.y,p.z);meshScale(size.x,size.y,size.z);
        meshTint=color;
        for(int i=0;i<8;++i)for(int j=-2;j<2;++j){
            float a=i*pi/4,b=(i+1)*pi/4,c=j*pi/4,e=(j+1)*pi/4;
            quad(spherePoint(a,c),spherePoint(a,e),spherePoint(b,e),spherePoint(b,c));
        }
        meshPop();
    }
    void interior()const{
        if(kind==Market||kind==Books)shelves();
        if(kind==Inn){
            for(float s:{-1.f,1.f}){
                box(1.65f*s,.11f,3.78f,1.85f,.36f,2.5f,beam,true);
                box(1.65f*s,.47f,3.78f,1.8f,.17f,2.46f,paper,true);
                box(1.65f*s,.64f,3.35f,1.82f,.09f,1.54f,accent);
                box(1.65f*s,.64f,4.61f,1.21f,.16f,.55f,paper);
            }
            return;
        }
        box(-1.68f,.11f,2.15f,2.46f,.86f,.78f,accent,true);
        box(-1.68f,.97f,2.15f,2.56f,.09f,.88f,oak,true);
        box(-.88f,1.06f,2.15f,.5f,.25f,.37f,tile);
        box(-.88f,1.14f,1.96f,.38f,.1f,.03f,jade);
        if(kind==Cafe||kind==Bakery){
            box(-1.68f,.11f,4.56f,2.69f,.89f,.94f,beam,true);
            box(-1.68f,1,4.56f,2.78f,.11f,1,paper);
            box(-2,1.11f,4.6f,1.24f,.91f,.85f,tile);
            box(-2,1.24f,4.15f,.98f,.52f,.08f,beam);
            for(int i=0;i<4;++i){
                float u=-2.56f+.33f*i;
                if(kind==Bakery){
                    food(u,1.06f,2.15f,{.25f,.12f,.14f},{.96f,.58f,.2f});
                }else box(u,1.06f,2.12f,.17f,.2f,.17f,paper);
            }
        }
        if(kind==Market){
            box(2.18f,.11f,2.44f,1.45f,.78f,2.32f,beam,true);
            for(int j=0;j<3;++j){
                box(2.18f,.89f,1.69f+j*.75f,1.51f,.12f,.69f,oak);
                for(int i=0;i<5;++i)for(float d:{1.54f,1.84f}){
                    food(1.64f+i*.27f,1.01f,d+j*.75f,{.12f,.12f,.12f},
                         j==0?red:j==1?jade:V{1,.68f,.12f});
                }
            }
        }else{
            for(float d:{1.83f,3.55f}){
                box(1.76f,.11f,d,.28f,.72f,.28f,beam,true);
                box(1.76f,.83f,d,1.24f,.09f,.9f,oak,true);
                for(float u:{.83f,2.69f})box(u,.11f,d,.42f,.44f,.43f,accent,true);
                box(1.76f,.92f,d,.38f,.07f,.28f,paper);
            }
        }
    }
};

void street(){
    using Farm::post;
    using Farm::strut;
    // Match the footpath to the shop floors.
    post({0,-.025f,23.35f},4.8f,.04f,27.3f,{.29f,.31f,.335f});
    for(float side:{-1.f,1.f}){
        post({side*2.14f,.016f,23.35f},.095f,.004f,27.3f,white);
        for(int i=0;i<21;++i){
            float z=10.35f+i*1.3f;
            post({side*3.1f,0,z},1.4f,.093f,1.3f,{.69f,.69f,.66f},true);
            post({side*2.49f,.093f,z},.17f,.011f,1.282f,steel);
            post({side*3.18f,.093f,z-.643f},1.18f,.003f,.014f,steel);
            if(i%5==2){
                post({side*2.3f,.016f,z},.19f,.004f,.58f,tile);
                for(int j=-3;j<=3;++j)post({side*2.3f,.02f,z+.075f*j},.18f,.004f,.021f,steel);
            }
        }
    }
    for(int i=-3;i<=3;++i)post({i*.61f,.016f,19.48f},.34f,.006f,1.54f,white);
    post({0,.016f,17.88f},4.17f,.006f,.18f,white);
    roadSection(frontage,18.6f,5.2f,1.6f,false);
    roadSection(7.4f,20.2f,1.6f,1.5f,true);
    for(float z:{11.f,21.f,31.f}){
        post({2.66f,.09f,z},.19f,7.3f,.19f,steel,true);
        for(int j=0;j<4;++j)post({2.66f,.5f+.2f*j,z},.2f,.1f,.2f,{.99f,.68f,.08f});
        post({2.66f,7.13f,z},1.68f,.1f,.11f,tile);
        post({2.15f,4.57f,z},1.1f,.075f,.08f,steel);
        post({1.6f,4.45f,z},.59f,.14f,.26f,tile);
        auto start=sceneVertices.size();
        post({1.6f,4.42f,z},.5f,.04f,.21f,white);
        illuminate(start);
        for(float x:{1.98f,2.44f,3.28f}){
            post({x,7.23f,z},.09f,.21f,.09f,white);
            if(z==31)continue;
            auto wire=[&](float t){return V{x,7.44f-1.45f*t*(1-t),z+10*t};};
            for(int i=0;i<10;++i)strut(wire(i*.1f),wire((i+1)*.1f),.018f,tile);
        }
    }
}
}

#include "apartments.inc"

void drawTown(){
    using namespace Town;
    TownRoute::approach();
    const auto firstVertex=sceneVertices.size(),firstBlock=house.size();
    Town::street();
    const Building street[]={
        {1,15,Market,u8"みどりマート   MIDORI MART","MIDORI MART",jade},
        {-1,15,Cafe,u8"喫茶 ミナト   CAFE","MINATO CAFE",{.48f,.25f,.17f}},
        {1,24,Books,u8"青葉書店   BOOKS","AOBA BOOKS",{.08f,.27f,.59f}},
        {-1,33,Bakery,u8"パン工房   BAKERY","BAKERY",{.88f,.36f,.08f}},
        {1,33,Inn,u8"ホテル松風   HOTEL","HOTEL",{.22f,.26f,.43f}}
    };
    Inventory letters;
    for(const auto& building:street){
        building.facade(letters);
        building.interior();
    }
    residences(letters);
    // Translate the baked mesh and its colliders together before baking glass.
    constexpr V offset=TownRoute::origin;
    for(size_t i=firstVertex;i<sceneVertices.size();++i)
        sceneVertices[i].pos=plus(sceneVertices[i].pos,offset);
    for(size_t i=firstBlock;i<house.size();++i){
        auto& b=house[i];
        b.x+=offset.x;b.y+=offset.y;b.z+=offset.z;
    }
}
