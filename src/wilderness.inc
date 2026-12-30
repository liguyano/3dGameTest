namespace Wild {
// A low-poly crown, also used for faceted boulders and wildflowers.
void crown(V p,float radius,float height,V color,unsigned& rng){
    V tip{p.x,p.y+height,p.z},bottom{p.x,p.y-height*.25f,p.z};
    V first{p.x+radius,p.y,p.z},a=first;
    for(int k=1;k<=7;++k){
        float angle=2*pi*k/7,r=radius*(.86f+.25f*grassRandom(rng));
        V b=k==7?first:V{p.x+r*std::cos(angle),p.y,p.z+r*std::sin(angle)};
        meshTint=times(color,.86f+.2f*grassRandom(rng));
        tri(a,tip,b);meshTint=times(color,.68f);tri(a,b,bottom);
        a=b;
    }
}
void generate(int tx,int tz,std::vector<Rivers::Rock>& rocks){
    int left=tx*size,top=tz*size;
    if(left>=-groundHalfExtent&&left+size<=groundEast&&top>=-groundHalfExtent&&top+size<=groundHalfExtent)return;
    Parcel plot(tx,tz);
    unsigned rng=plot.key;
    auto rand01=[&](){return grassRandom(rng);};
    float heights[size+3][size+3];
    for(int i=0;i<size+3;++i)for(int j=0;j<size+3;++j)
        heights[i][j]=terrainProfile(left+i-1,top+j-1);
    auto& soil=Farm::plots[(plot.key>>16)%6];
    // A continuous lane runs from the original farm out through the valley.
    for(int i=1;i<=size;++i){
        float x=left+i-1,lanes[]={trail(x),trail(x+1)};
        for(int j=1;j<=size;++j){
            float z=top+j-1;
            if(outside(x+.5f,z+.5f)<=0)continue;
            float h=heights[i][j],e=plot.edge(x+.5f,z+.5f);
            float distance=std::abs(z+.5f-(lanes[0]+lanes[1])*.5f);
            bool path=x>=groundEast&&distance<2.6f;
            auto stream=Rivers::sample(Rivers::basin(x+.5f),int(z));
            float bank=.5f*(stream.edge(x+.5f)+Rivers::sample(Rivers::basin(x+.5f),int(z)+1).edge(x+.5f));
            bool shore=bank<1.45f;
            bool reserved=Rail::clearance(x+.5f,z+.5f)<.9f||TownRoute::clearance(x+.5f,z+.5f)<.9f;
            bool field=!reserved&&plot.cultivated&&e<-1&&bank>5&&std::abs(h-plot.base)<.23f;
            float part=.125f;
            float slope=std::abs(h-heights[i+1][j])+std::abs(h-heights[i][j+1]);
            if(field)part=.1875f;
            if(path&&bank>3.2f)part=.21f;
            auto vertex=[&](int a,int b){
                V normal=unit({heights[a-1][b]-heights[a+1][b],2,heights[a][b-1]-heights[a][b+1]});
                float px=left+a-1,pz=top+b-1;
                V tint=field ? soil.soil : meadowTint(px,pz,heights[a][b],normal);
                if(bank<5){
                    auto crossSection=Rivers::sample(Rivers::basin(px),int(pz));
                    float edge=crossSection.edge(px);
                    float trailWeight=path?smooth((1.6f-std::abs(pz-lanes[a-i]))/.65f):0;
                    float sand=smooth((heights[a][b]-crossSection.level+.48f)/.8f);
                    V gravel=plus(times({.26f,.295f,.24f},1-sand),times({.54f,.46f,.335f},sand));
                    float meadow=smooth((edge-.25f+noise(px,pz,3,37)*.8f)/2.05f);
                    float shoreMix=(1-meadow)*smooth(outside(px,pz)/6.f);
                    tint=plus(times(gravel,shoreMix),times(tint,1-shoreMix));
                    float wheel=trailWeight*smooth((edge+.2f)/3);
                    tint=plus(times(tint,1-wheel),times({.61f,.535f,.415f},wheel));
                }
                if(part==.21f)tint.z=top+b-1-lanes[a-i];
                sceneVertices.push_back({{float(left+a-1),heights[a][b],float(top+b-1)},normal,tint,part});
            };
            vertex(i,j);vertex(i,j+1);vertex(i+1,j+1);
            vertex(i,j);vertex(i+1,j+1);vertex(i+1,j);
            if(path||reserved)continue;
            if(shore){
                float px=x+.5f,pz=z+.5f,y=terrainHeight(px,pz);
                float depth=stream.level-y;
                if(depth<.17f&&depth>-.4f&&rand01()<.33f)
                    Farm::plant(px,pz,.48f+.47f*rand01(),.031f,7,{.19f,.27f,.075f},{.65f,.76f,.24f},rng);
                else if(depth>-.16f&&rand01()<.14f){
                    float r=.11f+.35f*rand01();
                    if(depth<r*.85f&&depth>-.06f)rocks.push_back({px,pz,r});
                    crown({px,y,pz},r,r*.85f,{.39f,.405f,.365f},rng);
                }
                continue;
            }
            if(field){
                if(soil.growth>0){
                    for(float u:{.25f,.75f})for(float v:{.21f,.71f}){
                        if(rand01()<.07f)continue;
                        float vigor=soil.growth*(.85f+.32f*rand01());
                        Farm::plant(x+u,z+v,.12f+.4f*vigor,.053f,3,{.2f,.29f,.055f},
                            vigor>.83f?V{.96f,.78f,.25f}:V{.49f,.75f,.16f},rng);
                    }
                }
                continue;
            }
            // Separate seed keeps tree, rock and flower positions stable.
            if(slope<.95f && outside(x,z)<21){
                unsigned tuft=hash(int(x),int(z),683);
                float px=x+.1f+.8f*grassRandom(tuft),pz=z+.1f+.8f*grassRandom(tuft);
                if(grassRandom(tuft)<.47f*(1-wildWeight(px,pz))){
                    float height=.18f+.21f*grassRandom(tuft);
                    Farm::plant(px,pz,height,.036f,5,{.105f,.265f,.055f},{.31f,.59f,.13f},tuft);
                }
            }
            if(rand01()<.19f&&slope<.95f){
                float px=x+.5f,pz=z+.5f;
                Farm::plant(px,pz,.14f+.21f*rand01(),.031f,4,{.17f,.28f,.09f},{.57f,.7f,.22f},rng);
                if(rand01()<.09f){
                    V flower=rand01()<.6f?V{1,.83f,.19f}:V{.99f,.89f,.85f};
                    crown({px,terrainHeight(px,pz)+.19f,pz},.09f,.06f,flower,rng);
                }
            }
        }
    }
    // Jittered strata keep trunks apart even on adjoining tiles.
    float forest=noise(left+16,top+16,48,137);
    for(int i=0;i<6;++i)for(int j=0;j<6;++j){
        float x=left+(i+.23f+.54f*rand01())*size/6,z=top+(j+.23f+.54f*rand01())*size/6;
        if(Rail::clearance(x,z)<2.4f||TownRoute::clearance(x,z)<2.5f||outside(x,z)<2||Rivers::sample(Rivers::basin(x),int(z)).edge(x)<1.8f||(plot.cultivated&&plot.edge(x,z)<1.6f)||
           (x>=groundEast-2&&std::abs(z-trail(x))<3.6f))continue;
        float y=terrainHeight(x,z),roll=rand01();
        if(roll<.065f){
            float r=.37f+.76f*rand01();
            crown({x,y,z},r,r*.88f,{.52f,.50f,.44f},rng);
            house.push_back({x-r*.52f,y-r*.3f,z-r*.52f,r*1.04f,r,r*1.04f,0,0,0,true});
        }else if(roll<.12f+.55f*forest*forest){
            float scale=.65f+rand01()*.64f;
            Farm::post({x,y-.45f,z},.36f*scale,3.9f*scale,.36f*scale,{.34f,.21f,.13f},true);
            if(y>14||forest>.58f){
                for(int k=0;k<3;++k)
                    crown({x,y+(1.7f+1.33f*k)*scale,z},(1.64f-.32f*k)*scale,2.52f*scale,
                          {.095f+.034f*k,.31f+.047f*k,.18f},rng);
            }else{
                V leaf=rand01()<.18f?V{.79f,.42f,.105f}:V{.32f,.53f,.135f};
                for(int k=-1;k<=1;++k)crown({x+k*.9f*scale,y+(k?2.65f:3.46f)*scale,z+k*.37f},
                                             1.57f*scale,1.82f*scale,leaf,rng);
            }
        }else if(roll>.9f)crown({x,y,z},.87f,.74f,{.37f,.52f,.14f},rng);
    }
    TownRoute::stream(tx,tz);
    Rail::stream(tx,tz);
}
}

namespace Rivers {
// Append water after the opaque geometry, matching the terrain triangulation.
// Negative depth at dry corners lets depth testing cut out the true shoreline.
void append(int tx,int tz){
    int left=tx*Wild::size,top=tz*Wild::size;
    for(int i=left;i<left+Wild::size;++i){
        int id=basin(i+.5f);
        for(int j=top;j<top+Wild::size;++j){
            if(Wild::outside(i+.5f,j+.5f)<=0)continue;
            if(sample(id,j).edge(i+.5f)>2&&sample(id,j+1).edge(i+.5f)>2)continue;
            auto corner=[](int x,int z){
                V f=flow(float(x),z);
                return Vertex{{float(x),f.x,float(z)},{0,1,0},
                              {f.x-terrainProfile(x,z),f.y,f.z},7};
            };
            Vertex a=corner(i,j),b=corner(i,j+1),c=corner(i+1,j+1),d=corner(i+1,j);
            if(std::max({a.color.x,b.color.x,c.color.x,d.color.x})<=0)continue;
            sceneVertices.insert(sceneVertices.end(),{a,b,c,a,c,d});
        }
    }
}
}
