#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/Audience.h"
#include "../Source/BBAEBIUS/Terraces.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
using namespace Sand;
using Bytes=std::vector<CrowdFile::Byte>;

static void fixture(){
    CrowdFile file{};
    assert(!file.parse(nullptr,8));
    Bytes b={'B','C','W','2',18,0,24,0};
    for(int i=0;i<18;++i){
        b.insert(b.end(),{3,0,0,0,3,0,0,0,1,0,0,0});
        b.resize(b.size()+3*44);
        b.insert(b.end(),{0,0,0,0,1,0,0,0,2,0,0,0});
        b.resize(b.size()+1024*96*8);
    }
    assert(file.parse(b.data(),b.size()));
    assert(file.bodies[2][5].index(2)==2);
    for(auto i:{0,4,6,11,12,16,23,152,160,169}){
        auto old=b[i];b[i]=255;
        assert(!file.parse(b.data(),b.size()));
        b[i]=old;
    }
    assert(!file.parse(b.data(),7));
    assert(!file.parse(b.data(),19));
    assert(!file.parse(b.data(),b.size()-1));
    b.push_back(1);
    assert(!file.parse(b.data(),b.size()));
}
using Wave=CrowdWave;
using Seats=AudienceSeats;
static void seats(){
    int assigned[Wave::Tiers]{};
    for(int band=0;band<3;++band)for(int i=0;i<Cavea[band].rows;++i){
        int tier=Seats::tierFor(band,i);
        assert(tier>=0&&tier<Wave::Tiers);
        ++assigned[tier];
    }
    assert(assigned[0]==3&&assigned[1]==9&&assigned[2]==14&&assigned[3]==8&&assigned[4]==8);
    int rail[Sectors]{};
    for(int i=0;i<Seats::Front;++i)if(Seats::open(i)){
        const int sector=Seats::sector(Seats::angle(i));
        assert(sector==i*Sectors/Seats::Front);
        ++rail[sector];
        const auto outfit=Seats::outfit(i);
        assert(outfit.dye!=outfit.trim&&outfit.tier==0);
        assert(outfit.key()==Seats::outfit(i-Seats::Front).key());
        if(Seats::open(i+1))assert(outfit.dye!=Seats::outfit(i+1).dye);
    }
    for(int i:rail)assert(i>=5);
    assert(Seats::sector(-.13f)==21&&Seats::sector(0)==0&&Seats::sector(Tau)==0);
    assert(!Seats::open(0)&&!Seats::open(210)&&!Seats::open(420)&&!Seats::open(630));
}
static Game match(){
    Game g;
    g.field=true;g.restart();
    g.b.p=dir(-.13f)*114;g.a.p=g.b.p*(-1);
    g.climate.rain=g.climate.snow=0;
    return g;
}
static void advance(Spectacle& s,Game& g,int frames,int hz){
    for(int i=0;i<frames;++i){
        g.roundTime+=1.f/hz;
        s.step(g,1.f/hz,false);
    }
}
static void local(int hz){
    auto g=match();
    Spectacle s;
    ++g.hurtRival;
    advance(s,g,hz/5,hz);
    const auto reaction=s.wave.at(21,0).level;
    assert(reaction[Wave::Cheer]>.38f&&reaction[Wave::Boo]==0);
    assert(s.wave.at(21,1).level[Wave::Cheer]>0);
    assert(s.wave.at(0,0).level[Wave::Cheer]==0);
    s.step(g,0,false);
    assert(s.wave.at(21,0).level==reaction);
    ++g.hurtHero;
    g.climate.flash(g.a,g.b,dir(.86f)*80);
    advance(s,g,hz/5,hz);
    assert(s.wave.at(0,0).level[Wave::Cheer]>0);
    assert(s.wave.at(10,4).level[Wave::Cheer]==0);
    assert(s.wave.at(10,0).level[Wave::Boo]>0&&s.wave.at(21,0).level[Wave::Boo]==0);
    assert(s.wave.at(3,0).level[Wave::Rise]>.99f);
    advance(s,g,hz*3,hz);
    for(int i=0;i<Sectors;++i)for(int k=0;k<Wave::Tiers;++k)
        for(float level:s.wave.at(i,k).level)assert(level==0);
    ++g.hurtRival;g.climate.rain=1;g.climate.snow=1;
    advance(s,g,hz/5,hz);
    assert(std::abs(s.wave.at(21,0).level[Wave::Cheer]-reaction[Wave::Cheer]*.325f)<1.e-4f);
    g.round();advance(s,g,1,hz);
    assert(s.wave.at(21,0).level[Wave::Cheer]==0);
}
static void impactHistory(int hz){
    auto g=match();
    Spectacle s;
    // When a presentation skips many simulation steps, drop old events
    // instead of replaying the overwritten slot at the current target.
    g.b.p=dir(.08f)*41;g.contact(g.b);
    g.b.p=dir(3.24f)*41;
    for(unsigned i=0;i<Game::ImpactHistory;++i)g.contact(g.b);
    advance(s,g,hz/5,hz);
    assert(s.wave.at(0,0).level[Wave::Cheer]==0);
    assert(s.wave.at(11,0).level[Wave::Cheer]>0);
    g.round();
    g.b.p=dir(.08f)*41;
    g.hurtRival=2; // same serial as a past hit, in a different bout
    advance(s,g,hz/5,hz);
    assert(s.wave.at(0,0).level[Wave::Cheer]>0);
    assert(s.wave.at(11,0).level[Wave::Cheer]==0);
    g.round();g.impact=.85f;g.contact(g.a);
    const int sector=Spectacle::sector(g.a.p);
    g.a.p=g.a.p*(-1);
    advance(s,g,hz/5,hz);
    assert(s.wave.at(sector,0).level[Wave::Boo]>0);
    assert(s.wave.at(sector,0).level[Wave::Rise]>0);
}

