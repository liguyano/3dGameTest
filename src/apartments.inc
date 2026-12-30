namespace Town {
struct Apartment {
    float x,side;
    int floors;
    V wall,trim;
    const char* name;
    static constexpr float rise=2.8f;
    // Local u increases to the right when viewed from the lane.
    V at(float u,float y,float depth)const{return {x-side*u,y,24+side*(7.7f+depth)};}
    void box(float u,float y,float depth,float w,float h,float d,V color,bool solid=false)const{
        Farm::post(at(u,y,depth),w,h,d,color,solid);
    }
    void label(Inventory& font,const char* text,float u,float y,float depth,float w,float h)const{
        meshTint=white;
        font.signText(text,"APT",w,h,[&](float a,float b,float width,float height){
            auto p=[&](float i,float j){return at(u+i,y+j,depth);};
            quad(p(a,b),p(a+width,b),p(a+width,b+height),p(a,b+height));
        });
    }
    void rail(float u,float y,float d,float length)const{
        box(u,y,d,length,.49f,.095f,wall);

        // Keep the open metalwork visual while retaining a continuous collision barrier.
        V p=at(u,y,d);
        house.push_back({p.x-length/2,p.y,p.z-.0475f,length,1.06f,.095f,0,0,0,true});
        box(u,y+1,d,length,.062f,.082f,tile);
        int count=int(length/.24f)+1;
        for(int i=0;i<=count;++i)box(u+length*(float(i)/count-.5f),y+.49f,d,.029f,.52f,.04f,tile);
    }
    void stairs(float y)const{
        // Level entry at both ground and gallery height.
        box(-5.85f,y-.16f,-2.19f,1.2f,.16f,1.34f,steel,true);
        if(y>1){
            rail(-5.85f,y,-2.83f,1.2f);
            box(-6.41f,y,-2.19f,.08f,1.03f,1.34f,tile,true);
        }
        for(int i=0;i<16;++i){
            float u=-5.1f+.3f*i,top=y+(i+1)*rise/16;
            box(u,top-.16f,-2.19f,.301f,.16f,1.34f,steel,true);
            box(u-.13f,top,-2.19f,.044f,.008f,1.32f,tile);
            if(i%2==0)box(u,top,-2.83f,.038f,1,.045f,tile,true);
        }
        for(float d:{-2.84f,-1.54f}){
            Farm::strut(at(-5.25f,y-.08f,d),at(-.45f,y+rise-.08f,d),.09f,trim);
            Farm::strut(at(-5.25f,y+1.08f,d),at(-.45f,y+rise+1.08f,d),.042f,tile);
        }
        box(.26f,y+rise-.16f,-2.19f,1.42f,.16f,1.34f,steel,true);
        rail(.26f,y+rise,-2.83f,1.42f);
        box(.94f,y+rise,-2.19f,.08f,1.03f,1.34f,tile,true);
    }
    void studio()const{
        // Genkan, sleeping area and a small kitchenette in the vacant end unit.
        box(2.15f,.12f,2.8f,.12f,2.64f,5.6f,wall,true);
        box(6.23f,.12f,2.8f,.14f,2.64f,5.6f,wall,true);
        box(4.2f,.12f,5.53f,4.2f,2.64f,.14f,wall,true);
        box(2.36f,.12f,0,.52f,2.64f,.15f,wall,true);
        box(4.99f,.12f,0,2.62f,2.64f,.15f,wall,true);
        box(3.15f,2.29f,0,1.06f,.47f,.15f,wall,true);
        box(4.2f,.12f,3.18f,3.94f,.07f,4.45f,oak,true);
        for(int i=0;i<7;++i)box(2.5f+.55f*i,.19f,3.18f,.012f,.003f,4.44f,beam);
        box(5.74f,.19f,1.94f,.77f,.84f,1.94f,trim,true);
        box(5.74f,1.03f,1.94f,.8f,.06f,1.96f,white);
        box(5.74f,1.09f,1.66f,.48f,.015f,.68f,steel);
        box(5.22f,.19f,4.41f,1.38f,.32f,1.96f,white,true);
        box(5.22f,.51f,4.16f,1.4f,.1f,1.48f,trim);
        box(5.22f,.51f,5.1f,.93f,.16f,.37f,paper);
        box(2.79f,.19f,3.83f,.96f,.38f,1.12f,beam,true);
        box(3.68f,.19f,3.8f,.63f,.09f,.64f,jade);
        box(3.52f,1.03f,5.44f,2.12f,1.34f,.08f,glass);
        box(3.52f,1.03f,5.38f,.06f,1.34f,.06f,tile);
    }
    void build(Inventory& font)const{
        studio();
        for(int k=0;k<floors;++k){
            float y=.12f+k*rise;
            box(0,y-.16f,2.06f,12.75f,.16f,7.24f,steel,true);
            if(k)box(0,y,2.8f,12.6f,2.64f,5.6f,wall,true);
            else box(-2.1f,y,2.8f,8.4f,2.64f,5.6f,wall,true);
            if(k+1<floors)stairs(y);
            if(k){
                rail(-2.85f,y,-1.47f,4.8f);
                rail(3.66f,y,-1.47f,5.38f);
                if(k+1==floors)rail(-5.8f,y,-1.47f,1.1f);
            }
            for(float s:{-1.f,1.f}){
                box(6.31f*s,y+1.04f,2.9f,.08f,1.14f,2.37f,tile);
                for(float a:{-.56f,.56f})box(6.36f*s,y+1.1f,2.9f+a,.04f,1.02f,1.05f,glass);
                if(k)box(6.32f*s,y,-.76f,.08f,1.04f,1.52f,wall,true);
            }
            for(int j=0;j<3;++j){
                float u=(j-1)*4.2f;
                if(k||j!=2){
                    box(u-1.05f,y,-.04f,1.04f,2.15f,.12f,tile);
                    box(u-1.05f,y+.04f,-.11f,.9f,2.04f,.04f,trim);
                    box(u-.74f,y+.92f,-.17f,.13f,.05f,.08f,white);
                    box(u-1.05f,y+.49f,-.14f,.44f,.07f,.03f,tile);
                }
                box(u+.87f,y+1.1f,-.09f,1.43f,.86f,.07f,tile);
                for(float a:{-.33f,.33f})box(u+.87f+a,y+1.16f,-.14f,.59f,.74f,.035f,glass);
                box(u-.21f,y+1.42f,-.11f,.46f,.24f,.09f,tile);
                auto number=std::to_string((k+1)*100+j+1);
                label(font,number.c_str(),u-.21f,y+1.54f,-.165f,.39f,.165f);
                auto first=sceneVertices.size();
                box(u-.99f,y+2.38f,-.19f,.58f,.085f,.27f,paper);
                illuminate(first);
                // Rear sliding windows, balcony partitions and condenser cabinets.
                box(u,y-.15f,6.24f,4.2f,.15f,1.32f,steel,true);
                for(float a:{-.68f,.68f})box(u+a,y+.1f,5.64f,1.29f,2.05f,.08f,glass);
                box(u-2.06f,y,6.24f,.08f,1.98f,1.3f,wall,true);
                box(u+1.51f,y,6.04f,.84f,.69f,.46f,white);
                for(int i=0;i<5;++i)box(u+1.51f,y+.11f+.11f*i,6.28f,.68f,.036f,.04f,steel);
            }
            rail(0,y,6.86f,12.6f);
        }
        float h=floors*rise;
        box(0,h-.04f,2.61f,13.07f,.22f,8.62f,trim,true);
        box(0,h+.18f,2.61f,12.94f,.08f,8.54f,white);
        for(float u:{-6.24f,-2.1f,2.1f,6.24f})box(u,0,-1.34f,.15f,h,.15f,trim,true);
        box(-6.39f,0,-2.75f,.14f,h-rise,.14f,trim,true);
        box(.87f,0,-2.75f,.14f,h-rise,.14f,trim,true);
        box(4.48f,2.17f,-1.58f,3.31f,.57f,.12f,trim);
        label(font,name,4.48f,2.45f,-1.65f,3.05f,.35f);
        for(int i=0;i<floors;++i)for(int j=0;j<3;++j){
            float u=4.86f+.39f*j;
            box(u,.72f+i*.24f,-1.35f,.37f,.23f,.32f,steel);
            box(u,.85f+i*.24f,-1.52f,.27f,.046f,.03f,tile);
        }
        box(5.25f,.12f,-1.35f,1.18f,.61f,.36f,trim,true);
    }
};
void residences(Inventory& font){
    using Farm::post;
    const V asphalt{.32f,.33f,.35f};
    post({24,-.02f,24},43.2f,.035f,4.6f,asphalt);
    for(float s:{-1.f,1.f}){
        post({24,.016f,24+s*2.07f},43.2f,.005f,.092f,white);
        post({29,0,24+s*3.51f},33.2f,.09f,2.42f,steel,true);
    }
    post({29,0,30.71f},33.2f,.09f,4.f,steel,true);
    post({21.4f,0,17.29f},18.f,.09f,4.f,steel,true);
    const Apartment homes[]={
        {21,1,2,{.95f,.9f,.76f},{.25f,.41f,.39f},u8"コーポ青葉"},
        {22,-1,3,{.9f,.86f,.82f},{.55f,.28f,.19f},u8"ハイツ桜"},
        {38,1,3,{.81f,.86f,.9f},{.22f,.32f,.48f},u8"メゾン川辺"}
    };
    for(const auto& home:homes)home.build(font);
    post({38,0,15.68f},15.2f,.05f,7.24f,asphalt,true);
    for(int i=0;i<=6;++i){
        float x=30.8f+i*2.4f;
        post({x,.05f,15.8f},.09f,.007f,5.8f,white);
        if(i<6)post({x+1.2f,.05f,13.6f},1.36f,.13f,.22f,steel,true);
    }
    for(int i=0;i<15;++i){
        float x=31.f+i;
        post({x,0,11.55f},1,.48f,.54f,steel,true);
        post({x,.48f,11.55f},1,.55f+.1f*(i%3),.63f,{.19f,.43f,.2f});
    }
}
}
