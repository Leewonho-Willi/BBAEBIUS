#include "../Source/BBAEBIUS/StoryEntrance.h"
#include "../Source/Studio/Foley/CloseFoley.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
using namespace Sand;

static double take(const std::vector<uint8_t>& bank,int volume,bool music,int frames){
    CloseFoley m;
    assert(m.load(bank.data(),int(bank.size())));
    m.bed.scene(true,-1);
    m.bed.channels(music?100:0,volume);
    std::vector<int16_t> pcm(2*48000);
    m.render(pcm.data(),48000,0,false,Fight,true,false);
    m.play(6,1,.9f,-.5f);
    assert(m.voices[0].cursor==0);
    for(int i=0;i<48000;i+=frames)
        m.render(pcm.data()+2*i,frames,0,false,Fight,false,false);
    assert(m.voices[0].elapsed>0);
    double l=0,r=0;
    for(int i=0;i<48000;i++){
        l+=double(pcm[2*i])*pcm[2*i];
        r+=double(pcm[2*i+1])*pcm[2*i+1];
    }
    if(volume==100)assert(l>r);
    return std::sqrt((l+r)/96000);
}
int main(){
    std::ifstream file("Source/Studio/Foley/Close.fol",std::ios::binary);
    const std::vector<uint8_t> bank(std::istreambuf_iterator<char>(file),{});
    assert(!bank.empty());
    const double full=take(bank,100,false,480);
    const double quiet=take(bank,12,false,480);
    const double silent=take(bank,0,false,480);
    assert(full>10&&quiet>0&&quiet<full*.6&&silent<1);
    assert(std::fabs(full-take(bank,100,true,120))<1);
    std::printf("A03B stereo step RMS full %.2f quiet %.2f off %.3f\n",full,quiet,silent);
}
