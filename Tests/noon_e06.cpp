#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>

using namespace Sand;
int main(){
    static_assert(StoryLength==10&&NoonLength==18);
    constexpr int counts[]={2,2,2,2,1,2,2,1,2,2};
    int number=0,bosses=0,finals=0;
    Game g;g.selectSeries(Series::Story);
    for(int stage=1;stage<=10;stage++){
        for(int bout=1;bout<=counts[stage-1];bout++){
            int level=++number;
            Encounter e=storyFixture(level);
            assert(e.stage==stage&&e.bout==bout&&storyBoss(level)==(bout==2));
            assert(e.rank>=1&&e.rank<=5&&storyStyle(level)>=0&&storyStyle(level)<5);
            assert(e.teams()==(level==7)&&e.bridge()==(level==8));
            assert(e.mounted()==e.teams());
            if(storyBoss(level)){
                ++bosses;
                assert(e.rank>storyFixture(level-1).rank);
                if(level<=4)assert(e.rank==2);
            }else if(level>1&&storyBoss(level-1)){
                assert(e.rank<storyFixture(level-1).rank);
            }
            if(storyFinale(level))++finals;
            g.level=level;g.card=e;g.prepareCard();
            assert(g.b.rank==e.rank&&g.b.school==e.school);
            assert(g.standing(true)==(level==7?5:1)&&g.standing(false)==g.standing(true));
            if(level==8)assert(g.a.p.z==DeckZ&&g.b.p.z==DeckZ);
        }
    }
    assert(number==18&&bosses==8&&finals==1&&storyFinale(18));
    assert(storyFixture(9).rank==3&&storyFixture(14).rank==3);
    assert(!storyBoss(0)&&!storyBoss(19)&&!storyFinale(19));
    assert(storyFixture(-1).stage==1&&storyFixture(19).stage==10);
    assert(fixture(Series::Story,18).stage==5);
    for(int i=1;i<120;i++){
        const auto c=fixture(Series::Classic,i),e=fixture(Series::Infinite,i);
        assert(!c.ranked()&&e.prestige==(i>10?i-10:0));
        assert((e.school==School::Slinger)==(i>=11&&(i-11)%6==0));
    }
    puts("10 stages, 18 bouts, 8 bosses, 5v5 then bridge, one finale, classic/endless OK");
}
