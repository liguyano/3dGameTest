namespace Farm {
void roadSigns(){
    Inventory lettering;
    const V timber{.37f,.20f,.095f},trim{.65f,.405f,.19f},cream{1,.94f,.73f};
    auto board=[&](float x,float z,bool warning){
        const float w=warning?1.58f:2.02f,h=warning?.66f:.9f;
        const float y=terrainHeight(x,z)+(warning?1.06f:1.47f);
        // Local horizontal axis points right when viewed from the road.
        auto at=[&](float u,float v,float depth){
            return warning?V{x+u,y+v,z+depth}:V{x-depth,y+v,z+u};
        };
        auto block=[&](float u,float v,float depth,float width,float height,float thickness,V color,bool solid=false){
            post(at(u,v,depth),warning?width:thickness,height,warning?thickness:width,color,solid);
        };
        for(float side:{-1.f,1.f}){
            float u=side*(w*.5f-.18f);
            V foot=at(u,0,0);
            float bottom=terrainHeight(foot.x,foot.z)-y-.2f;
            block(u,bottom,0,.115f,-bottom,.115f,timber,true);
            block(u,bottom,0,.19f,.36f,.19f,{.47f,.46f,.42f});
        }
        block(0,-h/2,0,w,h,.15f,timber,true);
        block(0,h/2,0,w+.13f,.065f,.25f,trim);
        block(0,h/2+.065f,0,w+.21f,.045f,.33f,{.22f,.205f,.17f});
        block(0,-h/2-.042f,0,w+.06f,.045f,.19f,trim);
        for(float face:{1.f,-1.f}){
            if(warning&&face<0)break;
            V ink=warning?V{.17f,.105f,.055f}:cream;
            block(0,-h/2+.05f,face*.081f,w-.1f,h-.1f,.016f,
                  warning?V{1,.735f,.19f}:V{.07f,.28f,.235f});
            for(float a:{-1.f,1.f})for(float b:{-1.f,1.f})
                block(a*(w/2-.088f),b*(h/2-.085f)-.014f,face*.092f,.028f,.028f,.01f,cream);
            auto point=[&](float u,float v){return at(face*u,v,face*.095f);};
            auto paint=[&](float u,float v,float width,float height){
                quad(point(u,v),point(u+width,v),point(u+width,v+height),point(u,v+height));
            };
            auto line=[&](const char* label,const char* fallback,float center,float width,float height){
                meshTint=ink;
                lettering.signText(label,fallback,width,height,[&](float u,float v,float a,float b){
                    paint(u+.19f,v+center,a,b);
                });
            };
            if(warning){
                meshTint={.78f,.135f,.055f};
                tri(point(-.659f,-.158f),point(-.311f,-.158f),point(-.485f,.176f));
                meshTint=cream;
                paint(-.505f,-.053f,.04f,.13f);paint(-.505f,-.12f,.04f,.039f);
                line(u8"用水路注意","CAUTION",.076f,.9f,.17f);
                line("OPEN CANAL","OPEN CANAL",-.127f,.82f,.083f);
            }else{
                meshTint=cream;
                paint(-.745f,-.18f,.10f,.215f);
                tri(point(-.878f,.035f),point(-.512f,.035f),point(-.695f,.24f));
                line(face>0?u8"棚田の里":u8"集落",face>0?"TERRACES":"VILLAGE",.115f,1.22f,.27f);
                line(face>0?"RICE TERRACES":"VILLAGE ROAD","ROAD",-.188f,1.18f,.119f);
            }
        }
    };
    board(26.5f,6.25f,false);
    board(81.5f,6.25f,false);
    for(int i=1;i<columns;++i)board(layout.edges[2][i]-1.95f,.79f,true);
}
}
