// D2 handoff 40f5fc4, adapted to the 42-row cavea and F1/W1 in the shared arena.
#include <initializer_list>
#include "../Source/BBAEBIUS/Terraces.h"
#include "../Source/BBAEBIUS/ArenaAudio.h"
#include <cstdio>
#include <cstdlib>

using namespace Sand;
using W=CrowdWave;
#define REQUIRE(x) do { if(!(x)){ std::fprintf(stderr,"line %d: %s\n",__LINE__,#x); std::exit(1); } } while(false)

static void supportedSeats(){
    // Independently project both shoes onto Colosseum.inl's 132 tangential
    // stone treads at both ends of the radial and angular seat jitter.
    constexpr double turn=6.283185307179586,span=turn/132;
    int samples=0;
    for(int band=0;band<3;++band)for(int s=0;s<W::Sectors;++s){
        const auto& plan=Cavea[band];
        for(int row=0;row<plan.rows;++row){
            double previous=-1;
            for(int seat=0;seat<plan.seats;++seat)for(double jitter:{0.,.105,.21}){
                if(passage(band,row,seat))continue;
                const double a=AudienceSeats::galleryAngle(band,s,row,seat,jitter);
                REQUIRE(a>previous&&a>=s*turn/W::Sectors&&a<(s+1)*turn/W::Sectors);
                previous=a;
                if(AudienceSeats::reserved(band,row,a))continue;
                const double radius=plan.distance(row);
                for(double radial:{-4.5,4.5})for(double side:{-25.,0.,25.})for(double toe:{-12.,12.}){
                    const double depth=radius+radial+toe;
                    const double foot=a+std::atan2(side,depth);
                    const int stone=int(std::round(foot/span));
                    const double arc=a-span*stone;
                    const double projection=depth*std::cos(arc)-side*std::sin(arc);
                    const double lateral=std::abs(depth*std::sin(arc)+side*std::cos(arc));
                    REQUIRE(std::abs(projection-radius)<=(plan.tread+4)*.5);
                    REQUIRE(lateral<=(radius*span+3)*.5);
                    if(stone%6==0)REQUIRE(lateral>(row<4?217.:72.));
                    if(band&&stone%6==3)REQUIRE(lateral>64.);
                    if(!band&&row<7){
                        REQUIRE(std::abs(depth*std::sin(foot))>1167.);
                        REQUIRE(std::abs(depth*std::cos(foot))>674.);
                    }
                    ++samples;
                }
            }
        }
    }
    REQUIRE(samples>1000000);
    std::printf("D2 stone support, 22 sectors, 42 rows, %d projections including stairs and portals OK\n",samples);
}

static void quiet(const Spectacle& s){
    REQUIRE(s.waveCheer==0 && s.waveBoo==0 && !s.activeFlowers);
    for(int i=0;i<W::Sectors;++i) for(int t=0;t<W::Tiers;++t){
        auto r=s.wave.at(i,t);
        REQUIRE(r.level==W::Response{}.level && r.arrival==W::Response{}.arrival);
    }
}

