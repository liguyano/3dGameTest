#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_opengl.h>
#include <algorithm>
#include <cmath>

constexpr float pi=3.14159265359f;
struct V { float x,y,z; };
V sub(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
void tri(V a,V b,V c){
    V n=cross(sub(b,a),sub(c,a));
    float l=std::sqrt(n.x*n.x+n.y*n.y+n.z*n.z);
    if(l<1e-7f)return;
    glNormal3f(n.x/l,n.y/l,n.z/l);
    glVertex3f(a.x,a.y,a.z);glVertex3f(b.x,b.y,b.z);glVertex3f(c.x,c.y,c.z);
}
void quad(V a,V b,V c,V d){tri(a,b,c);tri(a,c,d);}
void cube(){
    V a{-1,0,-1},b{1,0,-1},c{1,0,1},d{-1,0,1};
    V e{-1,2,-1},f{1,2,-1},g{1,2,1},h{-1,2,1};
    glBegin(GL_TRIANGLES);
    quad(a,e,f,b);quad(b,f,g,c);quad(c,g,h,d);quad(d,h,e,a);
    quad(e,h,g,f);quad(a,b,c,d);glEnd();
}
void pyramid(){
    V a{-1,0,-1},b{1,0,-1},c{1,0,1},d{-1,0,1},t{0,2,0};
    glBegin(GL_TRIANGLES);tri(a,t,b);tri(b,t,c);tri(c,t,d);tri(d,t,a);quad(a,b,c,d);glEnd();
}
V ring(float a,float r,float y){return {r*std::cos(a),y,r*std::sin(a)};}
void cylinder(bool cone){
    glBegin(GL_TRIANGLES);
    for(int i=0;i<48;++i){
        float a=2*pi*i/48,b=2*pi*(i+1)/48;
        V p=ring(a,1,0),q=ring(b,1,0);
        if(cone)tri(p,{0,2,0},q);
        else {
            V s=ring(a,1,2),t=ring(b,1,2);
            quad(p,s,t,q);tri({0,2,0},t,s);
        }
        tri({0,0,0},p,q);
    }glEnd();
}
V spherePoint(float a,float b){return {std::cos(b)*std::cos(a),1+std::sin(b),std::cos(b)*std::sin(a)};}
void sphere(){
    glBegin(GL_TRIANGLES);
    for(int j=0;j<24;++j)for(int i=0;i<48;++i){
        float a=2*pi*i/48,b=2*pi*(i+1)/48;
        float c=-pi/2+pi*j/24,d=-pi/2+pi*(j+1)/24;
        quad(spherePoint(a,c),spherePoint(a,d),spherePoint(b,d),spherePoint(b,c));
    }glEnd();
}
void ground(){
    glBegin(GL_TRIANGLES);
    for(int x=-30;x<30;++x)for(int z=-30;z<30;++z){
        unsigned h=(unsigned)(x+30)*73856093u ^ (unsigned)(z+30)*19349663u;
        float k=float(h%100)/100;
        glColor3f(.20f+.07f*k,.43f+.12f*k,.14f+.04f*k);
        quad({float(x),0,float(z)},{float(x),0,float(z+1)},{float(x+1),0,float(z+1)},{float(x+1),0,float(z)});
    }glEnd();
}
#include "house.inc"

// Low-profile beveled flagstones, laid in staggered rows.
void flagstone(float x,float z,float w,float d,unsigned seed){
    float h=.035f+float(seed%19)*.001f, bevel=.045f;
    float shade=.43f+float(seed%29)*.005f;
    V a{x, .006f,z},b{x+w,.006f,z},c{x+w,.006f,z+d},e{x,.006f,z+d};
    V A{x+bevel,h,z+bevel},B{x+w-bevel,h,z+bevel};
    V C{x+w-bevel,h,z+d-bevel},D{x+bevel,h,z+d-bevel};
    glBegin(GL_TRIANGLES);
    glColor3f(shade*.77f,shade*.78f,shade*.76f);
    quad(a,A,B,b);quad(b,B,C,c);quad(c,C,D,e);quad(e,D,A,a);
    glColor3f(shade,shade*1.015f,shade*.98f);
    quad(A,D,C,B);
    glEnd();
}
void roadSection(float x,float z,float width,float length,bool alongZ){
    // Dark grout bed beneath all individual stones.
    glColor3f(.24f,.25f,.23f);
    glBegin(GL_TRIANGLES);
    quad({x,.004f,z},{x,.004f,z+length},{x+width,.004f,z+length},{x+width,.004f,z});
    glEnd();
    const float span=alongZ?width:length, run=alongZ?length:width;
    constexpr float gap=.035f;
    int row=0;
    for(float t=0;t<run-.01f;t+=.58f,++row){
        float depth=std::min(.58f,run-t);
        if(depth<.15f)break;
        int col=0;
        for(float s=(row%2?-.45f:0.f);s<span-.01f;s+=.9f,++col){
            float lo=std::max(0.f,s),hi=std::min(span,s+.9f);
            if(hi-lo<.15f)continue;
            unsigned seed=unsigned(row+1)*73856093u ^ unsigned(col+1)*19349663u;
            if(alongZ)flagstone(x+lo+gap/2,z+t+gap/2,hi-lo-gap,depth-gap,seed);
            else flagstone(x+t+gap/2,z+lo+gap/2,depth-gap,hi-lo-gap,seed);
        }
    }
}
void drawStoneRoad(){
    // L-shaped route: initial spawn area to the house's front entrance.
    roadSection(-1.35f,7.0f,12.7f,2.7f,false);
    roadSection(HX-1.35f,HZ+5.0f,2.7f,7.0f-(HZ+5.0f),true);
}

int main(int,char**){
    buildHouse();
    if(!SDL_Init(SDL_INIT_VIDEO)){SDL_Log("%s",SDL_GetError());return 1;}
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
    auto* w=SDL_CreateWindow("3dGameTest | WASD / Mouse / Space / E door / H house / F2 fly",1280,720,SDL_WINDOW_OPENGL|SDL_WINDOW_RESIZABLE|SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if(!w){SDL_Log("%s",SDL_GetError());SDL_Quit();return 1;}
    auto ctx=SDL_GL_CreateContext(w);
    if(!ctx){SDL_Log("%s",SDL_GetError());SDL_DestroyWindow(w);SDL_Quit();return 1;}
    SDL_GL_SetSwapInterval(1);
    SDL_SetWindowRelativeMouseMode(w,true);
    glEnable(GL_DEPTH_TEST);glEnable(GL_NORMALIZE);
    glEnable(GL_LIGHTING);glEnable(GL_LIGHT0);glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE);
    GLfloat ambient[]={.35f,.35f,.35f,1},diffuse[]={.8f,.8f,.8f,1};
    glLightfv(GL_LIGHT0,GL_AMBIENT,ambient);glLightfv(GL_LIGHT0,GL_DIFFUSE,diffuse);
    glClearColor(.53f,.78f,.95f,1);
    V pos{0,eye,10};float yaw=0,pitch=0,vy=0; bool fly=false, grounded=true;
    bool running=true,locked=true,wire=false;
    Uint64 last=SDL_GetTicksNS();
    while(running){
        Uint64 now=SDL_GetTicksNS();float dt=std::min(.05f,float(now-last)*1e-9f);last=now;
        SDL_Event e;
        while(SDL_PollEvent(&e)){
            if(e.type==SDL_EVENT_QUIT)running=false;
            if(e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat){
                if(e.key.scancode==SDL_SCANCODE_ESCAPE){locked=!locked;SDL_SetWindowRelativeMouseMode(w,locked);}
                if(e.key.scancode==SDL_SCANCODE_F1)wire=!wire;
                if(e.key.scancode==SDL_SCANCODE_R){pos={0,eye,10};yaw=0;pitch=0;vy=0;}
                if(e.key.scancode==SDL_SCANCODE_H){pos={HX,eye,HZ+8};yaw=0;pitch=0;vy=0;}
                if(e.key.scancode==SDL_SCANCODE_F2){fly=!fly;vy=0; if(!fly){pos={HX,eye,HZ+8};yaw=0;pitch=0;}}
                if(e.key.scancode==SDL_SCANCODE_E && std::hypot(pos.x-HX,pos.z-(HZ+4.8f))<3 && pos.y<3){doorOpen=!doorOpen;if(blocked(pos.x,pos.y-eye,pos.z))doorOpen=!doorOpen;}
                if(e.key.scancode==SDL_SCANCODE_SPACE && grounded && !fly){vy=5.0f;grounded=false;}
            }
            if(e.type==SDL_EVENT_MOUSE_MOTION&&locked){
                yaw+=e.motion.xrel*.12f;pitch=std::clamp(pitch-e.motion.yrel*.12f,-89.f,89.f);
            }
        }
        const bool* k=SDL_GetKeyboardState(nullptr);
        float a=yaw*pi/180, f=float(k[SDL_SCANCODE_W])-float(k[SDL_SCANCODE_S]),s=float(k[SDL_SCANCODE_D])-float(k[SDL_SCANCODE_A]);
        float len=std::max(1.f,std::sqrt(f*f+s*s)),speed=(k[SDL_SCANCODE_LSHIFT]?10.f:5.f)*dt/len;
        float dx=(std::sin(a)*f+std::cos(a)*s)*speed,dz=(-std::cos(a)*f+std::sin(a)*s)*speed;
        if(fly){
            pos.x+=dx;pos.z+=dz;
            pos.y=std::max(.2f,pos.y+5*dt*(float(k[SDL_SCANCODE_SPACE])-float(k[SDL_SCANCODE_LCTRL])));
        }else{
            movePlayer(pos,dx,dz,grounded);
            float feet=pos.y-eye;
            vy-=12*dt;
            float next=feet+vy*dt;
            float floorY=support(pos.x,pos.z,feet+.001f);
            if(vy<=0 && next<=floorY){pos.y=floorY+eye;vy=0;grounded=true;}
            else if(vy>0 && blocked(pos.x,next,pos.z)){vy=0;grounded=false;}
            else {pos.y=next+eye;grounded=false;}
        }
        int width=0,height=0;SDL_GetWindowSizeInPixels(w,&width,&height);
        if(width<=0||height<=0){SDL_Delay(10);continue;}
        glViewport(0,0,width,height);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glMatrixMode(GL_PROJECTION);glLoadIdentity();
        double nearPlane = 0.1;
        double top = nearPlane * std::tan(60.0 * pi / 360.0);
        double right = top * width / height;
        glFrustum(-right, right, -top, top, nearPlane, 150.0);
        glMatrixMode(GL_MODELVIEW);glLoadIdentity();
        glRotatef(-pitch,1,0,0);glRotatef(yaw,0,1,0);glTranslatef(-pos.x,-pos.y,-pos.z);
        GLfloat light[]={-3,8,5,0};glLightfv(GL_LIGHT0,GL_POSITION,light);
        glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);ground();
        drawStoneRoad();
        glPolygonMode(GL_FRONT_AND_BACK,wire?GL_LINE:GL_FILL);
        void (*shapes[])()={cube,pyramid,sphere};
        float colors[][3]={{.9f,.32f,.2f},{.95f,.75f,.2f},{.25f,.65f,.95f},{.65f,.35f,.85f},{.95f,.55f,.2f}};
        for(int i=0;i<5;++i){
            glPushMatrix();glTranslatef((i-2)*2.8f,0,0);
            glColor3fv(colors[i]);
            if(i<3)shapes[i]();else cylinder(i==4);
            glPopMatrix();
        }
        drawHouse();
        SDL_GL_SwapWindow(w);
    }
    SDL_GL_DestroyContext(ctx);SDL_DestroyWindow(w);SDL_Quit();return 0;
}
