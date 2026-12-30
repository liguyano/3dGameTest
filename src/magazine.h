#pragma once
// Camera-space pose for the held prop, world-space poses for discarded props.
struct PropPose {
    V x{1,0,0},y{0,1,0},z{0,0,1},origin{};
    V rotate(V v)const{return plus(plus(times(x,v.x),times(y,v.y)),times(z,v.z));}
    V point(V p)const{return plus(origin,rotate(p));}
    void roll(float a){
        float c=std::cos(a),s=std::sin(a);
        V old=x;x=plus(times(old,c),times(y,s));y=sub(times(y,c),times(old,s));
    }
    void pack(float* dst)const{
        for(V v:{x,y,z,origin}){*dst++=v.x;*dst++=v.y;*dst++=v.z;*dst++=0;}
    }
};
struct MagazineEffects {
    static constexpr float duration=1.2f,release=.24f;
    Uint32 start=0,count=0;
    struct Drop {PropPose pose;V velocity;float age=0;bool resting=false;};
    std::vector<Drop> drops;
    static float ease(float a,float b,float t){
        float u=std::clamp((t-a)/(b-a),0.f,1.f);return u*u*(3-2*u);
    }
    static PropPose gun(float t,float kick){
        float lift=ease(0,.22f,t)*(1-ease(.76f,1,t));
        float a=.73f*lift,b=-.09f*kick-.23f*lift;
        float s=std::sin(a),c=std::cos(a),h=std::sin(b),k=std::cos(b);
        PropPose pose{{c,0,-s},{s*h,k,c*h},{s*k,-h,c*k},
                      {.29f-.10f*lift,-.24f+.15f*lift,.90f-.08f*kick-.09f*lift}};
        pose.roll(-.53f*lift);
        return pose;
    }
    static PropPose held(float t,float kick){
        PropPose p=gun(t,kick);
        float slide=t<=release?.045f*ease(.16f,release,t):.85f*(1-ease(.35f,.76f,t));
        p.origin=p.point({-.22f*slide,-.13f-slide,.01f});
        return p;
    }
    void eject(V eyePos,float yaw,float pitch){
        float a=yaw*pi/180,b=pitch*pi/180;
        float s=std::sin(a),c=std::cos(a),h=std::sin(b),k=std::cos(b);
        PropPose cam{{c,0,s},{-s*h,k,c*h},{s*k,h,-c*k},eyePos};
        PropPose m=held(release,0);
        PropPose world{cam.rotate(m.x),cam.rotate(m.y),cam.rotate(m.z),cam.point(m.origin)};
        V delta=sub(world.origin,eyePos),hit,n;
        float distance=std::sqrt(delta.x*delta.x+delta.y*delta.y+delta.z*delta.z);
        if(raycastWorld(eyePos,unit(delta),house,SIZE_MAX,SIZE_MAX,distance,hit,n))
            world.origin=plus(hit,times(n,.06f));
        if(drops.size()>=8)drops.erase(drops.begin());
        drops.push_back({world,plus(cam.rotate({-1.95f,.15f,1.12f}),{0,.18f,0})});
    }
    static void step(Drop& d,float dt){
        d.age+=dt;
        while(!d.resting && dt>0){
            float h=std::min(dt,1.f/90);dt-=h;
            d.pose.roll(10.f*h);
            d.velocity.y-=9.81f*h;
            V v=d.velocity;
            float speed=std::sqrt(v.x*v.x+v.y*v.y+v.z*v.z);
            if(speed<.0001f)continue;
            V hit,n,dir=times(v,1/speed);
            if(!raycastWorld(d.pose.origin,dir,house,SIZE_MAX,SIZE_MAX,speed*h+.032f,hit,n)){
                d.pose.origin=plus(d.pose.origin,times(v,h));continue;
            }
            float vn=v.x*n.x+v.y*n.y+v.z*n.z;
            if(vn>0){n=times(n,-1);vn=-vn;}
            d.pose.origin=plus(hit,times(n,.034f));
            d.velocity=sub(times(sub(v,times(n,vn)),.54f),times(n,.26f*vn));
            if(n.y>.6f && -vn<1.8f){
                // Rest on the broad face, aligned to the local ground slope.
                V side=unit(cross(n,{.67f,0,.74f}));
                d.pose={n,side,cross(side,n),plus(hit,times(n,.027f))};
                d.resting=true;
            }
        }
    }
    void update(float dt,float before,float after,V eyePos,float yaw,float pitch){
        for(auto& d:drops)step(d,dt);
        drops.erase(std::remove_if(drops.begin(),drops.end(),[](const Drop& d){return d.age>12;}),drops.end());
        constexpr float threshold=duration*(1-release);
        if(count && before>=threshold && after<threshold){
            eject(eyePos,yaw,pitch);
            step(drops.back(),threshold-after);
        }
    }
};
