// Procedural two-storey timber house and simple player collision.
#include <vector>
struct Block {float x,y,z,w,h,d,r,g,b; bool solid;};
std::vector<Block> house;
constexpr float HX=10, HZ=-7;
bool doorOpen=false;
void add(float x,float y,float z,float w,float h,float d,float r,float g,float b,bool solid=true){
    house.push_back({HX+x,y,HZ+z,w,h,d,r,g,b,solid});
}
void wood(float x,float y,float z,float w,float h,float d,bool solid=true){add(x,y,z,w,h,d,.43f,.25f,.12f,solid);}
void plaster(float x,float y,float z,float w,float h,float d){add(x,y,z,w,h,d,.86f,.75f,.55f);}
void stone(float x,float y,float z,float w,float h,float d,bool solid=true){add(x,y,z,w,h,d,.48f,.49f,.46f,solid);}
void boxDraw(const Block& b){
    glColor3f(b.r,b.g,b.b);glPushMatrix();
    glTranslatef(b.x+b.w/2,b.y,b.z+b.d/2);
    glScalef(b.w/2,b.h/2,b.d/2);cube();glPopMatrix();
}
Block doorBlock(){return {HX+(doorOpen?-.95f:-.95f),.12f,HZ+(doorOpen?2.15f:4.72f),doorOpen?.12f:1.9f,2.35f,doorOpen?2.57f:.16f,.46f,.24f,.10f,true};}
void buildHouse(){
    // Local bounds x=-5..5, z=-5..5. Entrance faces +z.
    wood(-5,0,-5,10,.12f,10);
    // Full side and back walls, with framed decorative windows.
    for(float x:{-5.f,4.78f}){
        plaster(x,.12f,-5,.22f,6,10);
        for(int z=-5;z<=4;z+=3)wood(x-.04f,.12f,float(z),.3f,6,.18f,false);
    }
    plaster(-4.78f,.12f,-5,9.56f,6,.22f);
    // Actual open doorway and front window apertures.
    for(float x:{-5.f,1.f}){
        plaster(x,.12f,4.78f,4,1,.22f);
        plaster(x,2.35f,4.78f,4,.77f,.22f);
        plaster(x,1.12f,4.78f,1,1.23f,.22f);
        plaster(x+3,1.12f,4.78f,1,1.23f,.22f);
        add(x+1,1.12f,4.88f,2,1.23f,.045f,.28f,.55f,.69f);
        wood(x+1.95f,1.12f,4.83f,.1f,1.23f,.16f,false);
        wood(x+1,1.69f,4.83f,2,.1f,.16f,false);
    }
    plaster(-1,2.47f,4.78f,2,.65f,.22f);
    plaster(-5,3.12f,4.78f,10,3,.22f);
    for(float x:{-4.8f,-1.08f,.92f,4.6f})wood(x,.12f,4.67f,.22f,6,.38f,false);
    for(float y:{.12f,3.02f,5.92f}){
        wood(-5,y,4.68f,10,.2f,.36f,false);
        wood(-5,y,-5.05f,10,.2f,.36f,false);
        wood(-5.05f,y,-5,.36f,.2f,10,false);
        wood(4.69f,y,-5,.36f,.2f,10,false);
    }
    for(int i=0;i<10;++i){
        if(i<4||i>5)stone(-5+i,.12f,4.99f,.96f,.48f,.13f,false);
    }
    // Upper floor with a stairwell along the right wall.
    wood(-4.78f,2.92f,-4.78f,7.58f,.20f,9.56f);
    wood(2.8f,2.92f,-4.78f,1.98f,.20f,2.28f);
    wood(2.8f,2.92f,3.5f,1.98f,.20f,1.28f);
    for(int i=0;i<15;++i)wood(2.9f,.12f,3.5f-(i+1)*.4f,1.7f,(i+1)*.2f,.4f);
    // Upper landing and guard rail.
    wood(2.65f,3.12f,-2.5f,.12f,.85f,5.5f);
    // Dining table and chairs.
    wood(-3.7f,.12f,-1.3f,1.7f,.75f,1.25f);
    wood(-4.1f,.12f,-1.05f,.35f,.48f,.55f);
    wood(-1.65f,.12f,-1.05f,.35f,.48f,.55f);
    // Fireplace and chimney, decorative fire.
    stone(-1.3f,.12f,-4.75f,2.6f,.45f,.9f);
    stone(-1.3f,.57f,-4.75f,.4f,1.6f,.9f);
    stone(.9f,.57f,-4.75f,.4f,1.6f,.9f);
    stone(-1.3f,2.17f,-4.75f,2.6f,.35f,.9f);
    add(-.7f,.57f,-4.6f,1.4f,.5f,.45f,1,.37f,.06f,false);
    stone(-.65f,6.12f,-4.4f,1.3f,2.8f,1.1f,false);
    // Upstairs bed and chest.
    wood(-4.2f,3.12f,-3.8f,1.8f,.3f,2.6f);
    add(-4.1f,3.42f,-3.7f,1.6f,.23f,2.4f,.65f,.14f,.12f);
    add(-4.05f,3.65f,-3.65f,1.5f,.17f,.6f,.94f,.9f,.78f);
    wood(-1.5f,3.12f,-4.4f,1.5f,.65f,.8f);
    // Roof panels as sloped geometry, plus gables in drawHouse.
}
void drawHouse(){
    for(const auto& b:house)boxDraw(b);
    boxDraw(doorBlock());
    glPushMatrix();glTranslatef(HX,0,HZ);
    glColor3f(.31f,.12f,.08f);
    glBegin(GL_TRIANGLES);
    quad({-5.4f,6.12f,-5.4f},{-5.4f,6.12f,5.4f},{0,8.7f,5.4f},{0,8.7f,-5.4f});
    quad({0,8.7f,-5.4f},{0,8.7f,5.4f},{5.4f,6.12f,5.4f},{5.4f,6.12f,-5.4f});
    glColor3f(.68f,.47f,.28f);
    tri({-5,6.12f,5},{5,6.12f,5},{0,8.7f,5});
    tri({5,6.12f,-5},{-5,6.12f,-5},{0,8.7f,-5});
    glEnd();glPopMatrix();
}
constexpr float radius=.26f, eye=1.65f, body=1.75f;
bool overlap(const Block& b,float x,float z){
    return x+radius>b.x && x-radius<b.x+b.w && z+radius>b.z && z-radius<b.z+b.d;
}
bool blocked(float x,float feet,float z){
    auto hit=[&](const Block& b){return b.solid&&overlap(b,x,z)&&feet+body>b.y+.001f&&feet<b.y+b.h-.001f;};
    for(const auto& b:house)if(hit(b))return true;
    return hit(doorBlock());
}
float support(float x,float z,float limit){
    float y=0;
    for(const auto& b:house)if(b.solid&&overlap(b,x,z)&&b.y+b.h<=limit+.001f)y=std::max(y,b.y+b.h);
    return y;
}
void movePlayer(V& p,float dx,float dz,bool grounded){
    float feet=p.y-eye;
    auto move=[&](float x,float z){
        if(!blocked(x,feet,z)){p.x=x;p.z=z;return;}
        if(grounded){
            float step=support(x,z,feet+.23f);
            if(step>feet&&!blocked(x,step,z)){feet=step;p.y=feet+eye;p.x=x;p.z=z;}
        }
    };
    // Small substeps prevent tunneling through thin walls.
    int n=std::max(1,int(std::ceil(std::max(std::abs(dx),std::abs(dz))/.08f)));
    for(int i=0;i<n;++i){move(p.x+dx/n,p.z);move(p.x,p.z+dz/n);}
}
