#include "../Source/BBAEBIUS/ArmorerGoods.h"
#include <cassert>
#include <cstdio>
using namespace Sand;

int main(){
    Mesh m;
    for(int id:{Armorer::Shield,Armorer::Spear}){
        Shop::product(m,id);
        assert(m.size>300 && !(m.size%3));
        float lo=9,hi=-9;
        for(int i=0;i<m.size;++i){
            const V v=m.data[i].p;
            assert(fabsf(v.x)<.19f&&fabsf(v.y)<.56f&&v.z>=Shop::Pad-.0001f&&v.z<1.54f);
            lo=fminf(lo,v.z);hi=fmaxf(hi,v.z);
            if(i%3==0)assert(cross(m.data[i+1].p-v,m.data[i+2].p-v).len()>1e-10f);
        }
        assert(fabsf(lo-Shop::Pad)<.0001f);
        printf("item %d: %d triangles, Z %.4f..%.4f m\n",id,m.size/3,lo,hi);
    }
    Game g;
    g.selectSeries(Series::Story);
    auto win=[&](){
        g.b.hp=0;for(int i=0;i<65;++i)g.tick(1.f/60,0);
        assert(g.phase==Reward);
    };
    auto next=[&](int id){
        assert(g.purse.order(g.boutId,id,1,g.upgrades));
        assert(g.leaveArmory());
        Shop::fitPlayer(g);
    };
    Fighter baseline;baseline.block=true;
    baseline.receive(Slash,Chest,1,0);
    win();next(Armorer::Shield);
    assert(g.purse.gold==5&&g.a.school==School::Murmillo);
    g.a.block=true;g.a.receive(Slash,Chest,1,0);
    assert(g.a.guard>baseline.guard);
    win();assert(!g.purse.order(g.boutId,Armorer::Spear,1,g.upgrades));
    assert(g.leaveArmory());win();next(Armorer::Spear);
    g.a.move=Thrust;baseline.move=Thrust;
    assert(g.a.school==School::Hoplomachus&&g.a.reach()>baseline.reach()+.63f);
    const float armor=g.a.armor;
    Shop::fitPlayer(g);
    assert(armor>0&&g.a.armor==armor);
    g.restart();Shop::fitPlayer(g);
    assert(g.a.school==School::Open&&!g.a.armor);
}