static void events(int hz){
    Game g;
    g.a.p={116,-1};
    g.b.p={116,1};
    g.roundTime=1;
    Spectacle s;
    const float dt=1.f/hz;
    g.sounds=Hit;g.contact(g.b);
    s.step(g,dt,false);
    g.sounds=0;
    for(int n=1;n<hz/3;n++)s.step(g,dt,false);
    REQUIRE(s.wave.at(0,0).level[W::Cheer]>s.wave.at(21,0).level[W::Cheer]);
    REQUIRE(s.wave.at(21,0).level[W::Cheer]>0 && s.wave.at(11,0).level[W::Cheer]==0);
    REQUIRE(s.waveCheer>0 && !s.waveBoo && !s.activeFlowers);
    g.sounds=Hit;g.a.flash=.2f;g.contact(g.a);
    s.step(g,dt,false);
    g.sounds=0;
    for(int n=1;n<hz/3;n++)s.step(g,dt,false);
    REQUIRE(s.waveBoo>0 && s.wave.at(21,0).level[W::Boo]>s.wave.at(0,0).level[W::Boo]);
    ArenaAudio mix,control;
    int16_t a[512],b[512];
    mix.atmosphere(s.waveBoo,s.waveCheer,0,0,0);
    mix.render(a,512,0,false,Fight,false,false);
    control.render(b,512,0,false,Fight,false,false);
    int different=0;
    for(int i=0;i<512;i++)different+=a[i]!=b[i];
    REQUIRE(different>0);

    g.parries=1;g.roundParries=1;
    g.sounds=Clash;
    g.perfect=.75f;
    g.climate.bolt=.37f;
    g.climate.impact={-80,0};
    int throws=0,rises=0;
    for(int n=0;n<hz*3;n++){
        s.step(g,dt,false);
        throws+=s.wave.at(21,0).arrival[W::Flowers]>0;
        rises+=s.wave.at(11,0).arrival[W::Rise]>0;
        if(n==hz/2)REQUIRE(s.activeFlowers>0);
    }
    REQUIRE(throws==1 && rises==1 && s.thrown==23);
    g.sounds=0;
    g.climate.bolt=0;
    // The F1 ballistic flight precedes its two-second rest interval.
    for(int n=0;n<hz*3;n++)s.step(g,dt,false);
    quiet(s);
    for(int n=0;n<hz*2;n++)s.step(g,dt,false);
    REQUIRE(s.waveBoo>0); // Stalled in close range for seven seconds.
    s.step(g,dt,true);
    quiet(s);
    g.round();
    for(int n=0;n<hz;n++)s.step(g,dt,false);
    quiet(s); // A carried parry count cannot trigger a new throw.
}

static void laneContacts(int hz){
    Game g;
    g.field=true;g.series=Series::Story;g.level=7;g.round();
    REQUIRE(g.card.teams());
    auto location=[](int sector){return dir((sector+.5f)*Tau/W::Sectors)*17.f;};
    auto strike=[&](Fighter& source,Fighter& target,int sector,float charge){
        target.p=location(sector);target.face={-1,0,0};
        source.p=target.p+target.face*1.5f;source.face={1,0,0};
        source.start(Thrust,charge,true);
        source.swing=.385f;
        const auto before=target.hp;
        g.strike(source,target,.01f);
        REQUIRE(target.hp<before);
    };
    // Two distant rivals and one ally are hit in the same rendered frame.
    // View selection then changes before the crowd samples these events.
    strike(g.lanes[0].ally,g.lanes[0].rival,4,.87f);
    strike(g.lanes[1].rival,g.lanes[1].ally,8,.82f);
    strike(g.lanes[2].ally,g.lanes[2].rival,16,0);
    REQUIRE(g.hurtHero==1&&g.hurtRival==2&&g.impact<.46f);
    g.swapFocus(g.lanes[0]);
    g.a.p=location(0);g.b.p=location(11);
    for(auto& lane:g.lanes){lane.ally.p=g.a.p;lane.rival.p=g.b.p;}
    Spectacle s;
    const float dt=1.f/hz;
    int cheerA=0,cheerB=0,boo=0;
    for(int i=1;i<=hz*3;++i){
        s.step(g,dt,false);
        const auto a=s.wave.at(4,0),b=s.wave.at(16,0),c=s.wave.at(8,0);
        cheerA+=a.arrival[W::Cheer]>0;
        cheerB+=b.arrival[W::Cheer]>0;
        boo+=c.arrival[W::Boo]>0;
        if(i==hz/5){
            REQUIRE(a.level[W::Cheer]>0&&b.level[W::Cheer]>0&&c.level[W::Boo]>0);
            REQUIRE(a.level[W::Rise]>0&&b.level[W::Rise]==0&&c.level[W::Rise]>0);
            for(int sector:{0,11})REQUIRE(s.wave.at(sector,0).level==W::Response{}.level);
        }
    }
    REQUIRE(cheerA==1&&cheerB==1&&boo==1);
    quiet(s);
    std::printf("D2 team %d Hz, three simultaneous hits at original locations after focus swap OK\n",hz);
}

