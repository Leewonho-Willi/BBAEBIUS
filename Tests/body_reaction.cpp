#include "../Source/BBAEBIUS/LandingPose.h"
#include "../Source/BBAEBIUS/ContactDrops.h"
#include <cstdlib>
#include <cmath>
#include <cstdio>
#include <initializer_list>

#define CHECK(x) do {if(!(x)){std::fprintf(stderr,"%d: %s\n",__LINE__,#x);std::abort();}} while(false)
using namespace Sand;

static void reactions(int hz,int who){
    Game game;
    Fighter& f=who?game.b:game.a;
    const float dt=1.f/hz;
    f.skill=.85f;
    const auto healthy=BodyReaction::derive(f,0,0);
    CHECK(healthy.active && healthy.shieldArm && !healthy.oneLeg);
    f.push=f.face.right();
    f.lastZone=Head;
    auto right=BodyReaction::derive(f,0,.36f);
    f.push=f.push*(-1);
    auto left=BodyReaction::derive(f,0,.36f);
    CHECK(right.chestRoll<0&&left.chestRoll>0&&right.head>healthy.head);
    f.hp=f.maxHp=200;
    f.receive(Slash,Arm,1,1);
    CHECK(!f.severed);
    f.receive(Slash,Arm,1,1);
    CHECK(f.severed && !f.block && f.bleed>0);
    f.topple(.83f);
    bool braced=false;
    for(int i=0;i<3*hz;++i){
        f.decay(dt);
        auto response=BodyReaction::derive(f,i*dt,0);
        CHECK(!response.shieldArm && response.braceLeft==0);
        if(response.braceRight>.1f)braced=true;
    }
    auto cold=BodyReaction::derive(f,3,0);
    CHECK(braced && f.warmth<100 && cold.drop>healthy.drop);
    CHECK(cold.braceRight==0 && cold.shake!=0);
    game.round();
    f.skill=.78f;
    f.hp=f.maxHp=200;
    f.receive(Slash,Leg,1,1);f.receive(Slash,Leg,1,1);
    CHECK(f.legLost && f.hop>0);
    float peak=0;
    for(int i=0;i<3*hz;++i){
        f.decay(dt);
        auto response=BodyReaction::derive(f,i*dt,0);
        CHECK(response.oneLeg==(f.hop>0&&!f.knock));
        if(!response.oneLeg)CHECK(response.hop==0);
        peak=fmaxf(peak,response.hop);
    }
    CHECK(peak>.97f && f.prone());
    f.receive(Slash,Leg,1,1);f.receive(Slash,Leg,1,1);
    CHECK(f.bothLegsLost&&!BodyReaction::derive(f,4,0).oneLeg);
    game.round();
    f.receive(Thrust,Chest,1,1);
    CHECK(f.lung>0);
    auto hurt=BodyReaction::derive(f,0,0);
    CHECK(hurt.breathing>healthy.breathing&&hurt.chestPitch>healthy.chestPitch);
    for(int i=0;i<14*hz&&f.hp>0;++i)f.decay(dt);
    CHECK(!f.hp&&!BodyReaction::derive(f,14,0).active);
    game.round();
    f.start(Slash,0,false);
    for(int n=0;n<3;++n)f.receive(Slash,Head,1,1);
    CHECK(f.headLost && !f.swing && !f.block && !f.hp);
    auto ended=BodyReaction::derive(f,15,.36f);
    CHECK(!ended.active&&!ended.shake&&!ended.breathing&&!ended.hop);
    game.round();
    CHECK(BodyReaction::derive(f,0,0).active&&!f.legLost&&!f.severed);
}

