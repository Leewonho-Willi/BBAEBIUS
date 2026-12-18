#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
using namespace Sand;

int main(){
    Game g;
    g.selectSeries(Series::Story);
    auto& p=g.purse;
    auto& u=g.upgrades;
    const unsigned n=g.boutId;
    assert(!p.equip(Armorer::Mace));
    p.settle(n,1,false);
    assert(p.gold==100&&!p.order(n,Armorer::Mace,1,u));
    assert(!p.order(n,Armorer::Sword,2,u)&&!p.order(n,999,1,u));
    p.cancel();
    assert(!p.denied&&p.gold==100&&!p.boughtBout);
    assert(p.order(n,Armorer::Sword,1,u));
    assert(p.gold==15&&u[0]==1&&!p.order(n,Armorer::Sword,1,u));
    p.settle(n,2,true);
    p.settle(n-1,2,true);
    assert(p.gold==15&&p.paidBout==n);
    g.round();
    p.settle(g.boutId,2,true);
    const auto next=g.boutId;
    assert(p.gold==163&&!p.order(next,Armorer::Sword,1,u));
    assert(p.gold==163&&p.boughtBout==n&&u[0]==1);
    assert(p.order(next,Armorer::Mace,1,u)&&p.mace&&p.gold==18);
    assert(!p.equip(Armorer::Spear)&&p.mace);
    assert(p.equip(Armorer::Sword)&&!p.mace&&p.gold==18);
    auto data=p.save();
    Armorer copy;
    int stats[3]={};
    assert(copy.restore(data,next,stats)&&stats[0]==2&&copy.gold==18);
    assert(copy.equip(Armorer::Mace)&&copy.mace&&!copy.order(next,Armorer::Sword,2,stats));
    assert(!copy.restore(data,next-1,stats));
    auto bad=data;
    bad.version++;
    assert(!copy.restore(bad,next,stats));
    bad=data;bad.weapon=Armorer::Spear;
    assert(!copy.restore(bad,next,stats));
    bad=data;bad.gold=-1;
    assert(!copy.restore(bad,next,stats)&&copy.gold==18&&copy.mace&&stats[0]==2);
    p.settle(next+1,3,false);
    assert(p.order(next+1,Armorer::Sword,2,u)&&p.tier(Armorer::Sword)==2);
    g.round();
    assert(g.a.weapon==0&&g.a.power>1&&p.tier(Armorer::Mace)==1);
    g.a.hp=0;g.tick(.02f,0);
    assert(g.phase==Defeat&&p.tier(Armorer::Sword)==2);
    g.restart();
    assert(!p.gold&&!p.tier(Armorer::Sword)&&!p.equip(Armorer::Mace)&&!u[0]);
    puts("E02: exact orders, ownership, loadout, settlement, V1 restore and reset passed");
}
