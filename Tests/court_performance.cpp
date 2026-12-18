#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>
#include "../Source/BBAEBIUS/CourtPerformance.h"

namespace {
using namespace Sand;
using namespace CourtAct;
static V rotate(V p,float yaw){
    const V front=dir(yaw);
    return front*p.x+front.right()*p.y+Up*p.z;
}

void heldItems(){
    for(bool left:{false,true})for(float yaw:{0.f,.78f,2.35f,3.14f}){
        const float side=left?-1.f:1.f;
        // SK_Minwoo component-space bind transforms from RIG 6..8 and 13..15.
        WeaponGrip::Arm hand{};
        hand.shoulder=rotate({.004f,side*.239f,1.349f},yaw);
        hand.elbow=rotate({-.033f,side*.321f,1.052f},yaw);
        hand.wrist=rotate({.089f,side*.343f,.761f},yaw);
        hand.palmOffset=rotate(palm(left),yaw);
        const V centre=hand.wrist+rotate({.04f,left?0.f:-.02f,-.05f},yaw);
        const V axis=rotate(left?V{0,1,0}:Up,yaw);
        const V expected=hand.wrist+hand.palmOffset;
        const auto corrected=grip(hand,centre,axis,left);
        assert(corrected.accepted&&corrected.remaining<=.003f);
        assert((corrected.origin-expected).len()<=.003f);
        const auto next=grip(hand,corrected.origin,axis,left);
        assert(next.accepted&&(corrected.origin-next.origin).len()<.0001f);
        assert(!grip(hand,centre,{},left).accepted);
        assert(!grip(hand,centre+Up,axis,left).accepted);
        assert(!grip(hand,centre,{0,std::numeric_limits<float>::infinity(),0},left).accepted);
        hand.available=false;
        assert(!grip(hand,centre,axis,left).accepted);
        hand.available=true;
        hand.elbow=hand.shoulder;
        assert(!grip(hand,centre,axis,left).accepted);
    }
}

void speaking(){
    using Shot=StoryEntrance::Shot;
    assert(speech(Shot::King,.78f,false)>.3f);
    assert(speech(Shot::King,.78f,true)==0);
    assert(speech(Shot::Oath,StoryEntrance::Answer+.45f,true)>.3f);
    assert(speech(Shot::Oath,StoryEntrance::Answer+.45f,false)==0);
    assert(speech(Shot::Play,0,true)==0&&speech(Shot::Seal,8.2f,false)==0);

    Fighter actor{};
    Expression resting,active;
    resting.reset(4);active.reset(4);
    auto quiet=resting.update(actor,1.f/60,0);
    auto opening=active.update(actor,1.f/60,.32f);
    assert(opening.jawOpen>quiet.jawOpen+.3f);
    assert(active.update(actor,0,0).jawOpen==opening.jawOpen);
    actor.flash=.19f;
    const auto struck=active.update(actor,1.f/60,0);
    assert(struck.cheek>opening.cheek);
    FacePose relaxed;
    for(int i=0;i<60;++i)relaxed=active.update(actor,1.f/60,0);
    assert(relaxed.cheek<struck.cheek*.1f); // no repeated impact from a held flash
    actor.headLost=true;
    assert(active.update(actor,1.f/60,1).jawOpen==relaxed.jawOpen);
    actor.headLost=false;
    assert(active.update(actor,1.f/60,1).jawOpen==relaxed.jawOpen);
    active.reset(1);
    actor.flash=0;
    auto fresh=active.update(actor,1.f/60,.35f);
    assert(fresh.jawOpen>.35f);
    actor.hp=0;
    assert(active.update(actor,1.f/60,0).jawOpen==fresh.jawOpen);
}

void portraits(){
    // The royal portrait has a 5.56 cm distance from mouth centre to chin.
    const Portrait shape{-.02655f,-.0822f};
    assert(shape.valid()&&!Portrait{}.valid());
    const float nose=shape.weight({.133f,0,.003f});
    const float chin=shape.weight({.096f,0,-.0822f});
    const float back=shape.weight({-.1f,0,-.05f});
    assert(nose==0&&back==0&&chin>.95f);
    FacePose face{};
    assert(Portrait::offset(chin,face).len()==0);
    face.jawOpen=1;
    const V delta=Portrait::offset(chin,face);
    assert(delta.x<0&&delta.z<0&&delta.len()<.01f);
    assert(Portrait::offset(back,face).len()==0);
    // The corrected normal stays perpendicular to a displaced tangent.
    const V p{.043f,0,-.031f},normal{1,0,0};
    auto warp=[&](V point){return point+Portrait::offset(shape.weight(point),face);};
    const V tangent=(warp(p+Up*.0001f)-warp(p-Up*.0001f)).unit();
    assert(fabsf(dot((normal+shape.normalDelta(p,normal)).unit(),tangent))<.0004f);
    assert(shape.normalDelta({0,0,.07f},normal).len()==0);
}
}

int main(){
    heldItems();speaking();portraits();
    puts("Court grip fit, speech timing, impact, death and portrait limits OK.");
}
