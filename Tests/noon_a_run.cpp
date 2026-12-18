#include "../Source/BBAEBIUS/Duel.h"
#include "../Source/BBAEBIUS/BossEntrance.h"
#include <cassert>
#include <cstdio>
using namespace Sand;
int main(){
    Game g;g.field=true;g.extendedStory=true;g.selectSeries(Series::Story);
    int bosses=0;
    for(int i=1;i<=NoonLength;++i){
        auto card=storyFixture(i);
        assert(g.level==i&&g.phase==Fight&&g.card.stage==card.stage&&g.card.bout==card.bout);
        assert(g.b.school==card.school&&g.b.rank==card.rank&&g.style()==storyStyle(i)&&g.style()<5);
        assert(g.card.teams()==(i==7)&&g.card.bridge()==(i==8));
        BossEntrance entrance;
        if(entrance.begin(g,false)){++bosses;entrance.advance(.01f,true,false);}
        for(auto& lane:g.lanes)if(g.card.teams())lane.rival.finish(Condition::Incapacitated);
        g.b.finish(Condition::Incapacitated);g.tick(.01f,0);
        assert(g.phase==(i==NoonLength?Champion:Reward));
        const int gold=g.purse.gold;
        for(int j=0;j<12;++j)g.tick(.1f,0);
        assert(g.purse.gold==gold);
        if(i<NoonLength)assert(g.leaveArmory());
    }
    assert(bosses==8&&g.purse.gold==2840);
    g.tick(.02f,ContinueRun);assert(g.phase==Reward&&g.series==Series::Infinite);
    assert(g.leaveArmory()&&g.level==19&&g.style()<5);
    printf("10 stages / 18 bouts / %d bosses / %d gold / endless 19 OK\n",bosses,g.purse.gold);
}
