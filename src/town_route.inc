namespace TownRoute {
// Each row belongs to the tile under its centre. Neighbouring rows share
// their end vertices, including when the route crosses a tile sideways.
void segment(float z,float next){
    auto point=[](float row,float lateral,float lift){
        return V{center(row)+lateral,grade(row)+lift,row};
    };
    auto strip=[&](float a,float b,float y,V c){
        meshTint=c;
        quad(point(z,a,y),point(next,a,y),point(next,b,y),point(z,b,y));
    };
    auto span=[&](float row){
        return 2.4f+.6f*std::min(smooth((row-start)/28),smooth((end-row)/28));
    };
    float width=span(z),w=span(next);
    auto edge=[&](float side,float a,float b,float lift,V color){
        if(side<0)std::swap(a,b);
        meshTint=color;
        quad(point(z,side*(width+a),lift),point(next,side*(w+a),lift),
             point(next,side*(w+b),lift),point(z,side*(width+b),lift));
    };
    meshTint={.285f,.302f,.325f};
    quad(point(z,-width,.015f),point(next,-w,.015f),point(next,w,.015f),point(z,width,.015f));
    for(float side:{-1.f,1.f}){
        edge(side,-.32f,-.21f,.021f,{.96f,.96f,.91f});
        edge(side,0,.43f,.014f,{.48f,.47f,.44f});
        if(int(z)%32==16){
            V foot=point(z,side*(width+.97f),0);
            Farm::post(foot,.11f,.83f,.11f,{.9f,.9f,.86f},true);
            Farm::post(plus(foot,{0,.63f,0}),.12f,.14f,.12f,{.96f,.5f,.07f});
        }
    }
    if(z>35 && z<end-25 && int(z)%9<4)strip(-.06f,.06f,.021f,{.98f,.75f,.29f});
}
void stream(int tx,int tz){
    if(tx<0||tx>2||tz<1||tz>Wild::tile(end))return;
    for(int row=std::max(groundHalfExtent,tz*Wild::size);row<(tz+1)*Wild::size && row<end;++row){
        if(Wild::tile(center(row))==tx)segment(row,std::min(row+1.f,end));
    }
}
// Follow the same piecewise-linear centreline as the asphalt, including slope.
float segmentLength(float a,float b){
    return std::hypot(b-a,center(b)-center(a),grade(b)-grade(a));
}
void sign(Inventory& letters,float x,float z,int fromHome,int toTown){
    const V navy{.045f,.19f,.42f},white{.98f,.98f,.96f};
    float y=terrainHeight(x,z);
    Farm::post({x,y-.1f,z},.11f,2.94f,.11f,{.48f,.5f,.53f},true);
    Farm::post({x,y+1.98f,z},2.18f,.86f,.1f,white,true);
    for(float face:{-1.f,1.f}){
        bool outbound=face<0;
        if(!outbound && !fromHome)continue;
        int meters=outbound?toTown:fromHome;
        std::string distance;
        if(meters<100)distance=std::to_string(meters)+" m";
        else{
            int tenths=(meters+50)/100;
            distance=std::to_string(tenths/10);
            if(tenths%10)distance+="."+std::to_string(tenths%10);
            distance+=" km";
        }
        std::string label=(outbound?u8"市街地  ":u8"自宅  ")+distance;
        std::string fallback=(outbound?"TOWN  ":"HOME  ")+distance;
        Farm::post({x,y+2.02f,z+face*.061f},2.1f,.78f,.025f,navy);
        auto at=[&](float u,float v){return V{x+face*u,y+2.41f+v,z+face*.08f};};
        auto paint=[&](float u,float v,float w,float h){
            quad(at(u,v),at(u+w,v),at(u+w,v+h),at(u,v+h));
        };
        meshTint=white;
        auto first=sceneVertices.size();
        letters.signText(label.c_str(),fallback.c_str(),1.54f,.36f,[&](float u,float v,float w,float h){
            paint(u+.18f,v,w,h);
        });
        paint(-.855f,-.22f,.07f,.32f);
        tri(at(-.98f,.08f),at(-.66f,.08f),at(-.82f,.26f));
        for(size_t i=first;i<sceneVertices.size();++i)sceneVertices[i].normal={};
    }
}
void approach(){
    segment(start,10);
    for(int row=10;row<groundHalfExtent;++row)segment(row,row+1);
    Inventory letters;
    // Bake the few boards once so crossing a streaming boundary never rebuilds text.
    double travelled=0;
    std::vector<float> markers;
    constexpr int spacing=500;
    for(float a=start;a<end;){
        float b=std::min(end,std::floor(a)+1);
        float length=segmentLength(a,b);
        int target=spacing*int(markers.size()+1);
        if(travelled+length>=target)
            markers.push_back(a+(b-a)*float((target-travelled)/length));
        travelled+=length;
        a=b;
    }
    int total=int(std::round(travelled));
    sign(letters,5.62f,12,0,total);
    int distance=0;
    for(float z:markers){
        distance+=spacing;
        sign(letters,center(z)+4.55f,z,distance,total-distance);
    }
}
}
