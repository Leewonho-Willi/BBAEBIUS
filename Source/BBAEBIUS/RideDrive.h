#pragma once
#include "RiderBalance.h"

namespace Sand {
// Components are measured in centimetres on the Studio War Horse and the
// 65-bone rider. GroundPose's leather sole extends below the old bare foot.
struct SaddleFit {
    static constexpr float Shortening=11.25f;
    static constexpr float Origin=72.f, Tread=82.4f;
    static constexpr float Toe=9.25f, Depth=12.48f;
    // Earlier Studio packs have fixed leathers. Sit a little lower and
    // rotate the boot onto the original bar without stretching the leg.
    static float hip(bool adjustable){return adjustable?100.7f:98.4f;}
    static float pitch(bool adjustable){return adjustable?.047f:.38f;}
    static float lift(bool adjustable){return adjustable?Shortening:0.f;}
};

// A frame of game input. Evaluate only after the horse animation has
// finished so the pelvis and both boots see the very same contact sample.
struct RideDrive {
    struct Direction {float x=0,y=0;};
    Direction face,stride;
    float hp=0,dt=0,speed=0,phase=0;
    bool mounted=false,reset=false;
    RiderPose evaluate(RiderBalance& body,const SaddleMotion* support=nullptr)const{
        if(reset)body.reset();
        return body.follow(*this,dt,phase,support);
    }
};
}
