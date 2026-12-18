#pragma once
#include <cmath>

namespace Sand {
// Original D-minor cue, in milliseconds on the StoryEntrance clock. A held
// open fifth and overlapping plucked notes leave the centre free for speech.
// No allocation, file access, shared RNG or dependence on the render block size.
struct EntryMusic {
    static constexpr int Rate=24000;
    struct Tone {
        double s=0,c=1,ds=0,dc=1;
        float envelope=0,level=0,attack=0,decay=0,edge=0;
        void strike(float hz,float volume,bool pluck){
            const double angle=6.283185307179586*hz/Rate;
            ds=std::sin(angle);dc=std::cos(angle);
            s=0;c=1;
            level=volume;envelope=0;
            attack=pluck?.0065f:.00035f;
            decay=pluck?.99988f:.999995f;
            edge=pluck?.42f:.24f;
        }
        float sample(float air){
            if(level<.000001f&&envelope<.000001f)return 0;
            const double old=s;
            s=s*dc+c*ds;c=c*dc-old*ds;
            envelope+=attack*(level-envelope);
            level*=decay;
            const float a=float(s),b=float(c);
            const float bow=1.f+air*.025f;
            return bow*envelope*a*(1+2*edge*b+.15f*(3-4*a*a));
        }
    };
    struct Chord {int ms;float root,fifth,third;};
    struct Note {int ms;float hz,level;};
    inline static constexpr Chord chords[]={
        {0,73.42f,110.05f,174.61f},{3700,87.31f,130.86f,220.00f},
        {7080,73.42f,110.05f,146.83f},{9380,65.41f,98.06f,164.81f},
        {11650,98.00f,146.92f,196.00f},{14130,73.42f,110.05f,174.61f},
        {16300,87.31f,130.86f,220.00f},{18480,82.41f,123.53f,196.00f},
        {21320,98.00f,146.92f,233.08f},{24160,73.42f,110.05f,146.83f}
    };
    inline static constexpr Note notes[]={
        {240,293.66f,.13f},{1340,220,.11f},{2460,261.63f,.10f},{3250,220,.08f},
        {3940,349.23f,.14f},{5030,329.63f,.11f},{6160,293.66f,.13f},{7150,220,.09f},
        {8670,146.83f,.12f},{9590,196,.14f},{10320,261.63f,.11f},{11280,293.66f,.13f},
        {14580,220,.10f},{15830,293.66f,.14f},{16930,349.23f,.14f},{17900,392,.11f},
        {18630,329.63f,.13f},{19940,246.94f,.12f},{20680,293.66f,.09f},
        {21500,392,.14f},{22760,349.23f,.12f},{23440,293.66f,.10f},
        {24350,220,.13f},{25640,146.83f,.11f}
    };
    Tone drone[2][3],lyre[4];
    int position=0,chord=0,note=0;
    bool active=false;
    float gain=0;
    void change(){
        const auto& next=chords[chord];
        for(auto& tone:drone[(chord+1)%2])tone.level=0;
        auto& section=drone[chord%2];
        section[0].strike(next.root,.23f,false);
        section[1].strike(next.fifth,.16f,false);
        section[2].strike(next.third,.12f,false);
        ++chord;
    }
    // Let the audio clock run through short tick jitter. Seek immediately on
    // a restart or after a long stall, without replaying the skipped arpeggio.
    bool sync(float seconds){
        if(!(seconds>=0&&seconds<30)){active=false;return false;}
        const int t=int(seconds*Rate);
        if(active&&std::abs(t-position)<Rate/3)return false;
        *this=EntryMusic{};
        active=true;position=t;
        while(chord+1<int(sizeof(chords)/sizeof(*chords))&&chords[chord+1].ms*24<=t)++chord;
        change();
        while(note<int(sizeof(notes)/sizeof(*notes))&&notes[note].ms*24<t)++note;
        return true;
    }
    float sample(float air,bool horn){
        if(!active&&gain==0)return 0;
        if(active){
            if(chord<int(sizeof(chords)/sizeof(*chords))&&position>=chords[chord].ms*24)change();
            if(note<int(sizeof(notes)/sizeof(*notes))&&position>=notes[note].ms*24){
                const auto& key=notes[note];
                lyre[note%4].strike(key.hz,key.level,true);++note;
            }
            if(position<30*Rate)++position;
        }
        // Make room for the seal at 7.99 s and the actual horn signal,
        // even if a hitch shifts the exact start of the latter.
        const bool stamp=position>=7850*24&&position<8350*24;
        const float target=!active||position>=26700*24?0.f:horn?.23f:stamp?.52f:1.f;
        gain+=(target-gain)*(!active?.002f:horn?.0012f:.00022f);
        if(!active&&gain<.00001f){gain=0;return 0;}
        float total=0;
        for(auto& section:drone)for(auto& tone:section)total+=tone.sample(air);
        for(auto& tone:lyre)total+=tone.sample(air);
        return total*gain;
    }
};
} // namespace Sand
