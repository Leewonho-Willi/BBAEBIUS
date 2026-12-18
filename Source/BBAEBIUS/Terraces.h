#pragma once
#include "Scene.h"
#include "Audience.h"
#include "FlowerFlight.h"
#include "RoseGarland.h"
namespace Sand {
struct Spectacle {
    using Reach=CrowdWave::Reach;
    using Seats=AudienceSeats;
    CrowdWave wave;
    // The podium crown is at 3.14 m. Throws originate at the rail. A distant
    // duel redirects flowers to the arena apron instead of spawning overhead.
    FlowerFlight flowers{FlowerFlight::Wall{Game::FieldRadius,3.14f}};
    struct Stem {unsigned dye=0;bool wreath=false;V hand{};};
    Stem stems[FlowerFlight::Capacity]{};
    // Immediate event meters remain available to the combat diagnostics.
    // Audio reads the delayed, weather-attenuated means of all 110 cells.
    float cheer=0,boo=0,waveCheer=0,waveBoo=0;
    float previous=0,since=0,storm=0,frameDt=0,credit=.5f;
    // The instant event budget and the number actually in flight differ. The
    // latter is bounded by the 96 slots, including flowers at rest on the sand.
    int thrown=0,launched=0,activeFlowers=0;
    unsigned bout=0,playerHits=0,rivalHits=0,parries=0;
    static constexpr int MaxFlowers=int(FlowerFlight::Capacity);
    bool decided=false,clash=false;
    int level=0;
    V observer{};

    static int sector(V point){return Seats::sector(atan2f(point.y,point.x));}
    // D2 is the only owner of applause, including the two development tour
    // cues. A held parry or the transition from Champion to Reward cannot
    // emit another copy of the same throw.
    void applaud(V target,Reach reach){
        const int start=sector(target);
        wave.emit(CrowdWave::Cheer,start,0,reach);
        if(!wave.emit(CrowdWave::Flowers,start,0,reach))return;
        cheer=1;boo=0;since=0;
        thrown+=reach==Reach::Whole?76:23;
    }
    void launch(int zone,int tier,int requested,V target,V wind){
        // The wave reaches all five tiers. Release its bouquets from real rail
        // positions in that same sector, never from thin air over the duel.
        int seats[(Seats::Front+Sectors-1)/Sectors],available=0;
        const int begin=(zone*Seats::Front+Sectors-1)/Sectors;
        const int end=((zone+1)*Seats::Front+Sectors-1)/Sectors;
        for(int seat=begin;seat<end;++seat)if(Seats::open(seat))seats[available++]=seat;
        const int count=requested<available?requested:available;
        for(int i=0;i<count&&launched<thrown;++i){
            const int index=seats[((2*i+1)*available/(2*count)+7*tier)%available];
            const V out=dir(Seats::angle(index));
            const V hand=out*(Seats::Rail-.31f)+Up*(Seats::Floor+1.46f+.08f*(index%4));
            const unsigned seed=bout*3411u+unsigned(index)+unsigned(thrown)*1031u+unsigned(launched);
            const V aim=target.len()>105&&(target-hand).len()>21?out*115.f:target;
            const int slot=flowers.cast(hand,aim,wind,seed);
            if(slot<0)break;
            stems[slot]={seed%5u,decided&&launched%16==0,hand};
            ++launched;
        }
    }
    void step(const Game& g,float dt,bool title){
        if(title||bout!=g.boutId||g.roundTime<previous||level!=g.level||(decided&&g.phase==Fight)){
            wave.reset();flowers.reset();
            boo=cheer=waveBoo=waveCheer=previous=since=storm=0;
            thrown=launched=activeFlowers=0;credit=.5f;
            playerHits=rivalHits=parries=0;
            decided=clash=false;bout=g.boutId;level=g.level;
        }
        frameDt=title||!std::isfinite(dt)?0:cap(dt,0,.1f);
        if(!frameDt)return;
        dt=frameDt;
        observer=g.a.p;
        previous=g.roundTime;
        cheer=fmaxf(0,cheer-dt*.51f);boo=fmaxf(0,boo-dt*.44f);
        if(g.climate.bolt>storm)wave.emit(CrowdWave::Rise,sector(g.climate.impact),0,Reach::Local);
        storm=g.climate.bolt;
        const V middle=mix(g.a.p,g.b.p,.5f);
        if(g.phase==Fight){
            since=g.distance()<7&&(!g.playerView||g.roundTime>0)?since+dt:0;
            // Round-local contacts are authoritative. The older Hit/flash
            // heuristic can mistake an earlier flash for the new victim.
            // Team fighters may swap slots or move before rendering. Read
            // each new contact exactly once at its original location; D2
            // handles overlapping pulses and suppression in adjacent seats.
            auto react=[&](bool friendly,unsigned before,unsigned total,float strength){
                const unsigned fresh=total-before;
                const unsigned available=fresh<Game::ImpactHistory?fresh:Game::ImpactHistory;
                for(unsigned n=available;n>0;--n){
                    const auto hit=g.impactPoint(friendly,total-n+1);
                    const int start=sector(hit.point);
                    if(hit.strength>.46f)wave.emit(CrowdWave::Rise,start,0,Reach::Local,.83f);
                    wave.emit(friendly?CrowdWave::Boo:CrowdWave::Cheer,start,0,Reach::Local,strength);
                }
            };
            if(playerHits!=g.hurtHero){
                boo=fmaxf(boo,.84f);cheer*=.34f;since=0;
                react(true,playerHits,g.hurtHero,boo);
            }
            if(rivalHits!=g.hurtRival){
                cheer=fmaxf(cheer,.78f);boo*=.34f;since=0;
                react(false,rivalHits,g.hurtRival,cheer);
            }
            if((g.sounds&Clash)&&!clash)since=0;
            clash=(g.sounds&Clash)!=0;
            playerHits=g.hurtHero;rivalHits=g.hurtRival;
            if(since>7){
                boo=1;since=0;
                wave.emit(CrowdWave::Boo,sector(middle),0,Reach::Local);
            }
            if(parries!=g.roundParries){
                parries=g.roundParries;
                applaud(g.a.p,Reach::Local);
            }
        }else if(!decided){
            decided=true;
            if(g.phase==Defeat){
                boo=1;cheer=0;
                wave.emit(CrowdWave::Boo,sector(g.a.p),0,Reach::Whole);
            }else{
                applaud(middle,Reach::Whole);
            }
        }
        wave.step(dt,g.climate.rain,g.climate.snow);
        const V wind=V{1,.45f,0}*(.35f+3.f*g.climate.rain+.4f*g.climate.snow);
        flowers.step(dt,wind);
        waveCheer=waveBoo=0;
        for(int zone=0;zone<Sectors;++zone)for(int tier=0;tier<CrowdWave::Tiers;++tier){
            const auto cell=wave.at(zone,tier);
            waveCheer+=cell.level[CrowdWave::Cheer];
            waveBoo+=cell.level[CrowdWave::Boo];
            const float toss=cell.arrival[CrowdWave::Flowers];
            if(toss<=0)continue;
            // D2's fractional release count consumes an arrival once. Drop
            // overflow immediately rather than replacing a live F1 trajectory.
            credit+=toss*(g.phase==Fight?2.4f:.9f);
            const int count=int(credit);
            credit-=count;
            if(count)launch(zone,tier,count,g.phase==Fight?g.a.p:middle,wind);
        }
        constexpr int cells=Sectors*CrowdWave::Tiers;
        waveCheer/=cells;waveBoo/=cells;
        activeFlowers=0;
        for(std::size_t i=0;i<FlowerFlight::Capacity;++i)activeFlowers+=flowers.at(i).active;
    }