static void flowers(int hz){
    auto g=match();
    Spectacle s;
    const auto seed=g.rng.seed;
    ++g.roundParries;
    advance(s,g,1,hz);
    assert(s.thrown==23&&s.launched==0&&s.activeFlowers==0);
    advance(s,g,hz/10-1,hz);
    // D2 releases floor(.5 + 2.4 * arrival) at the first local cell.
    assert(s.activeFlowers==2&&s.launched==2);
    for(int i=0;i<s.launched;++i){
        const auto& f=s.flowers.at(i);
        assert(f.active&&f.age==0&&f.p.z>4.4f);
        assert(Spectacle::sector(f.p)==10);
        assert(std::abs(V{f.p.x,f.p.y,0}.len()-(Seats::Rail-.31f))<1.e-4f);
        assert(!f.diverted);
    }
    advance(s,g,hz/2,hz);
    assert(s.thrown==23&&s.launched==20&&s.activeFlowers==20);
    assert(g.rng.seed==seed&&g.a.hp==g.a.maxHp&&g.b.hp==g.b.maxHp);
    s.step(g,0,true);
    assert(!s.activeFlowers&&!s.launched&&!s.thrown);
    g.round();g.phase=Reward;
    // Last D2 arrival is at 2.2 s, including the highest tiers.
    advance(s,g,hz*22/10,hz);
    assert(s.thrown==76&&s.launched==76&&s.activeFlowers==76);
    int wreaths=0;
    for(int i=0;i<s.launched;++i){
        const auto& f=s.flowers.at(i);
        assert(f.diverted&&f.aim.len()>117.f&&f.aim.len()<120.f);
        wreaths+=s.stems[i].wreath;
    }
    assert(wreaths==5);
    advance(s,g,hz*3/10,hz);
    assert(s.wave.at(11,4).level[Wave::Cheer]>.4f);
    Mesh mesh;
    s.petals(mesh,0);
    assert(mesh.size%3==0&&mesh.size>0);
    float low=100.f;
    for(int i=0;i<mesh.size;++i){
        const auto& v=mesh.data[i];
        low=fminf(low,v.p.z);
        assert(std::abs(v.n.len()-1)<.002f);
        assert(std::isfinite(v.p.len())&&v.p.z>-.0001f);
    }
    assert(std::abs(low)<.0001f);
    advance(s,g,hz*6,hz);
    s.petals(mesh,0);
    assert(mesh.size==0&&!s.activeFlowers&&s.thrown==76&&s.launched==76);
    g.round();g.phase=Defeat;
    advance(s,g,hz*5/2,hz);
    assert(s.wave.at(0,4).level[Wave::Boo]>.4f&&s.thrown==0);
    g.round();++g.roundParries;
    s.step(g,5,false);
    assert(s.frameDt==.1f&&s.activeFlowers==2&&s.launched==2);
    // A parry on the frame before the win must never overwrite live slots.
    g.round();++g.roundParries;
    advance(s,g,1,hz);
    g.phase=Champion;
    for(int i=0;i<2*hz;++i){
        advance(s,g,1,hz);
        assert(s.activeFlowers<=int(FlowerFlight::Capacity));
    }
    assert(s.thrown==99&&s.launched>=76&&s.launched<=int(FlowerFlight::Capacity));
    s.step(g,0,true);
    for(int i=0;i<Sectors;++i)assert(s.wave.at(i,0).level[Wave::Flowers]==0);
}
int main(){
    fixture();
    seats();
    for(int hz:{30,60,120}){
        local(hz);
        impactHistory(hz);
        flowers(hz);
    }
    std::ifstream input("Content/Field/Crowd.bin",std::ios::binary);
    if(input){
        const Bytes data((std::istreambuf_iterator<char>(input)),{});
        CrowdFile file{};
        assert(file.parse(data.data(),data.size()));
        for(int j=0;j<6;++j){
            const auto& body=file.bodies[0][j];
            assert(body.points>file.bodies[1][j].points&&file.bodies[1][j].points>file.bodies[2][j].points);
        }
        std::puts("BCW2 studio data: 6 spectators x 3 LODs x 4 clips x 24 samples verified");
    }else std::puts("BCW2 private data absent, tested synthetic fixture");
    std::puts("crowd: studio file, D2 waves, I2 outfits, F1 trajectories and W1 flowers at 30/60/120 Hz passed");
}
