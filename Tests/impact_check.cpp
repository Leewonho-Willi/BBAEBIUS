#include "../Source/BBAEBIUS/ContactDrops.h"
#include <cassert>
#include <initializer_list>
#include <cstdio>
#include <cmath>

using namespace Sand;
static void attack(Game& g,Fighter& source,Fighter& target,int move,int zone,int hz){
    source.target=zone;
    source.start(move,1.0f,&source==&g.b);
    while(source.swing>0){
        g.strike(source,target,1.f/hz);
        assert(target.hp>0);
    }
}
static float trial(int hz,bool player,int scenario){
    Game g;
    g.field=true;g.round();
    g.a.p={0,-.83f,0};g.b.p={0,.83f,0};g.a.face={0,1,0};g.b.face={0,-1,0};
    Fighter& source=player?g.b:g.a;
    Fighter& target=player?g.a:g.b;
    const float start=target.hp;
    if(scenario==3)target.block=true;
    if(scenario==0){
        attack(g,source,target,Slash,Arm,hz);
        assert(!target.severed&&!target.canBlock()&&target.shieldDelay>0&&target.bleed>0);
        attack(g,source,target,Slash,Arm,hz);
        assert(target.severed&&!target.canBlock()&&!target.block&&g.lastContact.separated);
        const float arm=target.injury[Arm];
        assert(g.lastContact.drops==27&&g.shieldFor(target).active);
        attack(g,source,target,Slash,Arm,hz);
        assert(target.injury[Arm]==arm&&!g.lastContact.separated);
    }else if(scenario==1){
        attack(g,source,target,Slash,Chest,hz);
        assert(target.trauma.kind==InjuryKind::Cut && target.bleed>0);
        assert(g.lastContact.zone==Chest&&!g.lastContact.separated&&g.lastContact.drops>0);
        assert(!target.lung&&!target.severed);
    }else if(scenario==2){
        attack(g,source,target,Smash,Chest,hz);
        assert(target.trauma.kind==InjuryKind::Internal&&target.trauma.falling());
        assert(target.winded>0 && g.lastContact.drops==0&&!target.bleed);
    }else{
        attack(g,source,target,Slash,Chest,hz);
        assert(start==target.hp&&!target.bleed&&!g.lastContact.drops&&!target.injury[Chest]);
    }
    const float before=target.hp;
    for(int n=0;n<hz;++n)target.decay(1.f/hz);
    if(scenario<2){
        assert(target.warmth<100 && target.hp<before);
        assert(std::abs(before-target.hp-target.bleed)<.002f);
    }else assert(target.warmth==100&&target.hp==before);
    const float end=target.hp;
    g.round();
    assert(!target.severed&&!target.bleed&&target.warmth==100&&target.hp==target.maxHp);
    return end;
}

static void simultaneousBlocks(){
    Game g;
    g.field=true;g.series=Series::Story;g.level=7;g.round();
    assert(g.card.teams());
    const V edge={15,-20,.3f};
    g.count=352;
    g.burst(edge,2,3); // already positioned by the loose blade
    for(auto& lane:g.lanes){
        lane.ally.p=lane.rival.p+V{-1.32f,0,0};
        lane.rival.block=true;
        attack(g,lane.ally,lane.rival,Slash,Chest,60);
    }
    g.swapFocus(g.lanes[2]); // The actor slot stays with the defender.
    int sparks[11]={};
    for(auto& p:g.dust)if(p.type==2){
        assert(p.hitOwner>=0&&p.hitOwner<11);
        ++sparks[p.hitOwner];
        if(p.hitOwner){
            auto* actor=g.bySlot(p.hitOwner-2);
            assert(actor&&actor->p.y==p.p.y&&actor->hp==actor->maxHp);
        }else assert((p.p-edge).len()<1.e-6f);
    }
    assert(sparks[0]==3);
    for(int i=3;i<=6;++i)assert(sparks[i]==27);
    g.burst(edge,2,360);
    for(auto& p:g.dust)assert(!p.hitOwner);
}
int main(){
    simultaneousBlocks();
    for(bool player:{true,false})for(int scenario=0;scenario<4;++scenario){
        const float expected=trial(60,player,scenario);
        for(int hz:{24,30,60,120,144})assert(std::abs(trial(hz,player,scenario)-expected)<.004f);
    }
    std::puts("impact: two fighters x four cases x five rates, including repeat strike and reset, passed");
}
