#pragma once
#include "ManeRain.h"
#include "MountStride.h"
#include "ReinTension.h"

namespace Sand {
// Presentation only. No second movement integrator, hoof audio or ground stamps.
struct HorsePresentation {
    MountStride stride;
    ManeRain weather;
    ReinTension reins;
    float phase=0;

    void reset(){
        stride.reset();
        weather.reset();
        reins.reset();
        phase=0;
    }

    void advance(const Climate& sky,V forward,float speed,float dt){
        if(!(dt>0&&dt<=60)||!std::isfinite(speed))return;
        // The Studio gallop has a fixed lead. Mirroring only the simulated
        // feet would disagree with the four actual hoof sockets used by tracks.
        stride.step(dt,speed,false,[](MountStride::Event){});
        // Use the same world wind as the flowers in Terraces.h. Mounted bouts
        // are outdoors. A parked horse remains exposed even while stationary.
        const V wind=V{1,.45f,0}*(.35f+3.f*sky.rain+.4f*sky.snow);
        const float sun=sky.sky==Climate::Clear?cap(1-sky.rain-sky.snow):0;
        weather.step(dt,{speed,dot(wind,forward),dot(wind,forward.right()),
                         sky.rain,sky.snow,sun,0,sky.sky==Climate::Winter?0.f:1.f});
    }

    // Existing asset order: Idle, Walk, Trot, Gallop, Graze, Rear.
    int clip(bool mounted,float recoil)const{
        if(!mounted)return 4;
        using Gait=MountStride::Gait;
        switch(stride.state().gait){
        case Gait::Walk:return 1;
        case Gait::Trot:return 2;
        case Gait::Canter:case Gait::Gallop:return 3;
        default:return recoil>.1f?5:0;
        }
    }
    float sample(int action,float dt,float duration){
        if(!(dt>0&&dt<=60&&duration>0)||!std::isfinite(duration))return phase;
        if(action>=1&&action<=3)phase=float(stride.state().cycle);
        else phase=fmodf(phase+dt/duration,1.f);
        if(phase>=1.f)phase=0;
        return phase;
    }

    // Warhorse.glb, Leather_Dark: each rein already has 272 vertices.
    // Both ends are skinned, from the saddle pommel (Chest) to the bit (Head).
    // Use those endpoints instead of rendering duplicate lines to armed hands.
    static constexpr float lineLength=1.372f;
    static constexpr V pommel(bool left){return {.162f,left?-.03645f:.03645f,1.84399f};}
    static constexpr V bit(bool left){return {1.39860f,left?-.06788f:.06788f,1.57553f};}
    float allowance(V leftBase,V leftBit,V rightBase,V rightBit,
                    V lower,V upper,float yaw){
        if(!std::isfinite(yaw)||!((upper-lower).len()>.1f))return 1;
        const auto valid=[](V a,V b){
            const float d=(a-b).len();
            return d>.3f&&d<2.5f;
        };
        if(!valid(leftBase,leftBit)||!valid(rightBase,rightBit))return 1;
        const auto& pair=reins.step({leftBase,leftBit,lineLength,true},{rightBase,rightBit,lineLength,true},
                                    {lower,upper,.16f},yaw,true);
        if(pair.left.obstructed||pair.right.obstructed)return 1;
        // Only limit the extra procedural neck turn when the authored tack
        // is already stretched. Never add another turn or force to the horse.
        const float excess=fmaxf(pair.left.shortfall,pair.right.shortfall);
        const float t=cap((excess-.01f)/.12f);
        return 1-.36f*t*t*(3-2*t);
    }

    struct Fibre {
        float wet=0,snow=0;
        V offset{}; // forward, right, up in centimetres
    };
    static Fibre crest(const ManeRain::Coat& coat,float x,float u,float side,
                       float length,float time){
        const auto interpolate=[&](float a,float b){return a+(b-a)*x;};
        const auto& a=coat.root;
        const auto& b=coat.tip;
        const float clump=interpolate(a.clump,b.clump);
        const float sag=interpolate(a.sag,b.sag);
        const float rebound=interpolate(a.rebound,b.rebound);
        const float trail=interpolate(a.trail,b.trail);
        const float sway=interpolate(a.sway,b.sway);
        const float back=x*(5+14*trail+3*rebound*sinf(time*5+u*12));
        const float across=x*(side*(10-2.8f*clump)+2.6f*sinf(52*u)+sinf(505*u)*(1-clump)+7*sway);
        const float height=sinf(x*3.14159265f)*6*(1-sag)-x*length*(1+.12f*sag);
        return {interpolate(a.wet,b.wet),interpolate(a.powder,b.powder),{-back,across,height}};
    }
};
} // namespace Sand
