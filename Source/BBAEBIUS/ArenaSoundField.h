#pragma once
#include "Cavea.h"
#include "CombatBreath.h"
#include "CrowdAcoustics.h"
#include "CrowdWave.h"
#include "ThunderCue.h"

namespace Sand {
// A single listener on the game's audio path. All positions are in metres.
// The procedural crowd source runs at 24 kHz, before the Foley bank converts
// the bed to 48 kHz. The bank, horn, score and close hits do not enter this bus.
struct ArenaSoundField {
    static constexpr int Rate=24000;
    static constexpr int Size=32768; // 468 m including the rear-wall image.
    struct Stereo {float l=0,r=0;};
    struct Path {
        int delay=0;
        float l=0,r=0,alpha=0,history=0;
    };
    static constexpr int Cells=CrowdWave::Sectors*CrowdWave::Tiers;
    static_assert(Cells==CrowdAcoustics::Zones&&Sectors==CrowdWave::Sectors);
    struct ZonePath {Path direct,echo;};
    CrowdAcoustics room;
    ZonePath routes[Cells]{};
    int sources[Cells]{},count=0,cursor=0;
    Stereo returns[Size]{};
    ThunderCue storm;
    unsigned strike=0,bout=0;
    struct Rumble {
        int wait=0,remaining=0;
        float strength=0;
        void set(const ThunderCue::Event& event,double start){
            wait=int(fmax(0.,event.when-start)*Rate+.5);
            remaining=int(event.duration*Rate+.5f);
            strength=event.gain*.64f/remaining;
        }
        float next(){
            if(wait>0){--wait;return 0;}
            return remaining>0?strength*remaining--:0;
        }
    } direct,echo;
    CombatBreath lungs[2];
    CombatBreath::Pose breaths[2]{};
    int slot=-1;
    float bolt=0;
    V lastEar{};
    bool live=false;

    void map(const CrowdWave& wave,CrowdAcoustics::Listener listener,float dt){
        // Same rows, five tier boundaries and outside wall as Gallery.inl.
        constexpr int band[]={0,0,1,2,2},row[]={1,7,6,3,11};
        CrowdAcoustics::Zone zones[Cells]{};
        for(int sector=0;sector<Sectors;++sector){
            const V radial=dir((sector+.5f)*Tau/Sectors);
            for(int tier=0;tier<CrowdWave::Tiers;++tier){
                const auto levels=wave.at(sector,tier).level;
                const float weight=fmaxf(levels[CrowdWave::Cheer],levels[CrowdWave::Boo]);
                const int index=sector*CrowdWave::Tiers+tier;
                if(weight<=.0001f){routes[index]={};continue;}
                const auto& bank=Cavea[band[tier]];
                zones[index]={radial*float(.01*bank.distance(row[tier])),
                    float(.01*bank.height(row[tier])+1.45),weight,0,1};
            }
        }
        const auto mix=room.evaluate(zones,Cells,listener,dt,Cells,Rate,float(BackWall*.01));
        count=int(mix.count);
        auto tune=[](Path& path,const CrowdAcoustics::Tap& tap){
            path.delay=int(cap(tap.seconds*Rate+.5f,1,Size-1));
            path.l=tap.left;path.r=tap.right;path.alpha=tap.alpha;
        };
        for(int k=0;k<count;++k){
            const auto& voice=mix.voices[k];
            auto& route=routes[voice.zone];
            sources[k]=int(voice.zone);
            tune(route.direct,voice.direct);
            tune(route.echo,voice.reflection);
        }
    }
    Stereo propagate(float sample){
        // Write into future stereo slots so the last syllable reaches the
        // listener even when its seat has stopped emitting in the meantime.
        auto send=[&](Path& path){
            path.history+=path.alpha*(sample-path.history);
            auto& at=returns[(cursor+path.delay)&(Size-1)];
            at.l+=path.history*path.l;at.r+=path.history*path.r;
        };
        for(int k=0;k<count;++k){
            auto& route=routes[sources[k]];
            send(route.direct);send(route.echo);
        }
        const auto out=returns[cursor];
        returns[cursor]={};cursor=(cursor+1)&(Size-1);
        return out;
    }
    void clear(V ear){
        room.reset();
        for(auto& p:routes)p={};
        for(auto& pair:returns)pair={};
        count=cursor=0;
        storm.reset(ear);direct=echo={};bolt=0;
        for(auto& lung:lungs)lung.reset();
        for(auto& pose:breaths)pose={};
        slot=-1;lastEar=ear;
    }
    void listen(const Game& g,const CrowdWave& wave,float dt,V ear,V facing,bool outsidePlay){
        if(outsidePlay){
            if(live)clear(ear);
            live=false;return;
        }
        if(!(dt>0)||!std::isfinite(dt))return;
        const bool cameraCut=live&&bout==g.boutId&&(ear-lastEar).len()>20.f;
        if(!live||bout!=g.boutId||cameraCut){
            // A hard camera cut discards stale room tails. A flash already
            // seen in this bout cannot become a new strike at the next ear.
            const float seen=cameraCut?bolt:0;
            clear(ear);bout=g.boutId;bolt=seen;
        }
        live=true;lastEar=ear;
        map(wave,{ear,facing.unit(),Up},dt);
        // freshBolt is cleared inside Game::update. The rising edge of the
        // same 370 ms flash survives all the simulation substeps of a frame.
        const double start=storm.time();
        if(g.climate.bolt>bolt)storm.schedule(++strike,g.climate.impact,start);
        bolt=g.climate.bolt;
        const auto events=storm.step(dt,ear,false,true);
        for(std::size_t k=0;k<events.count;++k){
            const auto& e=events.events[k];
            if(e.kind==ThunderCue::Kind::Thunder)direct.set(e,start);
            if(e.kind==ThunderCue::Kind::Echo)echo.set(e,start);
            // Terraces owns the spectator reaction. Do not emit another wave.
        }
        if(slot!=g.b.slot){lungs[1].reset();slot=g.b.slot;}
        for(int i=0;i<2;++i){
            const auto& f=i?g.b:g.a;
            const bool hit=(g.contacts&~g.blocks&(1<<i))!=0;
            breaths[i]=lungs[i].step(f,dt,g.engage,hit);
        }
    }
    float thunder(){return direct.next()+echo.next();}
};
} // namespace Sand
