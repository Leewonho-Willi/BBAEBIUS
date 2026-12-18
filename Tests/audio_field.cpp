#include "../Source/Studio/Foley/CloseFoley.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <memory>
#include <vector>

using namespace Sand;
using Bank=std::vector<uint8_t>;
using PCM=std::vector<int16_t>;
enum class Cue { Quiet, Seats, Sky, Sword, Horn, SwordSeats, Sentinel };

struct Recording {
    PCM pcm;
    unsigned lightning=0,voices=0;
    int horn=0,peak=0;
};
static Recording record(const Bank& bank,Cue cue,bool listen=true,int sector=5,float face=1,
                        float metres=102.9f,int hz=60,bool all=false){
    auto m=std::make_unique<CloseFoley>();
    if(!bank.empty())assert(m->load(bank.data(),int(bank.size())));
    Game g;
    g.a.p={0,0};g.b.p={1.2f,1.f};g.a.speed=g.b.speed=3.1f;
    CrowdWave w;
    if(cue==Cue::Seats||cue==Cue::SwordSeats)
        assert(w.emit(CrowdWave::Cheer,sector,0,all?CrowdWave::Reach::Whole:CrowdWave::Reach::Local));
    if(cue==Cue::Sky)g.climate.flash(g.a,g.b,{metres,0,1.6f});
    if(cue==Cue::Sentinel)g.climate.thunder=90; // deterministic weather test's cooldown
    if(cue==Cue::Horn)m->bed.signal();
    const float dt=1.f/hz;
    const int frames=48000/hz;
    Recording rec;
    rec.pcm.resize(3*48000*2);
    for(int k=0;k<3*hz;++k){
        g.clearAudioEvents();
        if(cue==Cue::Sword||cue==Cue::SwordSeats){
            if(k==hz/5){g.swishes=1;g.sounds=Whoosh;}
            if(k==hz/2){g.contacts=g.blocks=g.deflections=2;g.sounds=Clash;g.strikeSpeed[1]=14;}
            if(k==hz){g.contacts=1;g.sounds=Hit|Gasp;g.strikeSpeed[0]=14;}
            if(k==2*hz){g.steps=2;g.sounds=StepDust;}
        }
        w.step(dt);
        float response=0;
        for(int s=0;s<22;++s)for(int t=0;t<5;++t)response+=w.at(s,t).level[CrowdWave::Cheer];
        if(cue==Cue::Seats||cue==Cue::SwordSeats)g.cheer=fmaxf(0,1.5f-k*dt);
        if(listen)m->listen(g,w,dt,{0,0,1.6f},{face,0,0},false);
        m->bed.scene(m->ready,-1);
        m->bed.atmosphere(0,response/110,0,g.climate.thunder,0);
        if(m->ready)m->bed.unhandled(g,false,m->breathing);
        m->trigger(g,false,false,false);
        m->render(rec.pcm.data()+2*k*frames,frames,g.cheer,false,Fight,false,false);
        g.climate.bolt=fmaxf(0,g.climate.bolt-dt);
        g.climate.thunder=fmaxf(0,g.climate.thunder-dt);
        g.climate.freshBolt=false;
    }
    for(auto s:rec.pcm)rec.peak=std::max(rec.peak,std::abs(int(s)));
    rec.voices=m->issued;rec.horn=m->bed.hornSamples;rec.lightning=m->field.strike;
    return rec;
}
struct Level {
    double l=0,r=0;
    double start=-1;
    double balance()const{return 10*std::log10(r/l);}
    double rms()const{return std::sqrt((r+l)/(48000*6));}
};
static Level difference(const Recording& signal,const Recording& baseline){
    Level m;
    for(std::size_t i=0;i<signal.pcm.size();i+=2){
        const double left=int(signal.pcm[i])-int(baseline.pcm[i]);
        const double right=int(signal.pcm[i+1])-int(baseline.pcm[i+1]);
        m.l+=left*left;m.r+=right*right;
        if(m.start<0&&(left||right))m.start=double(i)/96000;
    }
    return m;
}
static void seats(const Bank& bank){
    const auto base=record(bank,Cue::Quiet);
    const auto seatsOnly=record(bank,Cue::Seats);
    const auto right=difference(seatsOnly,base);
    const auto left=difference(record(bank,Cue::Seats,true,16),base);
    const auto turn=difference(record(bank,Cue::Seats,true,5,-1),base);
    const auto centred=difference(record(bank,Cue::Seats,false),base);
    const auto field=difference(record(bank,Cue::Seats,true,5,1,0,60,true),base);
    const auto crowdAndSword=record(bank,Cue::SwordSeats);
    const auto sword=record(bank,Cue::Sword);
    const auto event=difference(sword,base);
    std::printf("Crowd %.3fs R/L %.2f dB, mirror %.2f dB, 180 deg %.2f dB, local/whole/mono/sword RMS %.1f/%.1f/%.1f/%.1f\n",
        right.start,right.balance(),left.balance(),turn.balance(),right.rms(),field.rms(),centred.rms(),event.rms());
    // CrowdWave reacts at 100 ms. The first emitting tier is centred on row 1.
    const double earliest=.10+.01*Cavea[0].distance(1)/343.;
    assert(std::abs(right.start-earliest)<.005&&right.balance()>4&&left.balance()<-4&&turn.balance()<-4);
    assert(crowdAndSword.voices==sword.voices&&crowdAndSword.peak<31900);
    const double change=20*std::log10(difference(crowdAndSword,seatsOnly).rms()/event.rms());
    std::printf("Sword level change under crowd %.3f dB, combined peak %d/32768\n",change,crowdAndSword.peak);
    assert(std::abs(change)<.5);
    assert(sword.pcm==record(bank,Cue::Sword,false).pcm);
    const auto horn=record(bank,Cue::Horn);
    assert(horn.horn==49440&&horn.pcm==record(bank,Cue::Horn,false).pcm);
    // Active crowd must not swamp the real transient.
    assert(event.rms()>right.rms()&&event.rms()>field.rms());
}
static void thunder(const Bank& bank){
    for(int hz:{30,60,120}){
        const auto base=record(bank,Cue::Quiet);
        const auto near=record(bank,Cue::Sky,true,5,1,17.15f,hz);
        const auto far=record(bank,Cue::Sky,true,5,1,102.9f,hz);
        const auto a=difference(near,base),b=difference(far,base);
        std::printf("%d Hz bank=%d thunder 17.15m %.5fs and 102.9m %.5fs, RMS %.1f > %.1f\n",
            hz,int(!bank.empty()),a.start,b.start,a.rms(),b.rms());
        assert(near.lightning==1&&far.lightning==1);
        assert(std::abs(a.start-.05)<.0002&&std::abs(b.start-.30)<.0002&&a.rms()>b.rms());
    }
    assert(record(bank,Cue::Quiet).pcm==record(bank,Cue::Sentinel).pcm);
    auto m=std::make_unique<CloseFoley>();
    Game g;
    CrowdWave w;
    g.climate.flash(g.a,g.b,{115,0,0});
    m->listen(g,w,.1f,{},{1,0},false);
    const double clock=m->field.storm.time();
    int16_t block[1024];
    m->render(block,512,0,false,Fight,true,false);
    assert(m->field.storm.time()==clock);
    m->listen(g,w,.01f,{35,0,0},{1,0},false);
    assert(m->field.strike==1); // same visible bolt after a camera cut
    g.field=true;g.round();
    for(int i=0;i<10;++i)m->listen(g,w,.1f,{},{1,0},false);
    assert(m->field.direct.remaining==0&&m->field.echo.remaining==0);
}
static int breaths(const Bank& bank,int hz,float speed){
    auto m=std::make_unique<CloseFoley>();
    assert(m->load(bank.data(),int(bank.size())));
    Game g;
    g.a.speed=speed;
    CrowdWave wave;
    int due=0;
    PCM block(2*(48000/hz));
    for(int k=0;k<12*hz;++k){
        if(k==10*hz)g.a.hp=0;
        m->listen(g,wave,1.f/hz,{},{1,0},false);
        m->bed.scene(true,-1);
        m->bed.unhandled(g,false,m->breathing);
        m->trigger(g,false,false,false);
        if(m->field.breaths[0].exhales&&g.a.hp>0&&speed>4)++due;
        m->render(block.data(),int(block.size()/2),0,false,Fight,false,false);
        if(k>=10*hz)for(const auto& v:m->voices)assert(v.id<28||v.id>30);
    }
    assert(int(m->issued)==due);
    return due;
}
static void impactColour(const Bank& bank){
    // Recreate one scheduled ImpactCheck strike through the actual combat
    // and mixer path. Compare a short transient without crowd or music.
    struct Response {double power=0,edge=0;int peak=0;};
    auto strike=[&](int action,int zone){
        auto m=std::make_unique<CloseFoley>();
        assert(m->load(bank.data(),int(bank.size())));
        Game g;g.field=true;g.round();
        g.a.p={0,0};g.b.p={1.66f,0};g.b.face={-1,0};
        g.b.target=zone;g.b.start(action,1,true);g.b.swing=.39f;
        g.strike(g.b,g.a,.02f);
        assert(g.swishes==2&&g.contacts==1&&!g.blocks);
        m->bed.unhandled(g,false,m->breathing);
        m->trigger(g,false,false,false);
        assert(m->issued==6&&!m->bed.thud&&!m->bed.sweep);
        PCM samples(9600);
        m->render(samples.data(),4800,0,false,Fight,false,false);
        Response r;
        for(std::size_t i=2;i<samples.size();++i){
            const double value=samples[i],delta=value-samples[i-2];
            r.peak=std::max(r.peak,std::abs(int(value)));
            r.power+=value*value;r.edge+=delta*delta;
        }
        r.edge=std::sqrt(r.edge/r.power);
        r.power=std::sqrt(r.power/samples.size());
        return r;
    };
    const auto arm=strike(Slash,Arm),chest=strike(Slash,Chest),smash=strike(Smash,Chest);
    std::printf("First 100 ms arm/chest/smash RMS %.1f/%.1f/%.1f, normalized differences %.3f/%.3f/%.3f\n",
        arm.power,chest.power,smash.power,arm.edge,chest.edge,smash.edge);
    assert(smash.power>chest.power&&smash.power>arm.power&&smash.peak<28000);
    assert(smash.edge<.55*chest.edge&&smash.edge<.55*arm.edge);
    // Two independent contacts in one frame. Global metadata is deliberately
    // uninformative. Only the listener-centred voice is the blunt force hit.
    auto m=std::make_unique<CloseFoley>();
    assert(m->load(bank.data(),int(bank.size())));
    Game g;
    g.a.p={0,0};g.b.p={1,1};
    g.contacts=g.swishes=3;g.sounds=Whoosh|Hit|Gasp;
    g.a.move=Slash;g.b.move=Smash;
    g.a.lastZone=Chest;g.b.lastZone=Arm;
    g.strikeSpeed[0]=g.strikeSpeed[1]=12;
    m->bed.unhandled(g,false,m->breathing);
    m->trigger(g,false,false,false);
    int blades=0,blows=0;
    for(const auto& v:m->voices){
        if(v.id==24){++blades;assert(v.ampR>v.ampL&&!v.delay);}
        if(v.id==31){++blows;assert(v.ampL==v.ampR&&v.endFrame>0);}
    }
    assert(m->issued==12&&blades==1&&blows==1&&!m->bed.thud&&!m->bed.sweep&&!m->bed.breath);
    g.clearAudioEvents();
    m->trigger(g,false,false,false);
    assert(m->issued==12);
    // A guard tick must not consume a body accent or start the blunt layer.
    g.swishes=2;g.contacts=g.blocks=1;
    m->trigger(g,false,false,false);
    assert(m->issued==18&&m->accents[0]==1&&m->accents[1]==1);
    int heavyVoices=0;
    for(const auto& v:m->voices)heavyVoices+=v.id==31;
    assert(heavyVoices==1);
    m=std::make_unique<CloseFoley>();
    assert(m->load(bank.data(),int(bank.size())));
    g.b.move=Slash;g.a.lastZone=Arm;g.blocks=0;g.swishes=0;
    float speed=0;
    PCM tail(48000*3);
    for(int i=0;i<5;++i){
        m->trigger(g,false,false,false);
        int fresh=0;
        for(const auto& v:m->voices)if(v.id==24){
            ++fresh;
            if(i)assert(std::abs(speed-v.rate)>.05f);
            speed=v.rate;
        }
        assert(fresh==1);
        m->render(tail.data(),int(tail.size()/2),0,false,Fight,false,false);
    }
}
int main(){
    std::setvbuf(stdout,nullptr,_IONBF,0);
    std::ifstream file("Source/Studio/Foley/Close.fol",std::ios::binary);
    const Bank bank(std::istreambuf_iterator<char>(file),{});
    assert(!bank.empty());
    impactColour(bank);
    seats(bank);thunder(bank);thunder({});
    auto m=std::make_unique<CloseFoley>();
    assert(m->load(bank.data(),int(bank.size())));
    Game g;
    CrowdWave w;
    g.contacts=1;
    m->listen(g,w,1.f/60,{},{1,0},false);
    m->trigger(g,false,false,false);
    assert(m->issued==4);
    g.a.hp=0;
    m->listen(g,w,1.f/60,{},{1,0},false);
    for(const auto& v:m->voices)assert(v.id<28||v.id>30);
    const int reference=breaths(bank,30,6.44f);
    assert(reference>3&&reference==breaths(bank,60,6.44f)&&reference==breaths(bank,120,6.44f));
    assert(breaths(bank,60,0)==0);
    std::printf("30/60/120 Hz: %d recorded sprint breaths, zero at rest and after knockout\n",reference);
}
