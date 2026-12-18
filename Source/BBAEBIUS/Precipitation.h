#pragma once
#include "StormPath.h"

namespace Sand {
// Advect a heavier shower through the existing 4,600 weather sprites. The
// base layer keeps a storm visible between bands while Climate still wets the
// whole arena. This class never advances Climate, lightning or the game RNG.
class Precipitation {
public:
    enum Drop { Rain, Sleet, Snow };
    struct Local { float amount=0,splash=0; };
    void advance(unsigned bout,bool entrance,const Climate& sky,float dt,float sailHeight){
        constexpr V direction={1,.45f,0};
        if(!started||bout!=last){
            started=true;last=bout;
            path.reset(bout,direction);
            // The source band starts 158-190 m upwind. The season may
            // already be in progress when the arena is first revealed.
            path.advance(132,direction.unit());
        }
        gate=entrance;
        clew=sailHeight;
        const float total=cap(sky.rain)+cap(sky.snow);
        const float cold=total>0?cap(sky.snow)/total:0;
        sleet=4*cold*(1-cold);
        snow=(1-sleet)*cold;
        strength=cap(total);
        if(dt>0&&dt<=1)path.advance(dt,direction*(.35f+3*sky.rain+.4f*sky.snow));
    }
    // The enclosed contract room precedes construction of the west gate.
    // Keep the outdoor sky and light response, but no sprites over the desk.
    static bool showSprites(bool court,float storm,bool flash){
        return !court&&(storm>=.01f||flash);
    }
    Drop kind(float seed)const{
        return seed<snow?Snow:seed<snow+sleet?Sleet:Rain;
    }
    Local sample(V p,const Climate& sky)const{
        if(!strength)return {};
        // Velarium.h and Colosseum.inl pin the cloth to radii 136-166 m.
        const float radius=sqrtf(p.x*p.x+p.y*p.y);
        StormPath::Eaves canopy{136,136,30,clew+4.5f*cap((radius-136)/30),.6f};
        const auto local=path.sample(p,sky,canopy);
        const float exposed=gate?1-vault(p):1;
        const float overcast=.62f*strength*(1-local.cover);
        const float shower=.38f*(local.rain+local.sleet+local.snow);
        const float splash=overcast*(1-snow-.5f*sleet)+.38f*(local.rain+.5f*local.sleet);
        return {cap(exposed*(overcast+shower)),cap(exposed*splash)};
    }
private:
    StormPath path{0};
    bool started=false,gate=false;
    unsigned last=0;
    float strength=0,snow=0,sleet=0,clew=0;
    static float vault(V p){
        // WestGate.inl builds two arches and the taller grille housing.
        using Door=ArenaStory::Entry;
        const float inset=fminf(fminf(p.x+119.f,Door::Front-p.x),Door::Width-fabsf(p.y));
        if(inset<=-.16f)return 0;
        const float arch=sqrtf(fmaxf(0,sq(3.38f)-sq(p.y)));
        const float z=fabsf(p.x-Door::Door)<.84f?9.56f:(p.x<Door::Door?2.85f:5.f)+arch;
        return Door::ease((inset+.16f)/.32f)*Door::ease((z-p.z)/.22f);
    }
};
} // namespace Sand
