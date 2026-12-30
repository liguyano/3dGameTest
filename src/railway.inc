namespace Rail {
constexpr V iron{.18f,.21f,.24f},silver{.75f,.79f,.8f},cream{.97f,.96f,.89f},
    teal{.025f,.43f,.42f},yellow{1,.71f,.12f},blue{.11f,.22f,.31f};
void track(int s){
    V a=point(float(s)),b=point(float(s+1));
    auto strip=[&](float x,float y,float w,V c){
        meshTint=c;
        V l{x-w/2,y,0},r{x+w/2,y,0};
        quad(plus(a,l),plus(b,l),plus(b,r),plus(a,r));
    };
    strip(0,.045f,3.1f,{.34f,.32f,.29f});
    Farm::post(plus(a,{0,.045f,0}),2.22f,.075f,.24f,{.43f,.37f,.31f});
    for(float side:{-1.f,1.f}){
        V rail{side*.534f,.157f,0};
        Farm::strut(plus(a,rail),plus(b,rail),.063f,iron);
        strip(rail.x,.224f,.092f,silver);
    }
    if(s%20==0){
        V mast=plus(a,{-2.34f,0,0});
        Farm::post(mast,.16f,6.75f,.16f,silver,true);
        Farm::post(plus(mast,{0,.5f,0}),.19f,.48f,.19f,yellow);
        Farm::post(plus(a,{-1,5.77f,0}),2.91f,.09f,.09f,iron);
        Farm::strut(plus(mast,{0,4.52f,0}),plus(a,{-.76f,5.79f,0}),.05f,iron);
        Farm::strut(plus(mast,{0,6.62f,0}),plus(a,{0,6.28f,0}),.04f,iron);
        for(int j=0;j<4;++j){
            auto cable=[&](int n,float height){
                return plus(point(float(s+n*5)),{0,height,0});
            };
            float h=6.28f-.064f*j*(4-j);
            Farm::strut(cable(j,h),cable(j+1,6.28f-.064f*(j+1)*(3-j)),.016f,iron);
            Farm::strut(cable(j,5.55f),cable(j+1,5.55f),.02f,iron);
            Farm::strut(cable(j,h),cable(j,5.55f),.013f,iron);
        }
    }
}
void stream(int tx,int tz){
    if(tx< -1||tx>1||tz<1||tz>64)return;
    int first=std::max(21,tz*Wild::size-30);
    for(int s=first;s<=2018 && s<(tz+1)*Wild::size-27;++s){
        V p=point(float(s));
        if(Wild::tile(p.x)==tx && Wild::tile(p.z)==tz)track(s);
    }
}
void station(int i,Inventory& font){
    V p=point(i*spacing);
    auto post=[&](float x,float y,float z,float w,float h,float d,V c,bool solid=false){
        Farm::post(plus(p,{x+east*z,y,z}),w,h,d,c,solid);
    };
    for(int j=-8;j<8;++j){
        post(3.21f,-.035f,j*2+1,3.36f,platform+.035f,2,silver,true);
        post(1.91f,platform,j*2+1,.32f,.012f,1.95f,yellow);
        post(2.21f,platform,j*2+1,.08f,.015f,2,cream);
    }
    float access=i==last?-7.5f:-11.f;
    for(int j=0;j<6;++j)post(5.05f+.32f*j,0,access,.32f,.16f*(6-j),2.6f,iron,true);
    float start=p.x+6.4f,end=i==last?53.2f:TownRoute::center(p.z-11)-3.42f;
    // Copy the same grid diagonal as the streamed ground, including hills.
    float row=std::round(p.z+access);
    meshTint={.56f,.54f,.49f};
    auto corner=[](float x,float z){return V{x,terrainHeight(x,z)+.027f,z};};
    for(float x=std::floor(start);x<end;x+=1)for(float z=row-1;z<row+1;z+=1){
        float b=std::min(x+1,end);
        quad(corner(x,z),corner(x,z+1),corner(b,z+1),corner(b,z));
    }
    if(i==last)Farm::post({52,p.y-.04f,2020.5f},2.4f,.09f,1.f,silver,true);
    for(float z:{-6.f,0.f,7.f}){
        post(4.56f,platform,z,.15f,2.94f,.16f,iron,true);
        post(3.45f,3.94f,z,2.7f,.12f,.13f,iron);
    }
    post(3.34f,4.06f,0,3.4f,.17f,16.6f,teal);
    for(float z:{-4.f,4.f}){
        post(4.39f,platform,z,.61f,.46f,2.68f,blue,true);
        post(4.69f,1.57f,z,.09f,.48f,2.68f,teal);
        auto first=sceneVertices.size();
        post(3.5f,3.98f,z,.26f,.07f,2.54f,cream);
        for(size_t k=first;k<sceneVertices.size();++k)sceneVertices[k].normal={};
    }
    const char* jp[]={u8"神社前",u8"川辺",u8"青葉の森",u8"見晴台",u8"町中央"};
    for(float side:{-1.f,1.f}){
        float x=side<0?4.46f:4.67f;
        post(x,2.41f,0,.078f,1.19f,3.6f,cream);
        post(x+.048f*side,2.5f,0,.024f,.19f,3.6f,teal);
        auto line=[&](const char* label,float y,float h){
            meshTint=iron;
            font.signText(label,names[i],3.25f,h,[&](float u,float v,float w,float height){
                auto at=[&](float a,float b){return plus(p,{x+.07f*side,y+b,-side*a});};
                quad(at(u,v),at(u+w,v),at(u+w,v+height),at(u,v+height));
            });
        };
        line(jp[i],3.3f,.4f);
        line(names[i],2.89f,.21f);
    }
}

// Each carriage is baked in local coordinates. The vertex shader moves it
// together with its lights, sliding door leaves and shadow geometry.
void carriage(int i,Inventory& font){
    int base=40+i*4;
    auto part=[&](float x,float y,float z,float w,float h,float d,V c,int slide=0,bool lit=false){
        size_t first=sceneVertices.size();
        Farm::post({x,y,z},w,h,d,c);
        for(size_t k=first;k<sceneVertices.size();++k){
            sceneVertices[k].part=float(base+slide);
            if(lit)sceneVertices[k].normal={};
        }
    };
    const float nose=i?1.f:-1.f;
    part(0,.85f,0,2.72f,.27f,14.72f,iron);
    part(0,1.08f,0,2.64f,.04f,14.6f,{.62f,.56f,.48f});
    part(0,3.47f,0,2.78f,.22f,14.8f,silver);
    part(0,3.69f,0,2.45f,.11f,14.6f,cream);
    part(0,.47f,0,1.91f,.4f,6.4f,iron);
    part(0,1,-nose*7.43f,1.76f,2.3f,.26f,iron);
    for(float s:{-1.f,1.f}){
        part(0,.44f,s*5.08f,2.08f,.43f,2.62f,iron);
        part(0,3.79f,s*3.74f,1.7f,.33f,2.8f,silver);
        part(s*.61f,3.43f,0,.13f,.04f,13.76f,cream,0,true);
        for(float z:{-6.96f,-4.28f,-2.08f,0.f,2.08f,4.28f,6.96f})
            part(s*1.33f,1.1f,z,.104f,2.39f,.14f,silver);
        for(float z:{-6.73f,0.f,6.73f}){
            float length=z==0?9.66f:1.24f;
            part(s*1.33f,1.12f,z,.1f,.91f,length,silver);
            part(s*1.33f,3.04f,z,.1f,.44f,length,cream);
            part(s*1.39f,1.61f,z,.04f,.31f,length,teal);
            part(s*1.39f,1.93f,z,.04f,.067f,length,yellow);
            part(s*1.24f,2.02f,z,.08f,.075f,length,iron);
        }
        for(float z:{-5.47f,5.47f})for(int leaf:{-1,1}){
            float a=z+leaf*.32f;
            int slide=leaf<0?1:2;
            part(s*1.28f,1.12f,a,.055f,.98f,.63f,teal,slide);
            part(s*1.28f,2.95f,a,.055f,.53f,.63f,teal,slide);
            for(float edge:{-.28f,.28f})part(s*1.28f,2.1f,a+edge,.05f,.85f,.07f,iron,slide);
        }
        for(float z:{-3.f,3.f}){
            part(s*.97f,1.12f,z,.58f,.43f,2.96f,blue);
            part(s*1.21f,1.55f,z,.11f,.45f,2.96f,teal);
            part(s*.75f,1.12f,z+1.48f,.045f,2.35f,.045f,silver);
        }
        for(int j=-5;j<=5;++j){
            part(s*.7f,2.98f,j*.8f,.03f,.46f,.03f,iron);
            part(s*.7f,2.93f,j*.8f,.038f,.054f,.19f,cream);
        }
        part(s*1.29f,2,nose*7.29f,.15f,1.42f,.15f,iron);
        part(s*.98f,1.68f,nose*7.396f,.46f,.19f,.036f,cream,3,true);
        part(s*1.05f,3.8f,0,.065f,.48f,.065f,iron);
    }
    part(0,1.07f,nose*7.29f,2.75f,1.04f,.18f,teal);
    part(0,2.03f,nose*7.39f,2.73f,.08f,.02f,yellow);
    part(0,3.09f,nose*7.29f,2.73f,.39f,.18f,iron);
    // Local service destination display above the windscreen.
    size_t display=sceneVertices.size();
    meshTint={1,.72f,.26f};
    font.signText(u8"普通  LOCAL","LOCAL",1.56f,.26f,[&](float u,float v,float w,float h){
        auto at=[&](float x,float y){return V{nose*x,3.28f+y,nose*7.39f};};
        quad(at(u,v),at(u+w,v),at(u+w,v+h),at(u,v+h));
    });
    for(size_t k=display;k<sceneVertices.size();++k){
        sceneVertices[k].part=float(base);
        sceneVertices[k].normal={};
    }
    part(0,2.09f,nose*7.29f,.09f,1,.18f,iron);
    part(0,.58f,nose*7.29f,.46f,.28f,.35f,iron);
    for(float z:{-5.94f,-4.22f,4.22f,5.94f})for(float side:{-1.f,1.f}){
        size_t first=sceneVertices.size();
        for(int k=0;k<12;++k){
            auto rim=[&](int a,float x){return V{side*x,.55f+.33f*std::sin(a*pi/6),z+.33f*std::cos(a*pi/6)};};
            meshTint=iron;
            tri({side*1.09f,.55f,z},rim(k,1.09f),rim(k+1,1.09f));
            meshTint=silver;
            quad(rim(k,1.09f),rim(k,.49f),rim(k+1,.49f),rim(k+1,1.09f));
        }
        for(size_t k=first;k<sceneVertices.size();++k)sceneVertices[k].part=float(base);
    }
    if(i==0){
        auto first=sceneVertices.size();
        for(float side:{-.46f,.46f}){
            Farm::strut({side,3.8f,-1},{side,4.64f,.37f},.048f,iron);
            Farm::strut({side,4.64f,.37f},{side,5.51f,-1},.045f,iron);
        }
        part(0,5.5f,-1,1.78f,.055f,.17f,iron);
        for(size_t k=first;k<sceneVertices.size();++k)sceneVertices[k].part=float(base);
    }
}
void bake(Shuttle& train){
    Inventory font;
    for(int i=0;i<=last;++i)station(i,font);
    for(int s=-18;s<=20;++s)track(s);
    for(int end:{-17,2017})Farm::post(point(end),2,.86f,.24f,yellow,true);
    carriage(0,font);carriage(1,font);
    train.body=house.size();
    house.resize(train.body+2);
    train.sync();
}
}