// Hold the award screen for the full propagation, including Champion -> Reward.
static int victory(int hz,float rain,float snow){
    Game g;
    g.a.p={119,0};g.b.p={118,0};
    g.climate.rain=rain;g.climate.snow=snow;
    Spectacle s;
    g.phase=Champion;
    int arrivals=0,peak=0;
    const float dt=1.f/hz;
    for(int n=0;n<7*hz;n++){
        if(n==3*hz)g.phase=Reward;
        s.step(g,dt,false);
        float cheer=0;
        for(int i=0;i<W::Sectors;i++)for(int j=0;j<W::Tiers;j++){
            auto r=s.wave.at(i,j);
            arrivals+=r.arrival[W::Flowers]>0;
            cheer+=r.level[W::Cheer];
        }
        REQUIRE(std::abs(s.waveCheer-cheer/110.f)<1e-6f && s.waveBoo==0);
        int active=0;
        for(int k=0;k<Spectacle::MaxFlowers;++k){
            const auto& f=s.flowers.at(k);
            if(!f.active)continue;
            const auto hand=s.stems[k].hand;
            REQUIRE((hand-f.aim).len()<26&&hand.z>4.4f);
            REQUIRE(f.aim.len()<Game::FieldRadius);
            ++active;
        }
        REQUIRE(active==s.activeFlowers && active<=Spectacle::MaxFlowers);
        if(active>peak)peak=active;
        if(n==hz){
            Mesh mesh;
            s.petals(mesh,1);
            // W1 tessellates according to distance, with no dummy inactive faces.
            REQUIRE(mesh.size>=active*148*3&&mesh.size%3==0);
            for(int i=0;i<mesh.size;i++)REQUIRE(std::isfinite(mesh.data[i].p.len()));
        }
    }
    REQUIRE(arrivals==110 && peak>0 && s.thrown==76);
    quiet(s);
    return peak;
}

static void resetAndDefeat(int hz){
    const float dt=1.f/hz;
    Game g;
    Spectacle s;
    g.phase=Reward;
    for(int i=0;i<hz;i++)s.step(g,dt,false);
    REQUIRE(s.activeFlowers>0);
    g.round();
    s.step(g,dt,false);
    quiet(s);
    g.phase=Defeat;
    for(int i=0;i<hz;i++)s.step(g,dt,false);
    REQUIRE(!s.waveCheer && s.waveBoo>0 && !s.activeFlowers);
    g.restart();
    s.step(g,dt,false);
    quiet(s);
    g.roundTime=5;
    for(int i=0;i<4*hz;i++){
        s.applaud(dir(Tau*(i%22)/22),W::Reach::Local);
        s.step(g,dt,false);
        REQUIRE(s.activeFlowers>=0 && s.activeFlowers<=Spectacle::MaxFlowers);
    }
    REQUIRE(s.activeFlowers==Spectacle::MaxFlowers);
    g.round();
    s.step(g,dt,false);
    quiet(s);
}

int main(){
    supportedSeats();
    for(int s=0;s<22;s++)REQUIRE(Spectacle::sector(dir((s+.5f)*Tau/22))==s);
    for(int hz:{30,60,120}){
        events(hz);
        laneContacts(hz);
        resetAndDefeat(hz);
        int dry=victory(hz,0,0),wet=victory(hz,1,0),snow=victory(hz,0,1);
        REQUIRE(dry>wet && wet>snow);
        std::printf("D2 host %d Hz, 110 arrivals, peak flowers dry/rain/snow %d/%d/%d\n",hz,dry,wet,snow);
    }
}
