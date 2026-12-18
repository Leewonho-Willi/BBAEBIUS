#include "../Source/BBAEBIUS/Terraces.h"
#include "../Source/BBAEBIUS/ContactDrops.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <initializer_list>

#define CHECK(c) do { if(!(c)){std::fprintf(stderr,"%d: %s\n",__LINE__,#c);std::abort();} } while(false)
using namespace Sand;

static Game closePair(){
    Game g;g.a.p={-.72f,0,0};g.b.p={.72f,0,0};
    g.a.face={1,0,0};g.b.face={-1,0,0};
    g.think=99;
    return g;
}
static void touch(Game& g,bool player,int action,int zone,float force){
    auto& attacker=player?g.a:g.b;
    auto& defender=player?g.b:g.a;
    attacker.target=zone;attacker.start(action,force,!player);
    attacker.swing=.385f;
    g.strike(attacker,defender,.01f);
}
static int particles(const Game& g,int kind){
    int n=0;for(const auto& p:g.dust)if(p.type==kind&&p.life>0)++n;
    return n;
}
static void contactMatrix(){
    for(bool player:{false,true})for(int move:{Slash,Thrust,Swing,Smash,Bash,Trip,Net}){
        for(int zone:{Chest,Arm,Leg,Head}){
            int previous=0;
            for(float force:{.1f,.5f,1.f}){
                Game g=closePair(),shielded=g,armored=g;
                (player?shielded.b:shielded.a).block=true;
                (player?armored.b:armored.a).armor=.57f;
                touch(g,player,move,zone,force);touch(shielded,player,move,zone,force);
                touch(armored,player,move,zone,force);
                const auto& v=player?g.b:g.a;
                const int drops=particles(g,1);
                CHECK(g.lastContact.drops==drops&&g.lastContact.zone==zone);
                CHECK(drops>=previous&&particles(armored,1)<=drops);
                CHECK((drops>0)==(move==Slash||move==Thrust));
                CHECK(particles(shielded,1)==0&&particles(shielded,2)>0);
                CHECK(!shielded.hurtHero&&!shielded.hurtRival);
                CHECK(g.hurtHero==unsigned(!player)&&g.hurtRival==unsigned(player));
                if(move==Net)CHECK(v.root>0&&v.hp==v.maxHp);
                for(auto& p:g.dust)if(p.life>0&&p.type==1){
                    CHECK(p.hitZone==zone&&p.hitOwner==(player?2:1));
                    CHECK(p.size>0&&p.size<.022f&&std::isfinite(p.v.len()));
                }
                CHECK(g.rng.seed==shielded.rng.seed);
                previous=drops;
            }
        }
    }
    std::printf("Full charge drops chest/arm/leg/head");
    for(int zone:{Chest,Arm,Leg,Head}){
        Game g=closePair();touch(g,true,Slash,zone,1);
        std::printf(" %d",particles(g,1));
    }
    std::puts("");
}
static void audience(int hz){
    const float dt=1.f/hz;
    Game g=closePair();Spectacle s;
    touch(g,false,Slash,Arm,.21f);s.step(g,dt,false);
    CHECK(s.boo>.8f&&s.cheer==0);
    // The player's flash still lingers when the opponent is hit.
    touch(g,true,Slash,Chest,.27f);s.step(g,dt,false);
    CHECK(g.a.flash>0&&s.cheer>.7f&&s.boo<.35f);
    g.a.block=true;g.a.parry=.1f;touch(g,false,Thrust,Chest,.3f);
    s.step(g,dt,false);CHECK(s.cheer==1&&s.thrown==23);
    g.sounds=Clash;for(int n=0;n<5;++n)s.step(g,dt,false);
    CHECK(s.thrown==23);
    g.phase=Champion;
    for(int n=0;n<5;++n){g.wait=dt*n;s.step(g,dt,false);}
    CHECK(s.thrown==99&&s.cheer>.9f);
    g.phase=Reward;s.step(g,dt,false);CHECK(s.thrown==99);
    g.round();s.step(g,dt,false);CHECK(!s.thrown&&!s.cheer&&!s.boo);
    g.sounds=0;for(int i=0;i<hz*7+2;++i)s.step(g,dt,false);
    CHECK(s.boo>.95f);
    g.phase=Defeat;s.step(g,dt,false);CHECK(s.boo==1&&s.cheer==0&&!s.thrown);
    s.step(g,dt,true);CHECK(s.boo==0);
}
static float brake(int sky,int hz){
    Game g;g.field=true;g.climate.forced=sky;g.round();
    g.a.p={-50,0,0};g.b.p={50,0,0};g.yaw=0;g.think=99;
    auto& c=g.climate;c.thunder=99;c.next=99;
    for(int i=0;i<hz*7;i++)g.tick(1.f/hz,0);
    CHECK((c.water>.98f)==(sky==Climate::Storm));
    CHECK((c.ice>.98f)==(sky==Climate::Winter));
    for(int i=0;i<hz*2;i++)g.tick(1.f/hz,Forward);
    const float moved=g.a.p.x,start=g.a.speed;
    for(int i=0;i<hz*2;i++)g.tick(1.f/hz,0);
    float stop=g.a.p.x-moved;
    CHECK(g.a.speed<.01f&&stop>.2f&&start>5);
    c.sky=c.forced=Climate::Clear;
    c.update(.05f,g.a,g.b);
    if(sky!=Climate::Clear)CHECK(c.water+c.ice>.9f);
    for(int i=0;i<70*hz;i++)c.update(1.f/hz,g.a,g.b);
    CHECK(c.water==0&&c.ice==0&&c.snow==0&&c.rain==0);
    std::printf("hz=%d sky=%d speed=%.2f m/s stopping=%.3f m\n",hz,sky,start,stop);
    return stop;
}
static void ground(int hz){
    const float dry=brake(Climate::Clear,hz),wet=brake(Climate::Storm,hz),ice=brake(Climate::Winter,hz);
    CHECK(wet>dry&&ice>wet);
    Game g=closePair();g.field=true;g.climate.water=g.climate.ice=1;
    g.a.p.x=-10;g.b.p.x=10;
    g.tick(1.f/hz,Forward);
    CHECK(g.climate.traction()>0&&g.a.p.x>-10&&g.b.p.x<10);
    g=closePair();g.field=true;g.climate.flash(g.a,g.b,{});
    CHECK(g.a.hp==g.a.maxHp-39&&g.b.hp==g.b.maxHp-39&&g.a.knock&&g.b.knock);
    g.tick(1.f/hz,0);g.tick(1.f/hz,0);
    CHECK(g.hurtHero==1&&g.hurtRival==1);
    g.climate.flash(g.a,g.b,{20,20,0});g.tick(1.f/hz,0);
    CHECK(g.hurtHero==1&&g.hurtRival==1);
}
static void damage(int hz,bool player){
    const float dt=1.f/hz;
    Game g=closePair();auto& v=player?g.b:g.a;
    v.injury[Arm]=.9f;touch(g,player,Slash,Arm,1);
    CHECK(v.severed&&!v.canBlock()&&v.bleed==8&&g.lastContact.separated);
    CHECK(particles(g,1)==27);
    auto& shield=g.shieldFor(v);
    CHECK(shield.active);
    const V origin=shield.p;g.detach(v,{});CHECK((origin-shield.p).len()<.001f);
    float health=v.hp;
    g.a.p={-8,0,0};g.b.p={8,0,0};g.think=99;
    ContactDrops marks;
    for(int n=0;n<hz*2;++n){
        g.tick(dt,Guard);marks.frame(g,g.a.p+Up*1.4f,g.b.p+Up*1.4f,dt,0);
        CHECK(!v.block&&shield.p.z>=shield.floor-.001f);
    }
    CHECK(marks.cursor==17&&v.warmth<86&&fabsf(v.hp-health+16)<.01f);
    CHECK(fabsf(shield.p.z-shield.floor)<.001f&&shield.v.len()<.03f);
    g=closePair();v.injury[Leg]=1;v.skill=.92f;touch(g,player,Slash,Leg,1);
    CHECK(v.legLost&&v.hop>0&&!v.prone());
    g.tick(dt,Dodge);CHECK(v.dodge==0);
    for(int i=0;i<hz*4;++i)g.tick(dt,0);
    CHECK(v.prone()&&!v.hop&&v.crawling());
    g=closePair();touch(g,player,Thrust,Chest,1);CHECK(v.lung>0);
    const float breath=v.breath;
    for(int i=0;i<hz;++i)v.decay(dt);
    CHECK(v.breath<breath-8);
    for(int i=0;i<hz*13;++i)v.decay(dt);
    CHECK(!v.hp&&!v.freeToAct());
    g=closePair();v.injury[Head]=1.6f;touch(g,player,Slash,Head,1);
    CHECK(!v.hp&&v.headLost&&!v.swing&&!v.block&&!v.freeToAct());
    float other=(player?g.a:g.b).hp;
    g.tick(dt,Light|Guard);CHECK((player?g.a:g.b).hp==other);
}

