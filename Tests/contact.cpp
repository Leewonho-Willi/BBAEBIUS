#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace Sand;

int main(){
    Segment point{{.1f,0,0},{.1f,0,0},.1f};
    Segment blade{{0,0,0},{1,0,0},.026f};
    auto small=closest(point,blade);
    assert(small.dist2<1.e-8f&&fabsf(small.v-.1f)<1.e-6f);
    auto both=closest(point,point);
    assert(!both.dist2);
    Segment forearm{{.3f,.16f,0},{.7f,.16f,0},.06f};
    auto parallel=closest(blade,forearm);
    assert(fabsf(parallel.dist2-.0256f)<1.e-6f);
    for(int hz:{24,30,60,120,240}){
        // A moving calf crosses a sweeping blade between samples. Solve for
        // the first overlap analytically, then compare all frame rates.
        float dt=1.f/hz;
        float result=-1;
        for(int frame=0;frame<hz;++frame){
            auto edge=[](float t){return Segment{{0,-1+10*t,.14f},{1,-1+10*t,.14f},.025f};};
            auto leg=[](float t){return Segment{{.75f,.15f-t,.11f},{.74f,.15f-t,.57f},.065f};};
            float a=frame*dt,b=(frame+1)*dt;
            Contact hit;
            if(sweepPair(edge(a),edge(b),leg(a),leg(b),dt,hit)){
                result=a+dt*hit.time;
                assert(hit.valid()&&hit.blade>.72f&&hit.blade<.76f&&fabsf(hit.velocity-11)<.001f);
                assert(fabsf(hit.normal.len()-1)<1.e-5f);
                // A stationary shield ahead of that calf intercepts first.
                Segment shield={{.62f,-.024f,0},{.62f,-.024f,.52f},.056f};
                assert(sweepPair(edge(a),edge(b),shield,shield,dt,hit));
                assert(a+dt*hit.time<result);
                assert(!sweepPair(edge(a),edge(b),leg(a),leg(b),dt,hit));
                break;
            }
        }
        assert(fabsf(result-1.06f/11)<.0001f);
        printf("contact %3d Hz t=%.6fs\n",hz,result);
    }
    Contact miss;
    assert(!sweepPair(blade,blade,forearm,forearm,.016f,miss));
    assert(!sweepPair(blade,blade,point,point,.4f,miss));
    auto warped=blade;
    warped.a.x+=15;warped.b.x+=15;
    assert(!sweepPair(blade,warped,point,point,.03f,miss));
    for(int i=0;i<5;++i){
        Trauma active;
        active.orientation=i;
        active.contact=Timing[i][0];active.settle=Timing[i][1];active.rise=1;
        assert(active.descending()&&active.falling()&&!active.low);
        float last=0;
        for(int j=1;j<=120;++j){
            active.step(active.contact/120.f,false);
            assert(active.low>=last&&active.low<=1.f);
            last=active.low;
        }
        assert(last>.9999f);
        active.step(.25f*active.settle,false);
        assert(active.low==1&&active.falling()&&!active.descending());
        active.step(active.settle+active.rise,false);
        assert(!active.falling()&&!active.low);
    }
}
