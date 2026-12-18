#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <limits>
#include "../Source/BBAEBIUS/FolioControls.h"

namespace {
using namespace Folio;
using Opening=Sand::Prologue;
constexpr Area Play{Opening::X+Opening::W*.5f,Opening::Y+Opening::H*.5f,Opening::W,Opening::H};
struct Button { Area surface; Link action; };
constexpr Button Front[]={
    {Play,Link::Start},{modes[1],Link::InfiniteMode},{modes[2],Link::ClassicMode},{Exit,Link::Exit}
};

void viewport(int w,int h){
    const float scale=w*9<h*16?w/1440.f:h/810.f;
    const float ox=(w-1440*scale)*.5f,oy=(h-810*scale)*.5f;
    auto check=[&](Page page,Area a,Link action){
        for(int i=-1;i<=1;++i)for(int j=-1;j<=1;++j){
            float x=ox+scale*(a.x+i*(a.w*.5f-1));
            float y=oy+scale*(a.y+j*(a.h*.5f-1));
            assert(hit(page,x,y,w,h)==action);
            assert(hit(Page::Outside,x,y,w,h)==Link::NoneHere);
            if(page==Page::Front)assert(Opening::hit(x,y,float(w),float(h))==(action==Link::Start));
        }
    };
    for(auto button:Front)check(Page::Front,button.surface,button.action);
    for(float x:{199.f,278.f,402.f,487.f}){
        assert(hit(Page::Front,ox+x*scale,oy+728.f*scale,w,h)==Link::NoneHere);
        assert(hit(Page::Front,ox+x*scale,oy+768.f*scale,w,h)==Link::NoneHere);
    }
    check(Page::Pause,Resume,Link::Resume);
    check(Page::Pause,Home,Link::Home);
    check(Page::Manual,Close,Link::Resume);
    check(Page::Confirm,Yes,Link::Resume);
    check(Page::Confirm,No,Link::Cancel);
    // Opening the manual or a confirmation does not let clicks fall through.
    for(auto page:{Page::Manual,Page::Pause,Page::Confirm})
        assert(hit(page,ox+Play.x*scale,oy+Play.y*scale,w,h)==Link::NoneHere);
    assert(hit(Page::Front,ox*.5f,oy+Play.y*scale,w,h)==Link::NoneHere);
    assert(hit(Page::Front,ox+Play.x*scale,oy*.5f,w,h)==Link::NoneHere);
}

void menuOwnership(){
    for(int flags=0;flags<16;++flags){
        const bool front=flags&1,pause=flags&2,manual=flags&4,confirm=flags&8;
        assert(menu(true,front,pause,manual,confirm)==Page::Outside);
        const auto page=menu(false,front,pause,manual,confirm);
        if(confirm)assert(page==Page::Confirm);
        else if(manual)assert(page==Page::Manual);
        else if(pause)assert(page==Page::Pause);
        else assert(page==(front?Page::Front:Page::Outside));
    }
    constexpr int light=1,heavy=2,walk=4,attacks=light|heavy;
    for(auto page:{Page::Front,Page::Pause,Page::Confirm,Page::Manual,Page::Crown,Page::Defeat}){
        int held=blocked(page,0,light|walk,attacks);
        assert(held==light);
        held=blocked(Page::Outside,held,light|walk,attacks);
        assert(held==light);
        held=blocked(Page::Outside,held,walk,attacks);
        assert(held==0);
        assert(blocked(Page::Outside,held,light|walk,attacks)==0);
        assert(blocked(page,walk,walk|heavy,attacks)==(walk|heavy));
    }
}
} // namespace

int main(){
    const int screens[][2]={{640,360},{1366,768},{1440,810},{1280,1024},{1920,1200},
                            {2560,1440},{3440,1440},{3840,2160},{5120,1440},{720,1280}};
    for(const auto& screen:screens)viewport(screen[0],screen[1]);
    menuOwnership();
    assert(hit(Page::Front,340,436,0,810)==Link::NoneHere);
    assert(hit(Page::Front,340,436,1440,-1)==Link::NoneHere);
    assert(hit(Page::Front,std::numeric_limits<float>::quiet_NaN(),436,1440,810)==Link::NoneHere);
    assert(hit(Page::Front,340,562,1440,810)==Link::ClassicMode);
    puts("Folio title modes, settings, mouse capture and modal ownership OK (10 viewports).");
}