    void petals(Mesh& m,float)const{
        m.size=0;
        struct Model {
            Mesh mesh; V pivot{};
            float support=0;
        };
        // Build W1 geometry once on the game thread. Reuse each dye at a
        // distance appropriate to the player's location. Near detail is capped
        // so an entire celebration cannot switch to full geometry at once.
        static Model models[3][2][5];
        int nearCount=0,midCount=0;
        for(std::size_t slot=0;slot<FlowerFlight::Capacity;++slot){
            const auto& f=flowers.at(slot);
            if(!f.active)continue;
            const float distance=(f.p-observer).len();
            int lod=2;
            if(distance<4&&nearCount<1){lod=0;++nearCount;}
            else if(distance<14&&midCount<5){lod=1;++midCount;}
            const auto stem=stems[slot];
            auto& model=models[lod][stem.wreath][stem.dye];
            // A cut rose lies on its side while the ring lies flat.
            const float rest=stem.wreath?0:Tau*.25f-.17f;
            if(!model.mesh.size){
                model.pivot=roseGarland(model.mesh,stem.wreath,lod,stem.dye).pivot;
                model.support=-roseLowest(model.mesh,model.pivot,{-sinf(rest),0,cosf(rest)});
            }
            const float clearance=f.p.z-FlowerFlight::Radius;
            const float tilt=rest+(f.landed?0:cap(clearance*2)*sinf(f.angle)*.85f);
            const V forward=dir(f.angle),x=forward*cosf(tilt)-Up*sinf(tilt);
            const V y=forward.right(),z=forward*sinf(tilt)+Up*cosf(tilt);
            const V centre=f.p+Up*(model.support-FlowerFlight::Radius);
            const auto turn=[&](V v){return x*v.x+y*v.y+z*v.z;};
            for(int i=0;i<model.mesh.size;++i){
                const auto& v=model.mesh.data[i];
                m.put(centre+turn(v.p-model.pivot),turn(v.n),v.color);
            }
        }
    }
};
// Teams carry different standards. Each is visible on the approach and in peripheral vision.
inline void battlefield(Mesh& mesh,V* posts=nullptr){
    Dice d;
    for(int i=0;i<172;i++){
        // Four open processional approaches. Shift both props and their collision shapes.
        constexpr float clear=.108f;
        float angle=(i/43)*(Tau*.25f)+clear+(i%43+.5f)*(Tau*.25f-2*clear)/43;
        V e=dir(angle),s=e.right();
        V p=e*(117.7f+d.roll()*1.7f);
        float h=2.76f+d.roll()*1.08f;
        if(posts)posts[i]=p+Up*h;
        mesh.rod(p,p+Up*h,.066f,.049f,Leather,8,s);
        mesh.rod(p+Up*h,p+Up*(h+.43f),.11f,.002f,Brass,8,s);
        if(i%8)continue;
        mesh.rod(p+Up*h-s*.81f,p+Up*h+s*.81f,.05f,.05f,Brass,6,Up);
        V q=p+Up*h;
        for(int j=0;j<12;j++){
            V top=q-Up*(j*.18f)-e*(.15f*sinf(i+j*.87f)),low=q-Up*((j+1)*.18f)-e*(.15f*sinf(i+(j+1)*.87f));
            mesh.quad(top-s*.68f,top+s*.68f,low+s*.68f,low-s*.68f,j==10?0xae8d53:i%2?0x711921:0x18343f);
        }
    }
    // The sand starts clear. Only equipment lost in the current fight belongs here.
}
}
