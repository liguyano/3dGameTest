namespace Farm {
void post(V p,float w,float h,float d,V color,bool solid=false){
    meshPush();meshTranslate(p.x,p.y,p.z);meshScale(w/2,h/2,d/2);
    meshTint=color;cube();meshPop();
    if(solid)house.push_back({p.x-w/2,p.y,p.z-d/2,w,h,d,color.x,color.y,color.z,true});
}
void strut(V a,V b,float radius,V color){
    V axis=unit(sub(b,a));
    V u=times(unit(cross(axis,std::abs(axis.y)>.9f?V{1,0,0}:V{0,1,0})),radius);
    V v=cross(axis,u),q[]={u,v,times(u,-1),times(v,-1),u};
    meshTint=color;
    for(int i=0;i<4;++i)quad(plus(a,q[i]),plus(a,q[i+1]),plus(b,q[i+1]),plus(b,q[i]));
}
void utilities(){
    V steel{.39f,.43f,.46f},white{.81f,.85f,.8f},red{.81f,.19f,.1f};
    unsigned seed=30701;
    auto random=[&](){return grassRandom(seed);};
    for(float z:{5.8f,rows[1]-slopeWidth,rows[6]+slopeWidth}){
        float prevX=0,prevTop=0;
        for(int i=0;i<7;++i){
            float x=22+i*11+4.8f*(random()-.5f);
            float y=terrainHeight(x,z),height=5.7f+1.9f*random(),top=y+height;
            float width=.195f+.085f*random();
            post({x,y-.32f,z},width,height+.62f,width,{.57f,.55f,.51f},true);
            post({x,y+.52f,z},width+.02f,.42f,width+.02f,{.88f,.62f,.12f});
            float span=x-prevX,sag=.006f*span*span;
            post({x,top-.13f,z},.15f,.13f,2.52f,steel);
            for(float s:{-1.f,1.f})strut({x,top-.85f,z},{x,top-.1f,z+s*.85f},.046f,steel);
            if(i%3==1)post({x,top-1.65f,z+.39f},.46f,.78f,.52f,steel);
            for(float s:{-1.1f,0.f,1.1f}){
                float lift=s==0?.30f:0.f;
                post({x,top+lift,z+s},.13f,.21f,.13f,white);
                if(!i)continue;
                auto point=[&](float t){
                    return V{prevX+span*t,prevTop+(top-prevTop)*t+.21f+lift-4*sag*t*(1-t),z+s};
                };
                for(int k=0;k<10;++k)strut(point(k*.1f),point((k+1)*.1f),.023f,{.08f,.08f,.09f});
            }
            prevX=x;prevTop=top;
        }
    }
    auto tower=[&](float x,float z,float h){
        float y=terrainHeight(x,z);
        for(float dx:{-1.62f,1.62f})for(float dz:{-1.62f,1.62f})
            y=std::max(y,terrainHeight(x+dx,z+dz));
        auto joint=[&](int c,int level){
            float t=level/7.f,r=1.62f-1.28f*t;
            return V{x+((c&1)?r:-r),y+h*t,z+((c&2)?r:-r)};
        };
        for(int c=0;c<4;++c){
            V foot=joint(c,0);
            float ground=terrainHeight(foot.x,foot.z);
            post({foot.x,ground-.45f,foot.z},.83f,y-ground+1.05f,.83f,steel,true);
            int next=c^((c==0||c==3)?1:2);
            for(int j=0;j<7;++j){
                V a=joint(c,j),b=joint(next,j),p=joint(c,j+1),q=joint(next,j+1);
                V paint=j%2?white:red;
                strut(a,p,.133f,paint);strut(a,b,.073f,paint);
                strut(a,q,.06f,paint);strut(b,p,.06f,paint);
            }
            post(plus(joint(c,7),{0,-1.65f,0}),.24f,2.55f,.24f,white);
        }
        post({x,y+h-2,z},2.2f,.19f,2.2f,steel);
        post({x,y+h,z},.15f,2.6f,.15f,white);
        post({x,y+h+2.6f,z},.32f,.36f,.32f,red);
    };
    tower(27,-44,19);tower(87,-44,25);tower(96,-8,21);tower(81,44,23);
}
}
