#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include "../Source/BBAEBIUS/HorsePresentation.h"
#include "../Source/BBAEBIUS/ReinMotion.h"
#include "../Source/BBAEBIUS/MountedContact.h"
#include "../Source/BBAEBIUS/Terraces.h"
#include "../Source/BBAEBIUS/Saddle.h"

namespace {
using namespace Sand;
using Rig=HorsePresentation;

void gait(int hz){
    Rig rig;
    Climate sky;
    const float dt=1.f/hz;
    constexpr float speeds[]={0,2,6,10,16.27f,0};
    constexpr int clips[]={0,1,2,3,3,0};
    constexpr float duration[]={4,1.10f,.72f,.50f};
    for(int i=0;i<6;++i){
        for(int step=0;step<hz;++step){
            rig.advance(sky,{1,0,0},speeds[i],dt);
            const int action=rig.clip(true,0);
            assert(action==clips[i]);
            const auto phase=rig.sample(action,dt,duration[action]);
            assert(phase>=0&&phase<1);
            if(action)assert(fabsf(remainderf(phase-float(rig.stride.state().cycle),1))<.00001f);
        }
    }
    assert(rig.clip(false,.2f)==4&&rig.clip(true,.2f)==5);
    const auto was=rig.phase;
    rig.advance(sky,{1,0,0},15.f,0);
    assert(rig.sample(0,0,4)==was&&rig.clip(true,0)==0);
    rig.reset();
    assert(rig.phase==0&&rig.stride.state().cycle==0);
}

void coat(int hz){
    Rig rig;
    Climate sky;
    const float dt=1.f/hz;
    sky.sky=Climate::Storm;sky.rain=1;
    for(int i=0;i<hz*4;++i)rig.advance(sky,{1,0,0},12.f,dt);
    const auto soaked=rig.weather.state();
    assert(soaked.tip.wet>soaked.root.wet&&soaked.tail.wet>.6f&&soaked.tip.sag>.4f);
    assert(soaked.tip.trail>0&&soaked.tip.sway>0);
    for(float side:{-1.f,1.f}){
        assert(Rig::crest(soaked,0,.44f,side,17,4).offset.len()==0);
        const auto end=Rig::crest(soaked,1,.44f,side,17,4);
        assert(end.offset.z<-17&&end.wet==soaked.tip.wet);
    }
    sky.sky=Climate::Winter;sky.rain=0;sky.snow=1;
    rig.advance(sky,{0,1,0},4,0);
    assert(rig.weather.state().tip.wet==soaked.tip.wet);
    for(int i=0;i<hz*5;++i)rig.advance(sky,{0,1,0},0,dt);
    const auto snow=rig.weather.state();
    assert(snow.tail.powder>.5f&&snow.tip.sway<0);
    sky.sky=Climate::Clear;sky.snow=0;
    for(int i=0;i<hz*12;++i)rig.advance(sky,{1,0,0},0,dt);
    assert(rig.weather.state().tip.powder<.01f);
    assert(rig.weather.state().tail.wet<soaked.tail.wet);
    rig.reset();
    assert(rig.weather.state().tail.wet==0&&rig.weather.state().tip.powder==0);
}

void tack(int hz){
    // Chest and Head transforms sampled from the source Idle and Gallop takes.
    Rig rig;
    const float slack=rig.allowance(Rig::pommel(true),Rig::bit(true),Rig::pommel(false),Rig::bit(false),
        {.5346f,0,1.323742f},{.92664f,0,1.842142f},0);
    assert(slack==1);
    for(float yaw:{0.f,.91f,-3.13f}){
        auto at=[&](V p){return dir(yaw)*p.x+dir(yaw).right()*p.y+Up*p.z;};
        const float bound=rig.allowance(at({.173473f,-.03645f,1.729174f}),at({1.53282f,-.06788f,1.306181f}),
            at({.173473f,.03645f,1.729174f}),at({1.53282f,.06788f,1.306181f}),
            at({.533905f,0,1.200423f}),at({1.012859f,0,1.641284f}),yaw);
        assert(bound>=.63f&&bound<.95f);
        ReinMotion loaded,baseline;
        for(int i=0;i<hz;++i){
            loaded.update(1.f/hz,2,1,9,true,bound);
            baseline.update(1.f/hz,2,1,9,true);
        }
        assert(fabsf(loaded.amount-bound*baseline.amount)<.0001f);
        assert(loaded.amount>0&&loaded.amount<baseline.amount);
        for(int i=0;i<hz;++i)loaded.update(1.f/hz,2,1,9,false,bound);
        assert(loaded.amount<.001f);
    }
    assert(rig.allowance({},{},{},{},{},{},0)==1);
}

// O2 operates on a continuous wall, without the 172 individual posts. Check
// whether it would change any *legal* positions before adding a second clamp.
void wallEnvelope(){
    Game game;
    game.field=game.playerView=true;
    game.series=Series::Story;game.level=7;game.round();
    assert(game.horseUnlocked());
    const MountClearance::Wall wall{};
    const MountClearance::Mount horse{};
    const MountClearance bounds(wall);
    const float reach=horse.headOffset+horse.headRadius;
    assert(game.radius()+reach<fminf(wall.x,wall.y));
    const float dt=1.f/24;
    for(int step=0;step<48;++step){
        const float yaw=Tau*float(step)/48;
        const V radial=dir(yaw);
        const V delta=radial*(Game::Gallop*dt);
        const V edge=radial*game.radius();
        for(float turn:{0.f,-.23f,.23f}){
            const auto inBounds=bounds.sweep({edge-delta,yaw-turn},delta,turn,dt,horse);
            assert(inBounds.part==MountClearance::Part::None);
            assert((inBounds.displacement-delta).len()<.00001f);
        }
        const auto beyond=bounds.sweep({edge,yaw},radial*2,0,.2f,horse);
        assert(beyond.part==MountClearance::Part::Head&&beyond.fraction>0&&beyond.fraction<1);
    }
}

Game fieldGame(const V* posts,Series series,int level){
    Game g;
    g.field=true;g.playerView=true;g.posts=posts;g.mountedContact=&resolveMounted;
    g.climate.forced=Climate::Clear;
    g.selectSeries(series);
    g.level=level;g.round();
    assert(g.a.mounted&&g.horseUnlocked());
    return g;
}

void clearOf(V center,V forward,V obstacle,float radius,bool ridden){
    V offset=obstacle-center;
    offset.z=0;
    for(const auto& part:Mounted::parts){
        if(!ridden&&part.start==part.end)continue;
        const float along=cap(dot(forward,offset),part.start,part.end);
        assert((offset-forward*along).len()>=part.radius+radius-.0005f);
    }
}

void venue(const V* posts,Series series,int level){
    Game g=fieldGame(posts,series,level);
    auto& horse=g.a;
    for(int i=0;i<Game::PoleCount;++i){
        V post=posts[i];
        assert(post.z>2);
        post.z=0;
        const V radial=post.unit();
        // The previous circular test leaves the post inside the horse's neck.
        horse.face=radial;
        horse.p=post-radial*Mounted::horse.headOffset;
        const V blind=horse.p;
        g.limitGround(horse);
        assert((horse.p-blind).len()==0);
        g.limitArena(horse);
        clearOf(horse.p,horse.face,post,Mounted::pole,true);
        for(float turn:{0.f,.25f*Tau,.5f*Tau,.75f*Tau}){
            horse.face=dir(atan2f(radial.y,radial.x)+turn);
            horse.p=post-radial*(Mounted::nose+1);
            // The game's maximum movement substep, towards each real standard.
            for(int step=0;step<18;++step){
                horse.p=horse.p+radial*(Game::Gallop/90);
                g.limitArena(horse);
                clearOf(horse.p,horse.face,post,Mounted::pole,true);
            }
            assert(dot(post-horse.p,radial)>0);
        }
    }
    g.posts=nullptr;
    for(int i=0;i<4;++i){
        const V centerline=dir(Tau*i*.25f);
        horse.face=centerline;horse.p=centerline*g.radius();
        g.limitArena(horse);
        assert((horse.p-centerline*g.radius()).len()<.0001f);
        horse.p=horse.p+centerline.right()*.58f;
        g.limitArena(horse);
        assert(horse.p.len()+Mounted::nose<=ArenaStory::ForumArt::GatePlane-Mounted::portal().iron+.0001f);
        const V wall=dir(Tau*(i+.5f)*.25f);
        for(float front:{-1.f,1.f}){
            horse.face=wall*front;horse.p=wall*g.radius();
            g.limitArena(horse);
            const float reach=front>0?Mounted::nose:Mounted::rear;
            assert(horse.p.len()+reach<=ArenaStory::ForumArt::CameraEdge+.0001f);
        }
    }
}

void turnAtWall(const V* posts){
    Game g=fieldGame(posts,Series::Infinite,20);
    constexpr float dt=1.f/90;
    for(int i=0;i<Game::PoleCount;++i){
        V post=posts[i];post.z=0;
        const V radial=post.unit();
        const float angle=atan2f(radial.y,radial.x);
        // From both the arena and wall sides, turn a full circle. A narrow
        // gap can reject a turn, but must never swap sides of a post at once.
        for(float walk:{-1.f,1.f})for(float drift:{-.9f,-.3f,0.f,.3f,.9f}){
            g.rimPose={};g.time=0;
            g.a.p=post+radial*(walk*1.1f)+radial.right()*drift;
            for(int step=0;step<185;++step){
                g.time+=dt;
                g.a.face=dir(angle+step*.035f);
                const V before=g.a.p;
                g.limitArena(g.a);
                clearOf(g.a.p,g.a.face,post,Mounted::pole,true);
                if(step>0)assert((g.a.p-before).len()<=Game::Gallop*dt+.0011f);
                assert(g.a.p.len()<=g.radius()+.0001f);
                for(const auto& part:Mounted::parts)for(float end:{part.start,part.end}){
                    const V point=g.a.p+g.a.face*end;
                    assert(point.len()+part.radius<=ArenaStory::ForumArt::CameraEdge+.0001f);
                }
            }
        }
    }
}

void traffic(const V* posts){
    Game g=fieldGame(posts,Series::Story,7);
    assert(g.card.teams()&&g.standing(true)==5&&g.standing(false)==5);
    assert(g.b.school==School::Retiarius&&g.b.rank==3);
    int heavy=0,hunters=0;
    for(auto& pair:g.lanes){
        assert(pair.ally.rank==2&&pair.rival.rank==3);
        heavy+=pair.rival.school==School::Murmillo;
        hunters+=pair.rival.school==School::Secutor;
    }
    assert(heavy==2&&hunters==2);
    g.a.p={};g.a.face={1,0};
    g.b.p={1.68f,0};
    const float gap=g.distance(),reach=g.a.reach();
    g.limitArena(g.a);g.limitArena(g.b);
    assert(fabsf(g.distance()-gap)<.00001f&&fabsf(g.a.reach()-reach)<.00001f);
    for(auto& pair:g.lanes){
        for(Fighter* walker:{&pair.ally,&pair.rival}){
            const V saved=walker->p;
            const float hp=walker->hp;
            walker->p={.12f,.10f};
            g.limitArena(*walker);
            clearOf(g.a.p,g.a.face,walker->p,Mounted::walker,true);
            assert(walker->hp==hp&&fabsf(g.distance()-gap)<.00001f);
            walker->p={1.78f,0};
            g.limitArena(g.a);
            clearOf(g.a.p,g.a.face,walker->p,Mounted::walker,true);
            assert(walker->hp==hp&&fabsf(g.a.reach()-reach)<.00001f);
            g.a.p={};walker->p=saved;
        }
    }
    g.parkedHorse=true;g.a.mounted=false;g.parked={};g.horseYaw=0;
    for(Fighter* walker:{&g.a,&g.b,&g.lanes[0].ally,&g.lanes[1].rival}){
        walker->p={.16f,0};
        g.limitArena(*walker);
        clearOf(g.parked,dir(g.horseYaw),walker->p,Mounted::walker,false);
    }
    g.level=8;g.round();
    assert(g.card.bridge()&&!g.horseUnlocked()&&!g.a.mounted&&!g.parkedHorse);
    g.a.p={45,-48};g.limitArena(g.a);
    assert(g.a.p.x==DeckX&&g.a.p.y==-DeckY&&g.a.p.z==DeckZ);
}

void race(const V* posts,int hz,Series series,int level){
    Game g=fieldGame(posts,series,level);
    g.yaw=g.horseYaw=0;g.a.p={-g.radius(),0};g.a.face={1,0};
    g.b.p={-57,68};g.b.root=g.think=99;
    for(auto& lane:g.lanes)lane.ally.root=lane.rival.root=99;
    int frames=0;
    while(g.a.p.x<g.radius()-.01f&&frames<20*hz){
        g.tick(1.f/hz,Forward);
        ++frames;
    }
    assert(fabsf(float(frames)/hz-15)<.065f);
    g.tick(1.f/hz,Ride);
    assert(!g.a.mounted&&g.parkedHorse);
    for(int i=0;i<hz;++i)g.tick(1.f/hz,0);
    g.tick(1.f/hz,Ride);
    assert(g.a.mounted&&!g.parkedHorse);
}

void mountedOnly(int hz,Series series,int level){
    Game active;
    active.field=active.playerView=true;active.series=series;
    active.level=level;active.round();
    assert(active.horseUnlocked()&&active.a.mounted);
    Rig rig;
    Saddle saddle;
    Game baseline=active;
    active.mountedContact=&resolveMounted;
    const float dt=1.f/hz;
    for(int i=0;i<2*hz;++i){
        const int keys=i==hz?Ride:i<hz?Forward:0;
        active.tick(dt,keys);baseline.tick(dt,keys);
        const auto& f=active.a;
        rig.advance(active.climate,f.face,f.mounted?f.speed:0,dt);
        const int action=rig.clip(f.mounted,f.recoil);
        const float sample=rig.sample(action,dt,.5f);
        saddle.step(active,dt,sample);
        if(f.mounted)assert(saddle.drive.phase==sample);
        else assert(!saddle.drive.mounted&&action==4);
        assert((f.p-baseline.a.p).len()==0&&f.hp==baseline.a.hp&&active.b.hp==baseline.b.hp);
        assert(f.mounted==baseline.a.mounted&&active.phase==baseline.phase);
    }
    assert(!active.a.mounted);
    active.series=Series::Story;active.level=8;active.round();
    assert(active.card.bridge()&&!active.horseUnlocked()&&!active.a.mounted);
}
}
int main(){
    wallEnvelope();
    Mesh props;
    V posts[Game::PoleCount]{};
    battlefield(props,posts);
    venue(posts,Series::Story,7);venue(posts,Series::Infinite,20);
    turnAtWall(posts);traffic(posts);
    for(int hz:{24,30,60,120,144}){
        gait(hz);coat(hz);tack(hz);
        race(posts,hz,Series::Story,7);race(posts,hz,Series::Infinite,20);
        mountedOnly(hz,Series::Classic,4);
        mountedOnly(hz,Series::Story,7);
        mountedOnly(hz,Series::Infinite,15);
    }
    puts("Mounted clips, weather, tack tension, stirrups, dismount, 172 poles, doors, 5v5, 240 m and game isolation OK (24-144 Hz).");
}
