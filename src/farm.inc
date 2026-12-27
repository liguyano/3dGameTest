namespace Farm {
void plant(float x,float z,float height,float width,int blades,V root,V tip,unsigned& seed){
    float y=terrainHeight(x,z)-.009f;
    float phase=grassRandom(seed)*2*pi;
    for(int i=0;i<blades;++i){
        float angle=phase+i*2.4f;
        float dx=std::cos(angle),dz=std::sin(angle);
        float h=height*(.62f+.57f*grassRandom(seed));
        float reach=h*(.28f+.54f*grassRandom(seed));
        V n{-.38f*dx,.85f,-.38f*dz};
        auto leaf=[&](float side,float up,float out,V color,float bend){
            V p{x+side*dz+out*dx,y+up,z-side*dx+out*dz};
            sceneVertices.push_back({p,n,color,8+bend});
        };
        leaf(-width,0,0,root,0);leaf(width,0,0,root,0);
        leaf(0,h,reach,tip,1);
    }
}
void grow(){
    unsigned seed=37901;
    auto random=[&](){return grassRandom(seed);};
    for(int row=0;row<6;++row)for(int col=0;col<columns;++col){
        int r=row+(row>=3);
        const auto& edges=layout.edges[row];
        float z0=rows[r]+(row>=3?slopeWidth:0),z1=rows[r+1]-(row<3?slopeWidth:0);
        float growth=plot(col,row).growth;
        if(growth==0)continue;
        for(float x=edges[col]+1.25f;x<edges[col+1]-1;x+=.5f){
            for(float z=z0+1.08f;z<z1-1;z+=.32f){
                if(random()<.055f)continue;
                float patch=grassDensityNoise(x*.44f,z*.36f);
                float vigor=(.8f+.36f*random()+patch*.42f)*growth;
                float px=x+.049f*std::sin(z*1.7f+x)+.04f*(random()-.5f);
                float pz=z+.08f*(random()-.5f);
                plant(px,pz,.085f+.35f*vigor,.019f+.032f*vigor,4,
                      {.14f,.24f,.045f},{.60f-.29f*vigor,.69f+.08f*patch,.15f},seed);
            }
        }
    }
    // Loose straw and weeds along the banks, including the ditch shoulders.
    for(int i=0;i<26000;++i){
        float x=west+(east-west)*random(),z=north+(south-north)*random();
        if(z>1.4f&&z<5.55f)continue;
        float edge=bankDistance(x,z);
        if(edge>.73f||random()<.16f)continue;
        bool dry=grassDensityNoise(x*.57f,z*.64f)+random()*.43f>.38f;
        plant(x,z,.09f+.18f*random(),.018f,6,{.20f,.255f,.08f},
              dry?V{.88f,.73f,.39f}:V{.46f,.61f,.13f},seed);
    }
}
void water(){
    for(int x=west;x<east;++x){
        if(crossing(x+.5f))continue;
        Uint32 first=Uint32(sceneVertices.size());
        meshColor(.12f,.36f,.38f);
        float a=float(x),b=a+1;
        quad({a,-.064f,1.25f},{a,-.064f,2.8f},{b,-.064f,2.8f},{b,-.064f,1.25f});
        for(size_t i=first;i<sceneVertices.size();++i)sceneVertices[i].part=7;
        glassRanges.push_back({first,6,{a+.5f,-.064f,2}});
    }
}
}
