#pragma once
#include "BodyReaction.h"

namespace Sand {

// Presentation only. No input, attack, cooldown or damage decisions.
struct LandingPose {
    struct Limb {
        V wrist{}; // component-space centimetres, like the existing arm IK
        float reach=0,thigh=0,knee=0,ankle=0;
    } side[2]; // left, right
    float shift=0,lift=0;
    SupportPose load;
};

class LandingMotion {
    RecoverySupport recovery;
    int sequence=-1;
    float lastAge=0,remainder=0;
public:
    LandingPose sample(const BodyReaction& body,float measured){
        LandingPose result;
        const auto& in=body.support;
        if(!body.active||!in.active||(!body.low&&!body.oneLeg)){
            *this={};
            return result;
        }
        // A long crawl settles to a fixed load. Bound catch-up after a
        // camera cut. Re-evaluating the same physics sample advances nothing.
        if(!in.grounded||sequence!=body.sequence||body.groundAge<lastAge){
            recovery.reset();lastAge=remainder=0;sequence=body.sequence;
        }
        remainder+=cap(body.groundAge-lastAge,0,2);
        lastAge=body.groundAge;
        constexpr float step=1.f/120;
        while(remainder>=step){recovery.update(step,in);remainder-=step;}
        auto& load=result.load;
        load=recovery.update(0,in); // release a lost support even on a paused frame
        if(!body.low)return result;
        const float free=1-cap(measured);
        for(int i=0;i<2;++i){
            const auto& w=load.side[i];
            const auto& limb=in.usable[i];
            auto& p=result.side[i];
            const float sign=i?1.f:-1.f;
            const float stride=body.pull*sign;
            if(limb.palm){
                const float brace=i?body.braceRight:body.braceLeft;
                const float lead=body.settled;
                // The persistent prone pose faces forward even after a
                // backward fall. Never drag a wrist through the torso.
                const bool prone=!in.usable[0].sole||!in.usable[1].sole;
                const float x=prone?38.f:in.orientation==2?-38.f:in.orientation>=3?0.f:38.f;
                const float span=i&&!body.shieldArm?.61f:1.f;
                p.wrist={x+(46.f-14.f*stride-x)*lead,sign*(35.f-10.f*lead)*span,
                         i?12.f:body.leftHeight};
                // The arm leads the fall. On the ground let B2 transfer the
                // load back gradually after a swing or guard is released.
                // Once prone, knees or torso take the rest. A full reach
                // needs only 45% of the initial landing load across the arms.
                const float share=in.usable[1-i].palm?.5f:1.f;
                const float carry=cap(w.palm/(share*(1.f-.55f*lead)));
                const float transfer=cap(body.groundAge*5.f);
                p.reach=free*(brace+(1.f-brace)*lead)*(1-transfer*(1-carry));
            }
            if(limb.knee){
                p.thigh=-.42f*w.knee+.14f*stride;
                p.knee=.82f*w.knee-.09f*stride;
                if(limb.sole)p.ankle=-.32f*w.knee+.17f*w.sole;
            }
            result.shift+=sign*(w.palm+w.knee+w.sole)*5.f;
        }
        result.lift=1.5f*body.pull+2*(load.side[0].knee+load.side[1].knee)-2.5f*load.torso;
        return result;
    }
};

} // namespace Sand
