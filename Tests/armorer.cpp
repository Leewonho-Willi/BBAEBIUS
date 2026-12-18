#include "../Source/BBAEBIUS/Armorer.h"
#include "../Source/BBAEBIUS/CombatBreath.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace Sand;
static void win(Game& g) {
    g.b.finish(Condition::Immediate);
    g.tick(.01f,0);
    for(int i=0;i<10;i++)g.tick(.1f,0);
    assert(g.phase==Reward||g.phase==Champion);
}
static void store(){
    Game g;
    g.selectSeries(Series::Story);
    win(g);
    auto& p=g.purse;
    assert(p.gold==100&&p.earned==100&&!p.afford(1));
    p.settle(g.boutId,g.level,false);
    assert(p.gold==100);
    g.tick(.02f,Two);g.tick(.02f,ContinueRun);
    assert(p.gold==100&&p.denied>0&&g.phase==Reward&&!p.mace&&!g.upgrades[0]);
    g.tick(.02f,Four);g.tick(.02f,ContinueRun);
    assert(p.gold==100&&g.level==2&&g.phase==Fight);
    win(g);int cash=p.gold;
    g.tick(.02f,Two);
    assert(g.phase==Reward&&p.gold==cash);
    g.tick(.02f,ContinueRun);
    assert(g.level==3&&p.mace&&g.a.weapon&&g.upgrades[0]==1&&p.gold==cash-145);
    for(int i=0;i<8;i++)g.tick(.01f,ContinueRun);
    assert(p.gold==cash-145&&g.level==3);
    g.tick(.02f,Light);g.tick(.02f,0);
    assert(g.a.move==Swing);
    win(g);cash=p.gold;
    g.tick(.02f,Three);g.tick(.02f,ContinueRun);
    assert(g.level==4&&g.a.weapon&&g.a.armor>.09f&&p.gold==cash-75);
    win(g);g.tick(.02f,One);g.tick(.02f,ContinueRun);
    assert(!p.mace&&!g.a.weapon&&g.upgrades[0]==2);
    g.a.hp=0;cash=p.gold;g.tick(.01f,0);
    assert(g.phase==Defeat&&p.gold==cash);
    g.restart();assert(!p.gold&&!p.mace&&!g.upgrades[0]&&!g.upgrades[1]);
    g.level=10;g.round();win(g);cash=p.gold;
    g.tick(.02f,ContinueRun);
    assert(g.phase==Reward&&g.endless&&p.gold==cash);
    g.tick(.02f,0);g.tick(.02f,Four|ContinueRun);
    assert(g.phase==Fight&&g.level==11&&p.gold==cash);
}
int main(){
    store();
    for(bool npc:{false,true})for(int hz:{30,60,120}){
        Fighter f;
        f.start(Thrust,1,npc);
        float ready=f.wind;
        for(int k=0;k<7;k++)f.start(Thrust,1,npc);
        assert(f.breath==0&&f.hp>0&&f.swing>0&&f.wind>ready+.14f);
        CombatBreath cycle;int breaths=0;
        for(int i=0;i<3*hz;i++)breaths+=cycle.step(f,1./hz,1).exhales;
        assert(breaths>1);
        f.interrupt();f.speed=0;
        for(int i=0;i<hz;i++)f.decay(1.f/hz);
        assert(fabsf(f.breath-18)<.001f);
        f.lung=8;f.start(Smash,1,npc);
        assert(fabsf(f.breath-18)<.001f);
        f.decay(3);assert(!f.hp&&!cycle.step(f,.1,1).frequency);
    }
    puts("Armorer: one settlement, saving, insufficient cash, loadout, defeat, endless and tired attacks OK");
}
