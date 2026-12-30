float creekCenter(float z);
float creekBankWidth(float z);
namespace Rivers {
// Cross sections use absolute coordinates so the banks and water surface
// are identical when neighbouring tiles are generated independently.
struct Section {
    float center,arm,radius,sideRadius,level;
    float edge(float x)const{
        return std::min(std::abs(x-center)-radius,std::abs(x-arm)-sideRadius);
    }
};
int basin(float x){
    if(x>=115)return 1+int(std::floor((x-115)/112.f));
    if(x< -67)return -1-int(std::floor((-x-67)/112.f));
    return 0;
}
Section section(int id,float z){
    float origin=id>0?171+(id-1)*112:id<0?-120+(id+1)*112:-16.5f;
    float salt=float(id*37);
    auto n=[&](float span,unsigned key){return Wild::noise(salt,z,span,key);};
    float x=origin+31*(n(49,551)-.5f)+12*(n(22,914)-.5f)+3*(n(9,222)-.5f);
    float w=2.3f+3.9f*n(34,768)+.82f*n(7,470);
    float phase=(Wild::hash(id,1,87)%1000)*.001f;
    float bend=std::sin(z*.037f+phase*6.283185f);
    float fork=Wild::smooth((std::abs(bend)-.53f)*2.1f);
    float side=x+(bend>0?1:-1)*fork*(12+8*n(45,331));
    float level=3.8f+4.2f*(1-std::cos(z*.024f+phase*6.283185f));
    if(!id){
        float d=std::max(0.f,std::abs(z)-groundHalfExtent),k=Wild::smooth(d/35);
        float localCenter=creekCenter(z);
        x=localCenter+(x-localCenter)*k;
        side=localCenter+(side-localCenter)*k;
        w=creekBankWidth(z)*.68f*(1-k)+w*k;
        // Keep the western tributaries on the creek side of the approach.
        if(z>groundHalfExtent && z<290){
            float limit=TownRoute::center(z)-15-14*k;
            x=std::min(x,limit);
            side=std::min(side,limit);
        }
        if(z>groundHalfExtent && z<2090){
            float bank=Rail::axis(z)-13;
            float blend=k*(1-Wild::smooth((z-2050)/40));
            x-=std::max(0.f,x-bank)*blend;
            side-=std::max(0.f,side-bank)*blend;
        }
        level=-.13f+k*level;
    }
    return {x,side,w,1.65f+1.15f*n(19,93),level};
}
// Terrain generation samples the same few rows many times for normals,
// collision and decoration. Cache only integer rows, including the seed key.
Section sample(int id,int z){
    struct Entry {int id=0,z=0;unsigned seed=0;bool valid=false;Section s{};};
    static Entry rows[512];
    auto& e=rows[(unsigned(id)*113u+unsigned(z))%512];
    if(!e.valid||e.id!=id||e.z!=z||e.seed!=Wild::seed)
        e={id,z,Wild::seed,true,section(id,float(z))};
    return e.s;
}
float carve(float x,float z,float ground){
    if(Wild::outside(x,z)<=0)return ground;
    int id=basin(x);
    if(!id&&std::abs(z)<=groundHalfExtent)return ground;
    auto s=sample(id,int(z));
    float e=s.edge(x);
    if(e>=23)return ground;
    float ford=0;
    if(x>groundEast){
        float offset=(Wild::noise(x,z,4,721)-.5f)*1.6f;
        ford=Wild::smooth(1-std::abs(z-Wild::trail(x)+offset)/6);
    }
    float depth=.55f+.43f*Wild::noise(x,z,8,137);
    depth+=(.25f-depth)*ford;
    float bed=s.level-depth*Wild::smooth(-e/2.2f);
    // Shape a damp shelf, then blend the valley into the distant relief.
    float bank=s.level+.33f*std::max(0.f,e);
    float y=e<=0?bed:bank+(ground-bank)*Wild::smooth((e-1)/22);
    // A large bend can put the outer slope near a basin boundary.
    // Return to untouched terrain there to avoid a vertical step.
    float seam=id>0?56-std::abs(x-(171+(id-1)*112)):
               id<0?56-std::abs(x-(-123+(id+1)*112)):std::min(x+67,115-x);
    float weight=Wild::smooth(seam/8);
    if(!id)weight*=Wild::smooth((std::abs(z)-groundHalfExtent)/5);
    y=ground+(y-ground)*weight;
    return y;
}
V flow(float x,int z){
    int id=basin(x);
    auto a=sample(id,z-1),b=sample(id,z+1),s=sample(id,z);
    bool side=std::abs(x-s.arm)-s.sideRadius<std::abs(x-s.center)-s.radius;
    float dx=.5f*(side?b.arm-a.arm:b.center-a.center);
    float speed=std::clamp((a.level-b.level)*2.5f,-1.f,1.f);
    if(!id&&std::abs(z)<=groundHalfExtent)speed=-.42f;
    speed/=std::sqrt(1+dx*dx);
    return {s.level,dx*speed,speed};
}
}