static void checkSupports(const LandingPose& pose,const BodyReaction& body){
    float total=pose.load.torso;
    for(int i=0;i<2;++i){
        const auto& limb=body.support.usable[i];
        const auto& part=pose.side[i];
        const auto& weight=pose.load.side[i];
        CHECK(part.reach>=0&&part.reach<=1&&std::isfinite(part.wrist.len()));
        CHECK(limb.palm||(!part.reach&&!weight.palm));
        CHECK(limb.knee||(!part.thigh&&!part.knee&&!weight.knee));
        CHECK(limb.sole||(!part.ankle&&!weight.sole));
        total+=weight.palm+weight.knee+weight.sole;
    }
    if(pose.load.stage!=RecoveryStage::Off)CHECK(std::abs(total-1)<.0001f);
    CHECK(std::isfinite(pose.lift)&&std::abs(pose.shift)<=5.001f);
}

static void landing(int hz,int who){
    Game g;
    const float dt=1.f/hz;
    LandingMotion motion;
    for(int mask=0;mask<10;++mask){
        g.round();
        Fighter& f=who?g.b:g.a;
        f.skill=.86f;f.hp=250;f.face={1,0,0};f.push=f.face.right();
        f.severed=mask%2;
        const int legs=mask/2;
        f.legLost=legs==1||legs==2;f.bothLegsLost=legs==2;
        f.ankle=legs>=3;f.rightFoot=legs==4;
        f.topple(.85f);
        bool braced=false,knee=false,planted=false,pulled=false;
        for(int tick=0;tick<4*hz;++tick){
            f.decay(dt);
            if(f.crawling())g.walk(f,f.face,dt);
            const auto body=BodyReaction::derive(f,tick*dt,0);
            const auto pose=motion.sample(body,0);
            checkSupports(pose,body);
            if(f.trauma.descending())CHECK(pose.load.stage==RecoveryStage::Off);
            if(!f.trauma.falling()&&!legs)CHECK(pose.load.stage==RecoveryStage::Off);
            if(legs&&f.grounded)CHECK(pose.load.stage==RecoveryStage::Crawl);
            if(f.severed)CHECK(!pose.side[0].reach&&!pose.load.side[0].palm);
            if(f.legLost)CHECK(!pose.side[0].knee&&!pose.load.side[0].sole);
            if(f.bothLegsLost)CHECK(!pose.side[1].knee&&!pose.load.side[1].sole);
            if(f.ankle)CHECK(!pose.side[f.rightFoot?1:0].ankle);
            braced|=pose.side[1].reach>.5f;
            knee|=pose.load.side[1].knee>.15f;
            planted|=pose.load.side[1].sole>.03f;
            pulled|=std::abs(body.pull)>.6f;
            // A second evaluation uses exactly the same contact sample.
            const auto partial=motion.sample(body,.75f);
            const auto captured=motion.sample(body,1);
            for(int i=0;i<2;++i){
                CHECK(pose.load.side[i].knee==partial.load.side[i].knee);
                CHECK(partial.side[i].reach==pose.side[i].reach*.25f);
                CHECK(!captured.side[i].reach);
            }
        }
        CHECK(braced&&knee==(legs!=2)&&planted==!legs&&pulled==bool(legs));
        CHECK(f.hp==250&&!f.trauma.falling()&&f.crawling()==bool(legs));
        if(!legs)continue;
        f.speed=0;
        auto stopped=BodyReaction::derive(f,5,0);
        CHECK(!stopped.pull);
        auto rest=motion.sample(stopped,0);
        if(f.severed)CHECK(rest.shift>0&&rest.side[1].reach>.95f);
        // A strike gets the sword hand. A raised shield gets the left hand.
        f.start(Slash,.3f,false);
        const float swing=f.swing;
        auto armed=motion.sample(BodyReaction::derive(f,5,0),0);
        CHECK(!armed.side[1].reach&&!armed.load.side[1].palm&&f.swing==swing);
        if(f.severed&&f.bothLegsLost)CHECK(armed.load.torso==1);
        f.interrupt();f.block=f.canBlock();
        auto guarding=motion.sample(BodyReaction::derive(f,5,0),0);
        CHECK(!guarding.side[0].reach&&!guarding.load.side[0].palm);
        CHECK(!guarding.side[1].reach); // the sword hand has just been released
        f.decay(dt);
        auto returning=motion.sample(BodyReaction::derive(f,5,0),0);
        CHECK(returning.side[1].reach>0&&returning.side[1].reach<1);
        f.block=false;
        for(int k=0;k<hz;++k){
            f.decay(dt);
            rest=motion.sample(BodyReaction::derive(f,6,0),0);
        }
        CHECK(rest.load.side[1].palm>0);
        // A disappearing support must be removed even without advancing time.
        f.severed=true;f.legLost=f.bothLegsLost=true;
        auto onlyArm=motion.sample(BodyReaction::derive(f,6,0),0);
        CHECK(!onlyArm.side[0].reach&&!onlyArm.load.side[0].palm);
        CHECK(!onlyArm.side[0].knee&&!onlyArm.side[1].knee);
        f.finish(Condition::Immediate);
        const auto dead=motion.sample(BodyReaction::derive(f,6,0),0);
        CHECK(dead.load.stage==RecoveryStage::Off&&!dead.side[1].reach);
    }
    g.round();
    const auto reset=motion.sample(BodyReaction::derive(who?g.b:g.a,0,0),0);
    CHECK(reset.load.stage==RecoveryStage::Off&&!reset.side[0].reach&&!reset.side[1].reach);
}

