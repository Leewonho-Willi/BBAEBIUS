#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
using namespace Sand;
int main(){
    Game g;g.extendedStory=true;g.selectSeries(Series::Story);
    for(int i=1;i<=NoonLength;++i){
        g.level=i;
        assert(g.finale()==storyFinale(i));
    }
    g.selectSeries(Series::Infinite);g.level=NoonLength;assert(!g.finale());
    g.selectSeries(Series::Classic);g.level=FinalRound;assert(g.finale());
    g.extendedStory=false;g.selectSeries(Series::Story);g.level=StoryLength;assert(g.finale());
    puts("Story length 18, legacy 10, classic and infinite finish gates OK");
}
