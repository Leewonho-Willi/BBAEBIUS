#pragma once
#include <cmath>

// All units are metres and seconds. The camera and player own their rotations.
// Only a walk across the threshold releases the rival. No wall-clock timeout.
namespace ArenaStory {
struct Entry {
    static constexpr float Start=-114.f, Back=-118.8f, Door=-108.f, Front=-105.8f;
    static constexpr float Width=3.35f, OpenTime=1.64f;
    // The two leaves rest along the walls outside the grille. Their handles
    // leave 2.39 m on either side of centre, even after a full quarter turn.
    static constexpr float Oak=-107.3f, Clearance=2.39f, OpenLift=2.30f;
    static constexpr float LeafEnd=Oak+2.42f, Exit=LeafEnd+.43f;
    static float opening(float height){
        return std::isfinite(height)?clamp(height/OpenLift,0,1):0.f;
    }
    bool enabled=false, moving=false, entered=false;
    float clock=0, lift=0, outside=0;
    int links=0, impacts=0;

    void reset(bool play){
        *this=Entry{};
        enabled=play;
    }
    bool holding()const{return enabled&&!entered;}
    static float clamp(float x,float lo,float hi){return x<lo?lo:x>hi?hi:x;}
    static float ease(float t){
        t=clamp(t,0,1);
        return t*t*(3-2*t);
    }
    // A worn groove in the stone catches the counterweight before its last turn.
    void tick(float x,float dt){
        if(!enabled||!(dt>0)||!std::isfinite(dt))return;
        if(!moving&&x>=Start+1.15f)moving=true;
        if(moving&&clock<OpenTime){
            clock=clamp(clock+dt,0,OpenTime);
            lift=4.54f*ease(clock/OpenTime);
            int next=int(lift/.265f);
            if(next>links)links=next;
            if(clock>=OpenTime)++impacts;
        }
        if(x>=Exit&&lift>=OpenLift)entered=true;
        outside=ease((x-Door+3.4f)/7.f);
    }
    void collide(float oldX,float oldY,float& x,float& y)const{
        if(!enabled)return;
        constexpr float wall=Width+.98f, lane=Clearance-.40f;
        // Test the crossed plane before accepting an endpoint in the arena.
        // A long step must not skip a closed grille in either direction.
        if(lift<OpenLift){
            if(oldX>=Exit&&x<Exit&&std::abs(y)<wall){x=Exit;return;}
            if(oldX<Door&&std::abs(oldY)<wall&&x>Door-.50f)x=Door-.50f;
        }
        if(x>=Exit)return;
        if(oldX>=Exit&&std::abs(y)>lane&&std::abs(y)<wall){
            x=Exit;
            return;
        }
        if(std::abs(oldY)>=wall){
            if(std::abs(y)<wall)y=oldY<0?-wall:wall;
            return;
        }
        // A diagonal run must also clear the bronze lamps, the racks and
        // the tips of the oak leaves as they come to rest past the pillars.
        y=clamp(y,-lane,lane);
        x=std::fmax(x,Back+.46f);
    }
    // Sweep the camera boom against both sides from either direction. A
    // shortened boom never steers the player's chosen view.
    float cameraFraction(float x,float y,float z,float dx,float dy,float dz)const{
        if(!enabled)return 1;
        float k=1.f;
        auto block=[&](float x0,float x1,float y0,float y1,float bottom){
            float enter=0,leave=k;
            auto slab=[&](float p,float d,float lo,float hi){
                if(std::abs(d)<.000001f)return p>=lo&&p<=hi;
                float a=(lo-p)/d,b=(hi-p)/d;
                enter=std::fmax(enter,std::fmin(a,b));
                leave=std::fmin(leave,std::fmax(a,b));
                return enter<=leave;
            };
            if(slab(x,dx,x0,x1)&&slab(y,dy,y0,y1)&&slab(z,dz,bottom,11.f))k=enter;
        };
        constexpr float inner=Clearance-.17f, outer=Width+.76f;
        block(Back-.97f,Back+.19f,-outer,outer,-1);
        block(Back,LeafEnd+.17f,inner,outer,-1);
        block(Back,LeafEnd+.17f,-outer,-inner,-1);
        block(Back,Front+.17f,-outer,outer,4.55f);
        block(Door-.32f,Door+.18f,-inner,inner,lift-.18f);
        if(lift<OpenLift)block(Oak-.48f,LeafEnd+.17f,-inner,inner,-1.f);
        return k;
    }
};
}
