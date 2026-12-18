#include "../Source/BBAEBIUS/BossEntrance.h"
#include "../Source/BBAEBIUS/GladiatorGear.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <string>
using namespace Sand;

struct Clip {float GetPlayLength()const{return 2.3f;}};
struct Rig {
    struct {
        Clip source;
        bool missing=false;
        bool IsValidIndex(int i)const{return i>=0&&i<11;}
        Clip* operator[](int){return missing?nullptr:&source;}
    } Takes;
    int Current=0,Previous=0;
    float From=0,At=0,Mix=1,Weight=0,GuardLift=0,Stride=0;
    PerformanceCue Cue;
};
int main(){
    std::set<std::wstring> calls;
    for(int level=1;level<=NoonLength;level++)for(int hz:{30,60,120})for(int skip:{0,1,2}){
        Game g;g.field=g.playerView=true;g.selectSeries(Series::Story);
        g.level=level;g.card=storyFixture(level);g.prepareCard();
        const V a=g.a.p,b=g.b.p;
        int friends=g.standing(true),enemies=g.standing(false);
        BossEntrance e;assert(!e.begin(g,true));
        assert(e.begin(g,false)==storyBoss(level));
        if(!e.active())continue;
        Mesh weapon,offhand;
        primaryGear(weapon,g.b.school,g.b.weapon!=0);
        secondaryGear(offhand,g.b.school,storyStyle(level));
        assert(weapon.size>0&&offhand.size>0);
        Rig rig;int names=0,steps=0,poses=0;
        Rig missing;missing.Takes.missing=true;
        assert(!e.bind(missing)&&missing.Current==0);
        e.advance(1,true,true);assert(e.active()&&e.time==0);
        for(int i=0;i<7*hz&&e.active();i++){
            e.advance(1.f/hz,(skip==1&&i==0)||(skip==2&&i==2*hz));
            names+=e.call;steps+=e.footfalls;
            if(!e.active())break;
            const auto frame=e.frame(g);
            assert(e.bind(rig)&&rig.At>=0&&rig.At<=2.3f&&rig.Mix>=0&&rig.Mix<=1);
            assert((frame.eye-frame.aim).len()>1.2f&&frame.lens>34);
            assert(frame.rival.school==g.b.school&&fabsf(frame.rival.face.len()-1)<.001f);
            if(g.card.bridge())assert(fabsf(frame.rival.p.x)<DeckX&&fabsf(frame.rival.p.y)<DeckY);
            if(rig.Current>1)++poses;
            if(e.call)calls.insert(e.title());
        }
        assert(!e.active()&&!e.begin(g,false));
        if(!skip)assert(names==1&&poses>0&&steps==e.plan().steps);
        if(skip==1)assert(names==0&&steps==0);
        assert((g.a.p-a).len()==0&&(g.b.p-b).len()==0&&(e.frame(g).rival.p-b).len()==0);
        assert(g.standing(false)==enemies&&g.standing(true)==friends&&g.roundTime==0);
        assert(!e.bind(rig));
        g.series=Series::Infinite;BossEntrance other;assert(!other.begin(g,false));
    }
    assert(calls.size()==8);
    puts("8 calls, 3 rates, 3 exit paths, take binding, pause, positions and counts OK");
}
