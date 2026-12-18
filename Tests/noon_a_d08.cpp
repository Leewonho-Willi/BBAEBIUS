#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
using namespace Sand;
int main(){
    for(int hz:{30,60,120})for(int hero:{0,1}){
        Game g;g.restart();
        Fighter& f=hero?g.a:g.b;
        Fighter& t=hero?g.b:g.a;
        f.armor=0;f.hp=f.maxHp=500;
        float depth=f.receive(Slash,Chest,1,.42f,false);
        assert(depth>.56f&&depth<.70f);
        f.hp=100;float v=f.bleed;
        for(int n=0;n<12*hz;++n)f.decay(1.f/hz);
        assert(fabsf(100-f.hp-1.30f)<.005f&&v==f.bleed);
        f.hp=500;f.block=true; f.guard=100;
        assert(f.receive(Smash,Head,1,1)==0&&!f.headClock.pending());
        f.block=false;f.receive(Smash,Head,1,1,false);
        assert(f.hp>0&&f.headClock.pending());
        for(int n=0;n<5*hz;++n)f.decay(1.f/hz);
        assert(f.hp==0&&f.trauma.ending==Condition::Incapacitated);
        g.round();assert(f.headClock.bout==g.boutId&&!f.headClock.pending()&&f.bluntContact==0);
        f.p={};t.p={1,0,0};f.face={1,0,0};t.block=false;
        f.start(Bash,1,false);f.swing=.39f;f.severed=true;
        const float hp=t.hp;g.strike(f,t,.03f);assert(t.hp==hp&&f.swing==0);
        g.series=Series::Story;g.level=7;g.round();assert(g.card.teams());
        for(auto& p:g.lanes)assert(p.ally.headClock.bout==g.boutId&&p.rival.headClock.bout==g.boutId);
    }
    puts("D08 both fighters 30/60/120Hz: cut, blocked head, delayed stop, team reset and interrupted bash");
}