static void transfer(){
    Fighter f;
    LandingMotion motion;
    f.legLost=true;f.hop=1;f.severed=true;
    auto hop=motion.sample(BodyReaction::derive(f,0,0),0);
    CHECK(hop.load.stage==RecoveryStage::Hop&&hop.load.side[1].sole==1&&!hop.load.side[0].sole);
    f.mounted=true;
    CHECK(motion.sample(BodyReaction::derive(f,0,0),0).load.stage==RecoveryStage::Off);
    f=Fighter{};f.face={1,0,0};f.skill=.8f;
    for(int sign:{1,-1}){
        f.push=f.face.right()*float(sign);
        f.topple(.8f);
        f.decay(f.trauma.contact+.2f);
        auto pose=motion.sample(BodyReaction::derive(f,0,0),0);
        CHECK(pose.shift*sign>0);
        f.decay(3);
        CHECK(!f.trauma.falling());
    }
    f.topple(.8f);
    const auto newFall=motion.sample(BodyReaction::derive(f,0,0),0);
    CHECK(newFall.load.stage==RecoveryStage::Off&&!newFall.shift);
}

static void woundTrace(){
    Game g;
    ContactDrops stains;
    g.a.bleed=8;g.a.severed=true;
    g.b.bleed=5;g.b.legLost=true;g.b.hop=2;
    g.tick(1.f/60,0);
    const V right={2,3,1.23f},left={-1,1,.72f};
    const unsigned seed=g.rng.seed;
    stains.frame(g,right,left,1.f/60,0);
    CHECK(stains.cursor==2 && g.rng.seed==seed);
    int aligned=0;
    for(auto& d:g.dust)if(d.life>0 && d.type==1){
        CHECK(d.dripOwner==0);
        CHECK((d.p-right).len()<.001f||(d.p-left).len()<.001f);
        ++aligned;
    }
    CHECK(aligned==2);
    stains.frame(g,{}, {},.6f,0);
    CHECK(stains.cursor==2&&stains.marks[0].age>0);
    Mesh visuals;
    stains.draw(visuals,g);
    CHECK(visuals.size>54);
    for(int i=0;i<visuals.size;++i)CHECK(std::isfinite(visuals.data[i].p.len()));
    g.climate.rain=1;
    stains.frame(g,{}, {},3.1f,0);
    CHECK(stains.marks[0].life==0);
    g.round();
    stains.frame(g,{}, {},.01f,0);
    CHECK(stains.cursor==0);
}

int main(){
    woundTrace();transfer();
    for(int hz:{30,60,120})for(int i:{0,1}){reactions(hz,i);landing(hz,i);}
    std::puts("60 landing/crawl cases at 30/60/120 Hz: limb loss, occupied hands, capture weights and reset passed");
    std::puts("Both fighters: mirrored hit, bracing, cold, hop/second leg, breathing, collapse, stop and restart passed");
}
