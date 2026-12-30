// Build with the same SDL3 include directory as the game. No GPU or SDL runtime required.
#include "../src/railway.h"
#include <cassert>

int main(){
    Rail::Shuttle train;
    for(int i=0;i<=Rail::last;++i){
        V previous=Rail::point(i*Rail::spacing);
        assert(std::abs(Rail::axis(previous.z)-previous.x)<.001f);
        if(i==Rail::last)break;
        double length=0;
        for(int step=1;step<=500;++step){
            V p=Rail::point(i*Rail::spacing+step);
            V delta=sub(p,previous);
            length+=std::hypot(delta.x,delta.y,delta.z);
            previous=p;
        }
        assert(std::abs(length-Rail::spacing)<.002);
    }
    for(int i=0;i<8;i++){
        int station=i<=4?i:8-i;
        assert(train.ready(station));
        assert(train.dir==(i<4?1:-1));
        for(int car:{0,1}){
            train.car=car;
            assert(train.stationAt(train.exitPoint())==station);
        }
        train.advance(Rail::Shuttle::dwell-1);
        assert(!train.stopped() && train.open()==0);
        float before=train.position();
        int direction=train.dir;
        for(int step=0;step<120;++step){
            train.advance(.25f);
            float distance=(train.position()-before)*direction;
            assert(distance>=0 && distance<5.44f);
            before=train.position();
        }
        assert(train.stopped() && !train.ready(train.stop));
        train.advance(1);
    }
    assert(train.ready(0));
    for(int i:{3,2,1,4,0}){
        train.wait(i);
        assert(train.ready(i));
    }
}
