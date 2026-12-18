#include "../Source/BBAEBIUS/ArmorerGoods.h"
#include "../Source/BBAEBIUS/ArmoryVisit.h"
#include <cassert>
#include <cstdio>

using namespace Sand;
using Visit=Shop::Visit;

// Compare the loaded and empty grips at exactly the same tray X and breath.
int main(){
    Mesh full,empty;
    Shop::hands(full,0,1,0,0,Shop::HalfWidth);
    Shop::hands(empty,0,.48f/.97f,1,0,Shop::HalfWidth);
    assert(full.size==empty.size);
    float arc=0;
    for(int i=0;i<full.size;i++){
        const V p=full.data[i].p,q=empty.data[i].p;
        if(p.x>.16f&&p.x<.34f)arc=fmaxf(arc,(p-q).len());
        if(p.z<1.05f&&fabsf(p.y)<Shop::HalfWidth+.0004f)assert((p-q).len()<.0005f);
    }
    std::printf("Return arc %.2f mm\n",arc*1000);std::fflush(stdout);
    assert(arc>.010f&&arc<.060f);
    for(int hz:{10,30,60,120}){
        Game g;g.selectSeries(Series::Story);g.restart();
        g.b.hp=0;g.tick(.01f,0);
        for(int i=0;i<=hz;i++)g.tick(1.f/hz,0);
        Visit v;v.begin(g,0);v.position={-1.8f,0,0};
        int coins=0,takes=0;
        for(int i=0;i<4*hz;i++){
            const bool pay=i>=hz;
            v.advance(g,1.f/hz,i==0||pay?Shove:0);
            if(v.cue==Visit::Coins){++coins;assert(i==hz&&v.sold&&v.push==0);}
            if(v.cue==Visit::Take){++takes;assert(v.lift>0&&v.push==1&&coins==1);}
            if(!v.reach)continue;
            empty.size=0;
            Shop::hands(empty,v.age,v.reach,v.push,0,Shop::HalfWidth);
            assert(empty.size==full.size);
            for(int j=0;j<empty.size;j+=3){
                auto* a=empty.data+j;
                V n=cross(a[1].p-a[0].p,a[2].p-a[0].p);
                float y=2,z=2,x=2;
                for(int k=0;k<3;k++){
                    auto p=a[k].p;
                    assert(dot(a[k].n,n)>0&&p.z>1.025f&&p.z<1.55f&&fabsf(p.y)<1.15f);
                    y=fminf(y,fabsf(p.y));z=fminf(z,p.z);
                    x=fminf(x,p.x-Shop::trayX(v.reach,v.push));
                }
                assert(x>.191f||y>Shop::HalfWidth+.0001f||z>Shop::Pad+.0001f);
            }
        }
        assert(coins==1&&takes==1&&v.stage==Visit::Explore);
    }
    std::printf("%d vertices, 4 rates, coin/take/withdraw OK\n",full.size);
}
