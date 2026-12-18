#include "../Source/BBAEBIUS/StoryEntrance.h"
#include "../Source/Studio/Foley/CloseFoley.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <vector>
#include <iterator>

using namespace Sand;
using Scene=StoryEntrance;
using Shot=Scene::Shot;

static void verifyHome(const Game& g,V original){
    assert(g.roundTime==0 && g.elapsed==0 && g.a.hp==g.a.maxHp && g.b.hp==g.b.maxHp);
    assert((g.a.p-original).len()<1.e-5f && (g.a.p+g.b.p).len()<1.e-5f);
    assert(g.a.speed==0 && g.b.speed==0 && !g.entry.enabled);
    assert(!g.steps&&!g.swishes&&!g.contacts&&!g.sounds&&!g.prev);
}
static Game story(){
    Game g;
    g.field=true;g.playerView=true;g.requestEntry=true;
    g.selectSeries(Series::Story);
    return g;
}

int main(){
    Scene invalid;
    auto other=story();
    other.selectSeries(Series::Classic);
    assert(!invalid.begin(other));
    other.selectSeries(Series::Infinite);
    assert(!invalid.begin(other));
    other.selectSeries(Series::Story);
    other.level=2;other.round();
    assert(!invalid.begin(other));
    for(int hz:{24,30,60,120,144}){
        auto g=story();
        Scene seq;
        V home=g.a.p;
        assert(seq.begin(g)&&!seq.begin(g));
        int shots=0,horns=0,stamps=0,steps=0;
        float high=0;
        for(int n=0;n<32*hz&&seq.active();++n){
            const double now=seq.time;
            seq.advance(g,.1f,true,true);
            assert(seq.time==now&&!seq.horn&&!seq.seal);
            seq.advance(g,1.f/hz,false);
            horns+=seq.horn;stamps+=seq.seal;
            if(g.steps)++steps;
            assert(g.roundTime==0 && g.elapsed==0 && g.a.hp==100 && !g.swishes);
            if(seq.active())shots|=1<<(int(seq.shot)-1);
            assert(seq.blackout()>=0&&seq.blackout()<=1);
            if(seq.shot==Shot::Prepare)assert(g.entry.holding()&&g.entry.lift==0&&g.a.p.x==ArenaStory::Entry::Start);
            if(g.entry.lift>0)assert(horns==1);
            if(seq.shot==Shot::Through)assert(g.entry.lift>4.5f);
            if(seq.corridor())high=fmaxf(high,g.entry.lift);
            if(seq.shot==Shot::Centre)assert(g.a.speed<3.22f&&g.b.speed<3.22f);
        }
        assert(shots==511 && !seq.active() && !seq.skipped);
        assert(high>4.5f && horns==1 && seq.calls==1 && seq.stops==1 && stamps==1 && steps>6);
        verifyHome(g,home);
        g.tick(.05f,Forward);assert(g.a.p.x>home.x&&g.roundTime>0&&!seq.begin(g));
        for(float cut:{0.f,1.f,4.f,7.8f,10.f,12.3f,15.f,19.f,22.f,25.f}){
            g=story();
            assert(seq.begin(g));
            seq.advance(g,cut,false);
            assert(seq.active());
            seq.advance(g,.01f,true);
            assert(seq.skipped&&!seq.active());
            verifyHome(g,home);
            seq.advance(g,45.f,false);assert(!seq.horn&&!seq.seal);
        }
    }
    // Drive the real Duel fields through the stereo mixer, with no fake events.
    std::ifstream file("Source/Studio/Foley/Close.fol",std::ios::binary);
    std::vector<uint8_t> bank(std::istreambuf_iterator<char>(file),{});
    CloseFoley mixer;
    assert(mixer.load(bank.data(),int(bank.size())));
    auto g=story();
    g.a.p={-.65f,0,0};g.b.p={.65f,0,0};
    g.a.swing=.39f;g.a.force=1;g.a.target=Chest;g.a.move=Slash;
    g.b.guardZone=Chest;g.b.block=true;g.b.parry=.11f;
    g.strike(g.a,g.b,.02f);
    assert(g.swishes==1 && g.contacts==2&&g.blocks==2&&g.deflections==2);
    mixer.trigger(g,false,false,false);
    const unsigned issued=mixer.issued;
    assert(issued>=3);
    g.clearAudioEvents();
    mixer.trigger(g,false,false,false);assert(mixer.issued==issued);
    std::puts("story: all nine shots, one seal, one horn, one stop, pauses, skips and real duel foley passed");
}
