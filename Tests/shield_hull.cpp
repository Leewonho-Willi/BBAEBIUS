#include "../Source/BBAEBIUS/GladiatorGear.h"
#include "../Source/BBAEBIUS/ShieldHull.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace Sand;

int main(){
    Mesh m;
    ShieldHull hull;
    hull.fit(m);
    assert(hull.points.empty());
    int checked=0;
    float worst=0;
    for(auto kind:{School::Open,School::Murmillo,School::Hoplomachus,School::Secutor,School::Thraex}){
        for(bool distant:{true,false}){
            m.size=0;
            secondaryGear(m,kind,1,distant);
            hull.fit(m);
            assert(!hull.points.empty()&&hull.points.size()<=ShieldHull::Sectors*15+2);
            std::printf("%d %d supports %zu\n",int(kind),int(distant),hull.points.size());
            Dice rng{127711};
            for(int k=0;k<200;k++){
                V up=(dir(Tau*rng.roll())*(rng.roll()+.01f)+Up*(2*rng.roll()-1)).unit();
                float floor=1.e6f;
                for(int q=0;q<m.size;q++)floor=fminf(floor,dot(m.data[q].p,up));
                float gap=hull.minHeight(up)-floor;
                assert(gap>-.00001f&&std::isfinite(gap));
                worst=fmaxf(worst,gap);
                ++checked;
            }
        }
    }
    std::printf("shield support %d orientations, largest omitted rim distance %.3f mm\n",checked,worst*1000);
    assert(worst<.002f);
}
