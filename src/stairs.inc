// The flight climbs toward -Z. Keep the walking surface on the original
// 20 cm rise and 40 cm run, independent of the decorative nosing.
namespace Stairs {
constexpr int steps=15;
constexpr float run=.40f,rise=.20f,front=3.50f;
constexpr float left=2.90f,right=4.60f;
constexpr V walnut{.32f,.155f,.075f},oak{.70f,.412f,.208f},brass{.81f,.52f,.20f};
float railY(float z){return 1.16f+(front-run*.5f-z)*rise/run;}

void build(){
    for(int i=0;i<steps;++i){
        float z=front-i*run,top=.12f+(i+1)*rise;
        add(left,.12f,z-run,right-left,top-.12f,run,.39f,.205f,.112f);
        // Carved newels and slender balusters on the open side.
        for(int j=0;j<2;++j){
            float center=z-.10f-.20f*j;
            bool post=(i%5==0 && !j)||(i==steps-1 && j);
            float w=post?.112f:.039f;
            float h=railY(center)-top;
            add(left+.066f-w/2,top,center-w/2,w,h,w,.37f,.188f,.09f,true);
            if(post){
                wood(left-.008f,top,center-.074f,.148f,.14f,.148f,false);
                add(left-.001f,top+.14f,center-.067f,.134f,.019f,.134f,.81f,.52f,.20f,false);
                wood(left-.002f,top+h-.14f,center-.068f,.136f,.081f,.136f,false);
                add(left,top+h-.061f,center-.066f,.132f,.018f,.132f,.81f,.52f,.20f,false);
            }
        }
    }
    // Open rail around the landing in place of the solid parapet.
    for(int j=0;j<=6;++j){
        float z=-2.45f+j*.175f;
        float w=j%6==0?.105f:.042f;
        wood(2.71f-w/2,3.12f,z-w/2,w,.92f,w);
    }
    wood(2.662f,3.18f,-2.5f,.096f,.075f,1.15f,false);
}

// A chamfered rectangular section swept between two points in the YZ plane.
// This keeps continuous highlights along the sloping handrails and stringers.
void rail(float x,float z0,float z1,float y0,float y1,float width,float height,V tint){
    V a{x,y0,z0},b{x,y1,z1};
    V along=unit(sub(b,a)),up=cross({1,0,0},along);
    float w=width*.5f,h=height*.5f,r=std::min(w,h)*.5f;
    float profile[][2]={{-w+r,-h},{w-r,-h},{w,-h+r},{w,h-r},
                        {w-r,h},{-w+r,h},{-w,h-r},{-w,-h+r}};
    auto point=[&](V center,int i){
        center.x+=profile[i][0];
        return plus(center,times(up,profile[i][1]));
    };
    for(int i=0;i<8;++i){
        int j=(i+1)%8;
        meshTint=times(tint,i==4?1.14f:(i%2?1.06f:.9f));
        quad(point(a,i),point(b,i),point(b,j),point(a,j));
        tri(a,point(a,i),point(a,j));
        tri(b,point(b,j),point(b,i));
    }
}

void glow(float x,float y,float z,float w,float h){
    size_t first=sceneVertices.size();
    meshTint={1,.87f,.54f};
    quad({x,y,z},{x+w,y,z},{x+w,y+h,z},{x,y+h,z});
    for(size_t k=first;k<sceneVertices.size();++k)sceneVertices[k].part=.25f;
}

void draw(){
    auto trim=[](float x,float y,float z,float w,float h,float d,V color){
        meshPush();meshTranslate(x+w/2,y,z+d/2);meshScale(w/2,h/2,d/2);
        meshTint=color;cube();meshPop();
    };
    for(int i=0;i<steps;++i){
        float z=front-i*run,y=.12f+(i+1)*rise+.004f;
        float tone=.96f+.025f*((i*7)%5);
        // Two fitted boards, with a rounded overhang and a shadow line below.
        for(int j=0;j<2;++j){
            meshTint=times(oak,tone-.065f*j);
            float back=z-run+.003f+j*run*.5f;
            quad({left,y,back},{left,y,back+.196f},{right,y,back+.196f},{right,y,back});
        }
        // Narrow inlaid strips mark the edge when looking down the flight.
        auto strip=[&](float x0,float x1,float back,float depth,V color){
            meshTint=color;
            quad({x0,y+.001f,back},{x0,y+.001f,back+depth},
                 {x1,y+.001f,back+depth},{x1,y+.001f,back});
        };
        if(i%3==0){
            strip(left+.24f,right-.24f,z-.064f,.016f,walnut);
        }else strip(left+.114f,right-.065f,z-.064f,.016f,walnut);
        strip(left+.114f,right-.065f,z-.039f,.007f,brass);
        strip(left+.114f,right-.065f,z-.204f,.009f,times(walnut,1.24f));
        for(int j=0;j<9;++j){
            float x=left+.15f+.057f*((i*3+j*7)%12);
            float v=z-.38f+.034f*j+.0015f*((j*5+i)%7);
            float length=.32f+.055f*((j+3*i)%10);
            meshTint=times(oak,tone*(j%2?.78f:1.07f));
            quad({x,y+.001f,v},{x+.19f,y+.001f,v+.006f},
                 {x+length,y+.001f,v+.002f},{x+.18f,y+.001f,v-.001f});
        }
        if(i%3==0){
            for(float x:{left+.16f,right-.24f}){
                size_t first=sceneVertices.size();
                strip(x,x+.08f,z-.063f,.014f,brass);
                for(size_t k=first;k<sceneVertices.size();++k)sceneVertices[k].part=.25f;
            }
        }
        float edge[][2]={{-.002f,0},{.019f,0},{.031f,-.007f},{.035f,-.021f},
                         {.031f,-.037f},{.019f,-.043f},{0,-.043f}};
        auto p=[&](float x,int k){return V{x,y+edge[k][1],z+edge[k][0]};};
        for(int k=0;k<6;++k){
            meshTint=times(oak,tone*(1.f-.08f*k));
            quad(p(left,k),p(left,k+1),p(right,k+1),p(right,k));
        }
        trim(left,y-.065f,z,right-left,.022f,.012f,walnut);
        for(float x:{left+.17f,right-.21f}){
            trim(x,y-.143f,z,.04f,.04f,.005f,walnut);
            trim(x+.009f,y-.134f,z+.005f,.022f,.022f,.004f,brass);
        }
        if(i%3==0){
            trim(3.605f,y-.155f,z,.29f,.07f,.009f,{.15f,.09f,.052f});
            glow(3.64f,y-.132f,z+.010f,.22f,.021f);
        }
    }
    for(float x:{left+.066f,4.60f}){
        auto slope=[&](float offset,float width,float height,V color){
            rail(x,3.47f,-2.49f,railY(3.47f)+offset,railY(-2.49f)+offset,width,height,color);
        };
        slope(0,.124f,.088f,oak);
        slope(-.06f,.077f,.045f,walnut);
        slope(-.84f,.109f,.148f,walnut);
    }
    for(int i=0;i<steps;i+=2){
        float z=3.32f-run*i,y=railY(z);
        trim(4.575f,y-.195f,z-.022f,.20f,.038f,.044f,brass);
        trim(4.58f,y-.16f,z-.02f,.04f,.10f,.04f,walnut);
    }
    rail(2.71f,-1.34f,-2.51f,4.045f,4.045f,.15f,.085f,oak);
    trim(2.66f,4.0f,-2.50f,.36f,.083f,.113f,oak);
    // Matching brass ferrules and caps at the landing.
    for(float x:{left+.066f,4.60f}){
        float y=railY(-2.49f);
        trim(x-.067f,y-.063f,-2.51f,.134f,.11f,.042f,brass);
        trim(x-.069f,y-.065f,-2.535f,.138f,.114f,.03f,walnut);
    }
    // Landing boards continue the rhythm of the treads.
    for(int i=0;i<8;++i)
        trim(2.8f,3.121f,-4.74f+.28f*i,1.90f,.005f,.275f,times(oak,.74f+.024f*(i%4)));
}
}
