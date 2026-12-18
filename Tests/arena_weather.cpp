#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/SurfaceContact.h"
#include "../Source/BBAEBIUS/Precipitation.h"
#include "../Source/BBAEBIUS/ForumArt.inl"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

namespace {
using namespace Sand;
constexpr V front{1,0,0};
constexpr float sail=20.4f+ArenaStory::ForumArt::SailLift;
bool near(float a,float b){return fabsf(a-b)<.0001f;}

void slots(){
    SurfaceContact tracks;
    Climate dry;
    tracks.begin(dry,.01f);
    for(int id=0;id<24;++id){
        const V p={float(id)-12,2,0};
        const auto mark=tracks.step(id,p,front,true,true,.8f);
        assert(mark&&mark->landing&&near(mark->print.x,p.x*100)&&near(mark->print.y,200));
        assert(mark->print.side==(id%2?1.f:-1.f));
        assert(mark->print.kind==(id>=20?SandTrace::Hoof:SandTrace::Sole));
        assert(!tracks.step(id,p,front,true,true,.8f));
        assert(near(tracks.surface(p).depthMm(),id>=20?16:8));
    }
    assert(!tracks.step(24,{},front,true,true,1)&&!tracks.step(-1,{},front,true,true,1));
    tracks.begin(dry,.01f);
    assert(!tracks.step(0,{-12,2,0},front,true,true,.8f));
    assert(near(tracks.surface({-12,2,0}).depthMm(),8));
    assert(!tracks.step(1,{},front,false,true,.8f));
    tracks.begin(dry,.01f);
    const auto restored=tracks.step(1,{-11,2,0},front,true,true,.8f);
    assert(restored&&restored->landing);
    const auto missing=tracks.step(2,{-10,2,0},front,true,true,.8f);
    assert(missing&&missing->landing); // missing last frame
    assert(!tracks.step(4,{},V{},true,true,.8f));
    tracks.begin(dry,0);
    assert(!tracks.step(4,{},front,true,true,.8f));
    tracks.reset();
    assert(tracks.surface({-12,2,0}).depthMm()==0);
}

void slide(){
    Climate sky;
    SurfaceContact tracks;
    auto sample=[&](V p,bool pressed){
        tracks.begin(sky,.015f);
        return tracks.step(0,p,front,true,pressed,.8f);
    };
    assert(!sample({0,0,.06f},false));
    const auto start=sample({},true);
    assert(start&&start->landing&&start->print.pressure>.8f);
    assert(!sample({0,.05f,0},true));
    const auto drag=sample({0,.14f,0},true);
    assert(drag&&!drag->landing&&drag->print.kind==SandTrace::Skid);
    assert(near(drag->print.s,1)&&near(drag->print.c,0));
    assert(near(tracks.surface({}).depthMm(),8));
    const auto corner=sample({.13f,.14f,0},true);
    assert(corner&&corner->print.c>.9f&&corner->print.s>0);
    const auto teleport=sample({4,0,0},true);
    assert(teleport&&teleport->landing&&near(teleport->print.pressure,.8f));
    SandTrace map;
    map.window(0,0,true);
    map.stamp(drag->print);
    assert(map.known==1&&map.map[(SandTrace::Side/2+14)*SandTrace::Side+SandTrace::Side/2].depth>0);
}

struct Result {float local,unpacked,storm;};
Result climate(int hz){
    Game game;game.field=true;game.level=2;game.round();
    auto& sky=game.climate;
    sky.rain=1;sky.snow=0;
    const auto rng=game.rng.seed,weatherRng=sky.random.seed;
    SurfaceContact tracks;
    Precipitation drops;
    const float dt=1.f/hz;
    for(int i=0;i<hz*2;++i){
        tracks.begin(sky,dt);
        tracks.step(20,{},front,true,true,1);
        drops.advance(game.boutId,true,sky,dt,sail);
    }
    const auto imprint=tracks.surface({}),loose=tracks.surface({4,0,0});
    assert(imprint.water>loose.water&&imprint.hoofMm>10&&imprint.hoofMm<14);
    tracks.begin(sky,dt);
    const auto compact=tracks.step(0,{},front,true,true,.8f);
    const auto fresh=tracks.step(1,{4,0,0},front,true,true,.8f);
    assert(compact&&fresh&&compact->print.pressure<fresh->print.pressure);
    assert(game.rng.seed==rng&&sky.random.seed==weatherRng&&game.climate.rain==1);
    const float storm=drops.sample({18,0,1},sky).amount;
    sky.ice=1;sky.water=0;sky.rain=0;
    tracks.begin(sky,dt);
    const auto frozen=tracks.step(4,{10,0,0},front,true,true,.8f);
    assert(frozen&&frozen->print.pressure<.43f);
    return {imprint.water,loose.water,storm};
}

void roof(){
    assert(!Precipitation::showSprites(true,1,true));
    assert(!Precipitation::showSprites(false,0,false));
    assert(Precipitation::showSprites(false,0,true));
    assert(Precipitation::showSprites(false,.68f,false));
    Climate sky;
    Precipitation drops;
    sky.rain=1;
    drops.advance(12,true,sky,0,sail);
    const V gate{ArenaStory::Entry::Start,0,2};
    const auto dry=drops.sample(gate,sky),open=drops.sample({},sky);
    assert(dry.amount==0&&dry.splash==0&&open.amount>.6f&&near(open.amount,open.splash));
    assert(drops.sample({-108,0,8.8f},sky).amount==0);
    assert(drops.sample({-114,0,7},sky).amount>.6f);
    assert(drops.sample({-104,0,1},sky).amount>.6f);
    assert(drops.sample({145,0,20},sky).amount==0&&drops.sample({145,0,sail+5},sky).amount>.6f);
    assert(drops.sample({133,0,1},sky).amount>.6f&&drops.sample({170,0,1},sky).amount>.6f);
    assert(drops.kind(.5f)==Precipitation::Rain);
    drops.advance(12,false,sky,0,sail);
    assert(drops.sample(gate,sky).amount>.6f);
    const float before=drops.sample({75,0,1},sky).amount;
    for(int i=0;i<30;++i)drops.advance(12,false,sky,1,sail);
    assert(drops.sample({75,0,1},sky).amount>before+.1f);
    drops.advance(13,false,sky,1,sail);drops.advance(12,false,sky,0,sail);
    assert(near(drops.sample({75,0,1},sky).amount,before));
    sky.rain=sky.snow=.5f;
    drops.advance(12,false,sky,0,sail);
    assert(drops.kind(.5f)==Precipitation::Sleet);
    const auto slush=drops.sample({},sky);
    assert(near(slush.splash,slush.amount*.5f));
    sky.rain=0;sky.snow=1;
    drops.advance(12,false,sky,0,sail);
    assert(drops.kind(.9f)==Precipitation::Snow&&drops.sample({},sky).splash==0);
    sky.snow=0;
    drops.advance(12,false,sky,0,sail);
    assert(drops.sample({},sky).amount==0);
}
}
int main(){
    slots();slide();roof();
    const auto reference=climate(60);
    for(int hz:{24,30,120,144}){
        const auto out=climate(hz);
        assert(near(out.local,reference.local)&&near(out.unpacked,reference.unpacked));
        assert(near(out.storm,reference.storm));
    }
    std::printf("24 contacts, skids, shelter, sleet, replay and 24-144 Hz OK. Local water %.3f vs %.3f.\n",
        reference.local,reference.unpacked);
}
