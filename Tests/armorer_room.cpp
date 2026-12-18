#include "../Source/BBAEBIUS/ArmorerGoods.h"
#include "../Source/BBAEBIUS/ArmorerRoom.h"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace Sand;
namespace {
struct Extent {
    V low{12,12,12},high{-12,-12,-12};
    void add(V p){
        low={fminf(low.x,p.x),fminf(low.y,p.y),fminf(low.z,p.z)};
        high={fmaxf(high.x,p.x),fmaxf(high.y,p.y),fmaxf(high.z,p.z)};
    }
};
Extent bounds(const Mesh& m,const char* name){
    assert(m.size>0&&m.size%3==0);
    Extent a;
    int bad=0;
    for(int i=0;i<m.size;++i){
        auto v=m.data[i];
        assert(std::isfinite(v.n.len())&&std::isfinite(v.p.len())&&v.p.len()<9);
        a.add(v.p);
        if(i%3==0&&cross(m.data[i+1].p-v.p,m.data[i+2].p-v.p).len()<1.e-10f)++bad;
    }
    std::printf("%s %d tris, (%g %g %g)..(%g %g %g) collapsed=%d\n",name,m.size/3,
        a.low.x,a.low.y,a.low.z,a.high.x,a.high.y,a.high.z,bad);
    assert(!bad);
    return a;
}
}
int main(){
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Mesh m;
    Shop::buildRoom(m);
    auto room=bounds(m,"room");
    assert(room.low.x<=-4.4f&&room.low.y<=-2.55f&&room.high.y>=2.55f&&room.high.z>=3.30f);
    int count=m.size;
    auto p=m.data[count/2].p;
    Shop::buildRoom(m);
    assert(m.size==count&&(m.data[count/2].p-p).len()==0);
    Shop::bench(m);
    auto tray=bounds(m,"tray");
    assert(tray.low.z>1.02f&&tray.high.z<1.060f&&tray.high.y<=Shop::HalfWidth+.001f);
    for(int i=0;i<3;++i){
        Shop::product(m,i);
        auto item=bounds(m,i==0?"sword":i==1?"mace":"cuirass");
        assert(fabsf(item.low.z-Shop::Pad)<.0001f&&item.high.z<Shop::Interior::Head);
        assert(item.low.y>=-Shop::HalfWidth+.052f&&item.high.y<=Shop::HalfWidth-.052f);
        assert(item.low.x>-.25f&&item.high.x<.25f);
        if(i<2)assert(item.high.y-item.low.y>1.1f);
    }
    Shop::product(m,-1);assert(!m.size);
    Shop::product(m,3);assert(!m.size);
    for(int n=0;n<=30;++n){
        m.size=0;Shop::hands(m,n*.071f,cap(n/13.f),cap((n-13)/17.f),0,Shop::HalfWidth);
        for(int i=0;i<m.size;++i){
            V v=m.data[i].p;
            assert(v.z>Shop::Interior::Sill&&v.z<Shop::Interior::Head&&fabsf(v.y)<Shop::Interior::Slot);
            float rx=v.x-Shop::trayX(cap(n/13.f),cap((n-13)/17.f));
            // The pommel and tip only reach the grip at the centre line.
            if(fabsf(rx)<.05f&&v.z>=Shop::Pad&&v.z<1.15f)assert(fabsf(v.y)>.66f);
            if(fabsf(rx)<.14f&&v.z>=Shop::Pad)assert(fabsf(v.y)>.566f);
        }
    }
}
