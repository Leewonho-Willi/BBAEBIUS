#pragma once
#include "FacePerformance.h"
#include "WeaponGrip.h"
#include "StoryEntrance.h"

// Distances in metres, including component-space limb positions.
// Positive Y is the actor's right. The grip runs across the fingers, along hand X.
namespace Sand::CourtAct {
constexpr V palm(bool left){return {.013f,left?.044f:-.044f,-.073f};}
struct Fit {
    V origin{};
    float remaining=0;
    bool accepted=false;
};

// Fit the item to the posed hand. Do not write the arm bones or change the
// weapon direction chosen by combat. The rig has no independent finger bones.
inline Fit grip(WeaponGrip::Arm arm,V centre,V axis,bool left){
    const V natural=arm.wrist+arm.palmOffset;
    if(!arm.available||!(axis.len()>.99f&&axis.len()<1.01f)||
       !(arm.palmOffset.len()>.07f&&arm.palmOffset.len()<.10f)||
       !((natural-centre).len()<=.06f))return {};
    // The shortest shared usable span is 15 cm (inside the round shield posts).
    axis=axis.unit()*.075f;
    const WeaponGrip::Handle handle{centre-axis,centre+axis,.075f,0,left,false};
    WeaponGrip::Arm free{};
    free.available=false;
    const auto pair=WeaponGrip::solve(left?arm:free,left?free:arm,handle,1.f);
    const auto& fit=left?pair.left:pair.right;
    if(!fit.assigned||!(fit.error<=.003f))return {};
    // The solver reports the wrist that would meet the current handle.
    // Apply the opposite correction to the prop and keep the authored pose.
    const V aligned=centre+(arm.wrist-fit.pose.wrist);
    const float gap=(aligned-natural).len();
    if(!(gap<=.003f))return {};
    return {aligned,gap,true};
}

// Authored speech accents follow the two captions. They time the jaw only,
// without assuming there is a phoneme track in the opening movie.
inline float speech(StoryEntrance::Shot shot,float time,bool hero){
    using Shot=StoryEntrance::Shot;
    if((hero&&shot!=Shot::Oath)||(!hero&&shot!=Shot::King))return 0;
    const float t=time-(hero?StoryEntrance::Answer:0.f);
    const auto hit=[&](float at,float span){
        const float x=cap(1-fabsf(t-at)/span);
        return x*x*(3-2*x);
    };
    if(hero)return .33f*hit(.45f,.22f)+.23f*hit(.82f,.19f)+.19f*hit(1.07f,.18f)+
                   .30f*hit(1.55f,.19f)+.25f*hit(1.93f,.22f)+.28f*hit(2.28f,.20f)+
                   .23f*hit(2.59f,.18f)+.19f*hit(2.93f,.22f);
    return .25f*hit(.42f,.20f)+.35f*hit(.78f,.24f)+.23f*hit(1.17f,.19f)+
           .34f*hit(1.51f,.24f)+.32f*hit(2.03f,.24f)+.24f*hit(2.40f,.16f)+
           .28f*hit(2.70f,.22f)+.32f*hit(3.04f,.20f)+.25f*hit(3.37f,.21f);
}

class Expression {
    FacePerformance face;
    float lastFlash=0;
    FacePose result{};
    bool stopped=false;
public:
    void reset(unsigned variant){
        face.reset(variant);
        result={};
        lastFlash=0;
        stopped=false;
    }
    FacePose update(const Fighter& actor,float dt,float dialogue){
        if(actor.hp<=0||actor.headLost)stopped=true;
        if(stopped||!(dt>0)||!std::isfinite(dt))return result;
        FaceInput input{};
        input.effort=cap(actor.speed*.12f+actor.charging*.5f+actor.swing*.3f);
        input.airHunger=cap(1-actor.breath*.01f+.25f*actor.lung);
        input.cold=cap(1-actor.warmth*.01f);
        input.windup=cap(actor.charging+fmaxf(0,actor.swing-.38f)/fmaxf(.01f,actor.wind));
        input.parry=cap(actor.parry*7+actor.recoil*2);
        // flash decays over multiple frames; only its leading edge is an impact.
        input.impact=actor.flash>lastFlash?cap(actor.flash*5.f):0.f;
        lastFlash=actor.flash;
        result=face.update(dt,input);
        result.jawOpen=cap(result.jawOpen+cap(dialogue));
        return result;
    }
};

// The first 478 portrait points are the landmarks emitted by SculptFaces.py.
// The rear skull rings, hair and crown must not follow jaw motion. The original
// texture does not contain an open mouth. Keep displacement small and smooth.
struct Portrait {
    float lip=0,chin=0;
    bool valid()const{return lip-chin>.03f&&lip-chin<.09f;}
    static float ramp(float x){x=cap(x);return x*x*(3-2*x);}
    float weight(V p)const{
        if(!valid())return 0;
        const float jaw=ramp((lip+.009f-p.z)/((lip-chin)*.52f));
        return jaw*ramp((p.x-.016f)/.051f);
    }
    // The jaw warp has the form p' = p + delta * weight(p). Its cofactor
    // transforms normals with the same pose, without rebuilding triangle lists.
    V normalDelta(V p,V normal)const{
        if(!valid())return {};
        const float span=(lip-chin)*.52f;
        const float x=cap((p.x-.016f)/.051f),z=cap((lip+.009f-p.z)/span);
        const V gradient={6*x*(1-x)*ramp(z)/.051f,0,-6*z*(1-z)*ramp(x)/span};
        return normal*dot(gradient,travel)-gradient*dot(normal,travel);
    }
    static constexpr V travel={-.0018f,0,-.0082f};
    static V offset(float influence,const FacePose& pose){
        // Retract the lower jaw as it drops. At maximum effort the chin moves
        // less than a centimetre, leaving the neck and armour unchanged.
        const float open=cap(pose.jawOpen)*cap(influence);
        return travel*open;
    }
};
} // namespace Sand::CourtAct