static void connectedWounds(){
    Game g;g.field=true;g.selectSeries(Series::Story);g.level=7;g.round();
    auto& actor=g.lanes[2].rival;
    const int slot=actor.slot;
    actor.legLost=actor.bothLegsLost=actor.severed=true;
    actor.bleed=8;actor.drip=0;
    const float before=actor.hp;
    g.dripFrom(actor,1.f/60);g.dripFrom(actor,1.f/60);
    CHECK(g.count==3&&actor.hp==before);
    g.swapFocus(g.lanes[2]);
    CHECK(g.b.slot==slot&&g.b.severed);
    ContactDrops marks;
    int arm=0,left=0,right=0;
    marks.align(g,1.f/60,0,[&](const Fighter& f,int zone,bool r){
        CHECK(&f==&g.b&&f.slot==slot);
        if(zone==Arm)++arm;
        if(zone==Leg&&r)++right;
        if(zone==Leg&&!r)++left;
        return V{float(slot),r?2.f:1.f,zone==Leg?.64f:1.21f};
    });
    CHECK(arm==1&&left==1&&right==1&&marks.cursor==3);
    for(int i=0;i<3;++i)CHECK(!g.dust[i].dripOwner&&g.dust[i].p.x==slot);
    CHECK(g.dust[0].p.z>g.dust[1].p.z&&g.dust[2].p.y!=g.dust[1].p.y);
    g.b.hp=0;g.dripFrom(g.b,1);CHECK(g.count==3);
}

int main(){
    std::setbuf(stdout,nullptr);
    contactMatrix();connectedWounds();
    for(int hz:{30,60,120}){
        ground(hz);audience(hz);damage(hz,true);damage(hz,false);
    }
    std::puts("Technical: 168 paired impact cases plus armor, blocks, traction, crowd, breathing, drops and control passed.");
}
