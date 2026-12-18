#include "../Source/BBAEBIUS/StoryEntrance.h"
#include "../Source/Studio/Foley/CloseFoley.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>

using namespace Sand;
using PCM=std::vector<int16_t>;
using Bank=std::vector<uint8_t>;

static void send(CloseFoley& m,const Game& g,float age=-1,bool transition=false){
    m.bed.scene(m.ready,age);
    m.bed.atmosphere(0,0,g.climate.rain,g.climate.thunder,0);
    if(m.ready)m.bed.unhandled(g,transition,m.breathing);
    else m.bed.portcullis(g.entry,false);
    m.trigger(g,false,false,transition);
}

static int peak(const PCM& signal){
    int highest=0;
    for(auto x:signal)highest=std::max(highest,std::abs(int(x)));
    return highest;
}

static PCM event(const Bank& bank,Game g,int flags,float wait=0,bool transition=false){
    CloseFoley m;
    assert(m.load(bank.data(),int(bank.size())));
    m.breathing[1]=wait;
    g.sounds=flags;
    send(m,g,-1,transition);
    PCM result(48000);
    m.render(result.data(),int(result.size()/2),g.cheer,false,g.phase,false,false);
    return result;
}

static void events(const Bank& bank){
    Game g;
    g.a.p={0,0};g.b.p={1.5f,1};
    const auto quiet=event(bank,g,0);
    for(int flag:{Hit,Clash,Whoosh,Roar,Gasp}){
        const auto cue=event(bank,g,flag);
        assert(cue!=quiet&&peak(cue)>peak(quiet)*2&&peak(cue)<31900);
    }
    g.footHit(g.a,g.b,false);
    assert(event(bank,g,g.sounds)!=event(bank,g,Gasp));
    g=Game{};
    g.strikeSpeed[1]=14;
    g.contacts=2;g.swishes=1;
    // The same bank voices with/without their legacy flags must null exactly.
    assert(event(bank,g,Hit|Whoosh|Gasp)==event(bank,g,0));
    assert(event(bank,g,Gasp,.9f)!=event(bank,g,0,.9f));
    assert(event(bank,g,Hit|Clash)!=event(bank,g,Hit));
    g.blocks=2;
    assert(event(bank,g,Clash|Whoosh)==event(bank,g,0));
    assert(event(bank,g,Clash|Hit)!=event(bank,g,Clash));
    g.deflections=2;
    assert(event(bank,g,Clash)==event(bank,g,0));
    g.clearAudioEvents();
    g.b.breath=22;
    assert(event(bank,g,Gasp)==event(bank,g,0));
    g.b.breath=100;g.cheer=3;
    assert(event(bank,g,Roar)==event(bank,g,0));
    const auto start=event(bank,g,0,0,true);
    g.phase=Reward;
    assert(event(bank,g,0,0,true)!=start);
    std::puts("Five standalone cues audible, simultaneous bank events and crowd null exactly");
}

struct Meter {
    double energy=0;
    int samples=0,maximum=0;
    void add(const int16_t* p,int count){
        for(int i=0;i<count;++i){
            maximum=std::max(maximum,std::abs(int(p[i])));
            energy+=double(p[i])*p[i];
        }
        samples+=count;
    }
    double rms()const{assert(samples>0);return std::sqrt(energy/samples);}
};

static Meter arrival(const Bank& bank,int hz,bool horn,bool load){
    Game g;g.field=g.playerView=true;g.selectSeries(Series::Story);
    StoryEntrance entry;
    assert(entry.begin(g));
    CloseFoley m;
    if(load)assert(m.load(bank.data(),int(bank.size())));
    Meter all,king,wait,gate;
    int16_t block[1024];
    int total=0;
    for(int frame=1;frame<=28*hz;++frame){
        entry.advance(g,1.f/hz,false);
        if(horn&&entry.horn)m.bed.signal();
        if(entry.seal&&m.ready)m.play(31,1,.26f,0,.80f);
        send(m,g,entry.active()?entry.age():-1.f);
        // Fixed full stereo blocks at a variable number of game ticks.
        while(total+512<=frame*48000/hz){
            m.render(block,512,g.cheer,false,g.phase,false,false);
            all.add(block,1024);
            if(entry.shot==StoryEntrance::Shot::King)king.add(block,1024);
            if(entry.shot==StoryEntrance::Shot::Prepare)wait.add(block,1024);
            if(entry.shot==StoryEntrance::Shot::Horn)gate.add(block,1024);
            total+=512;
        }
    }
    assert(!entry.active()&&entry.stamps==1&&entry.calls==1&&entry.stops==1);
    assert(!m.bed.score.active&&m.bed.score.gain==0);
    assert(king.rms()>500&&wait.rms()>500&&gate.maximum>450);
    assert(gate.rms()<wait.rms()*3.6&&all.maximum<31900);
    if(horn)assert(m.bed.hornSamples==49440&&m.bed.hornPeak>.5f&&m.bed.hornPeak<1.5f);
    else assert(!m.bed.hornSamples&&!m.bed.hornPeak);
    std::printf("%dHz bank=%d horn=%d hornSamples=%d hornPeak=%.4f gatePeak=%d allPeak=%d king/wait/gate rms %.0f %.0f %.0f\n",
        hz,int(load),int(horn),m.bed.hornSamples,double(m.bed.hornPeak),gate.maximum,all.maximum,
        king.rms(),wait.rms(),gate.rms());
    return all;
}

static void transport(){
    ArenaAudio m;
    int16_t block[512];
    m.scene(true,0);
    m.render(block,512,0,false,Fight,false,false);
    const int before=m.score.position;
    m.signal();
    m.render(block,512,0,false,Fight,true,false);
    assert(m.score.position==before&&m.hornSamples==0);
    m.render(block,512,0,false,Fight,false,false);
    assert(m.hornSamples==512&&m.hornPeak>.01f);
    m.callFrame=-1;
    m.scene(true,-1);
    for(int i=0;i<16;++i)m.render(block,512,0,false,Fight,false,true);
    for(auto x:block)assert(x==0);
    assert(m.score.gain==0);
    m.scene(true,0);
    assert(m.score.active&&m.score.position==0&&!m.hornSamples&&!m.hornPeak);
    m.atmosphere(1,1,1,1,16);
    m.signal();
    int limit=0;
    for(int i=0;i<160;++i){
        if(i%5==0)m.trigger(Clash|Hit|Whoosh|StepDust|Gasp|Roar,1,i==0);
        m.render(block,512,3,false,Champion,false,false);
        for(auto x:block)limit=std::max(limit,std::abs(int(x)));
    }
    assert(limit>5000&&limit<26500);
    std::printf("Pause, skip fade, restart, mute and simultaneous effects OK, bed peak %d\n",limit);
}

int main(){
    std::ifstream file("Source/Studio/Foley/Close.fol",std::ios::binary);
    const Bank bank(std::istreambuf_iterator<char>(file),{});
    assert(!bank.empty());
    events(bank);
    transport();
    for(int hz:{24,30,60,120,144})arrival(bank,hz,true,true);
    const auto plain=arrival(bank,60,true,false);
    const auto normal=arrival(bank,60,true,true);
    assert(std::abs(20*std::log10(normal.rms()/plain.rms()))<2);
    arrival(bank,60,false,true); // A loud gate must not satisfy the isolated horn check.
}
