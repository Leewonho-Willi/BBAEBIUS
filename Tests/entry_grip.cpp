#include "../Source/BBAEBIUS/BodyReaction.h"
#include "../Source/BBAEBIUS/StoryEntrance.h"
#include <cstdio>
#include <cassert>
#include <initializer_list>
using namespace Sand;

int main(){
    for(int hz:{24,30,60,120,144,240}){
        float dt=1.f/hz;
        for(int key:{Light,Heavy}){
            Game g;
            g.field=g.playerView=g.requestEntry=true;
            g.climate.forced=Climate::Clear;
            g.round();
            for(int i=0;i<4*hz&&g.entry.holding();++i){
                g.tick(dt,Forward|key);
                assert(!g.a.held&&!g.a.swing&&!g.a.charging&&!g.bufferTime&&!g.pendingAttack);
            }
            assert(g.entry.entered);
            g.tick(dt,Forward|key);g.tick(dt,Forward);
            assert(!g.a.swing&&!g.a.held&&!g.pendingAttack);
            g.tick(dt,key);g.tick(dt,0);
            assert(g.a.swing>0&&g.a.move==(key==Light?Slash:Thrust));
            g.restart();
            assert(!g.a.held&&!g.pendingAttack&&!g.a.swing);
            g.requestEntry=false;g.round();
            assert((g.a.p+g.b.p).len()<.001f);
        }
        for(bool player:{true,false})for(int action:{Thrust,Slash}){
            Game g;g.round();
            Fighter& f=player?g.a:g.b;
            f.hp=f.maxHp=200;
            f.receive(action,Arm,1,1);
            assert(f.armPain>.95f&&!f.severed&&!f.canBlock()&&f.shieldDelay>.5f);
            for(int i=0;i<hz/3;i++)f.decay(dt);
            auto cue=BodyReaction::derive(f,.33f,.02f);
            assert(cue.release>.78f&&cue.lookYaw<-.50f&&cue.lookPitch>.33f);
            for(int i=0;i<hz;i++)f.decay(dt);
            cue=BodyReaction::derive(f,1.33f,0);
            assert(cue.lookYaw==0&&cue.lookPitch==0&&cue.release>0&&f.canBlock());
            for(int i=0;i<hz*2;i++)f.decay(dt);
            assert(BodyReaction::derive(f,3.33f,0).release==0);
            f.receive(Thrust,Arm,1,1);
            assert(!f.severed);
            f.receive(Slash,Arm,1,1);
            assert(f.severed&&!f.canBlock()&&!BodyReaction::derive(f,4,0).shieldArm);
            g.round();assert(f.canBlock()&&f.armPain==0&&f.hitAge>1);
            f.receive(Slash,Arm,1,1,false,1);
            assert(!f.injury[Arm]&&f.rightArmInjury>.9f&&f.canBlock());
            for(int i=0;i<hz/3;i++)f.decay(dt);
            assert(BodyReaction::derive(f,.33f,0).lookYaw>.5f);
            f.receive(Slash,Arm,1,1);
            assert(!f.severed);
        }
        Game g;g.round();g.think=30;
        g.a.block=true;g.a.receive(Slash,Arm,1,1);
        assert(g.a.canBlock()&&g.a.armPain==0);
        g.a.receive(Thrust,Arm,1,1,false);
        g.tick(dt,Guard|Shove);
        assert(!g.a.block&&!g.a.parry&&!g.a.swing);
    }
    std::puts("Entry: held attack discarded, fresh press accepted. Both actors: arm suspension, gaze, recovery, guard and opposite limb at 24-240 Hz passed.");
}
