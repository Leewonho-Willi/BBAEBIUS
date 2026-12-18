#pragma once
#include "ArenaSurface.h"
#include "SandTrace.h"
#include "SandWake.h"
#include <optional>

namespace Sand {
// Visual adapter. One coarse water/compaction field per active sand arena,
// one sliding history per sole or hoof. Only SandTrace writes to TrackMap.
class SurfaceContact {
public:
    static constexpr int HoofStart=20, Slots=24;
    struct Mark {
        SandTrace::Print print{};
        bool landing=false;
    };
    void reset(){
        field.reset();
        feet={};
        age=dt=0;
    }
    void begin(const Climate& sky,float seconds){
        dt=seconds>0&&seconds<=1?seconds:0;
        if(!dt)return;
        if(!field)field.emplace();
        for(auto& foot:feet){
            if(!foot.visited||dt>.15f)foot={};
            foot.visited=false;
        }
        field->advance(dt,sky.rain,sky.snow);
        age=fminf(4,age+dt);
        rainwater=sky.water;
        ice=sky.ice;
        snow=sky.snow;
    }
    ArenaSurface::Sample surface(V p)const{
        return field?field->sample(p.x,p.y):ArenaSurface::Sample{};
    }

    // Metres throughout, until emitting the centimetre-space print. Airborne
    // samples retain vertical velocity. Missing/replaced limbs release the slot.
    std::optional<Mark> step(int id,V p,V forward,bool valid,bool pressed,float strength){
        if(!field||!dt||id<0||id>=Slots)return {};
        auto& foot=feet[id];
        forward.z=0;
        if(!valid||!finite(p)||!finite(forward)||!(forward.len()>.001f)){
            foot={};
            return {};
        }
        if(foot.visited)return {};
        if(foot.tracked&&(p-foot.previous).len()>1.3f)foot={};
        const V velocity=foot.tracked?(p-foot.previous)*(1.f/dt):V{};
        foot.previous=p;foot.tracked=foot.visited=true;
        if(!pressed||!(strength>0)){
            foot.planted=false;
            foot.wake.step(dt,{});
            foot.transport={};foot.time=0;
            return {};
        }
        const bool drag=foot.planted, hoof=id>=HoofStart;
        const auto soil=surface(p);
        const float packed=cap(soil.depthMm()/30);
        // A bout can start with an already wet or frozen floor. Blend into
        // the local water field as it fills, without adding two rain values.
        const float wet=cap(rainwater+(soil.water-rainwater)*age*.25f);
        const float glaze=cap(fmaxf(ice,soil.ice));
        const float powder=cap(snow*(1-.65f*packed));
        const auto spray=foot.wake.step(dt,{velocity,Up,strength,wet,powder,glaze,0,hoof});
        // Use transport even when fractional grains haven't reached one.
        // Existing Afterglow owns visible dust. Never emit another particle.
        const auto& material=spray.material;
        const V bare=mix(material[SandWake::Dust].velocity,material[SandWake::Mud].velocity,wet);
        const V frozen=mix(bare,material[SandWake::Chips].velocity,glaze);
        const V flow=mix(frozen,material[SandWake::Powder].velocity,powder);
        if(flow.z>0){
            foot.transport=foot.transport+flow*dt;
            foot.time+=dt;
        }
        V travel=p-foot.mark;travel.z=0;
        if(drag&&dot(travel,travel)<.11f*.11f)return {};

        V heading=forward.unit();
        V motion=foot.time>0?foot.transport*(1.f/foot.time):V{};
        const float lift=cap(motion.z/2);
        if(drag){
            motion.z=0;
            // Follow the displaced grains on a turn. Always keep the rut
            // aligned with the actual slide rather than the toe direction.
            heading=(travel.unit()+motion.unit()*.65f).unit();
        }else field->stamp(p.x,p.y,hoof?ArenaSurface::Contact::Hoof:ArenaSurface::Contact::Foot);
        foot.mark=p;foot.planted=true;
        foot.transport={};foot.time=0;
        const float give=(1+.19f*wet+.13f*powder)*(1-.59f*glaze)*(1-.32f*packed);
        const float impulse=drag?.38f+.15f*lift:1+(spray.landing?.15f*lift:0);
        return Mark{{hoof?SandTrace::Hoof:drag?SandTrace::Skid:SandTrace::Sole,
                 100*p.x,100*p.y,heading.x,heading.y,cap(strength*give*impulse,0,1.24f),
                 0,id%2?1.f:-1.f},!drag};
    }
private:
    struct Foot {
        SandWake wake;
        V previous{},mark{},transport{};
        float time=0;
        bool planted=false,tracked=false,visited=false;
    };
    std::array<Foot,Slots> feet{};
    std::optional<ArenaSurface> field;
    float age=0,dt=0,rainwater=0,ice=0,snow=0;
    static bool finite(V p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);}
};
} // namespace Sand
