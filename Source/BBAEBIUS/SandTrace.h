#pragma once
#include "Footing.h"
#include <algorithm>
#include <cstdint>

namespace Sand {
// One texel per centimetre, centred on the current playing area. Wear is kept in
// world coordinates so moving the texture window doesn't move old footprints.
struct SandTrace {
    enum Kind { Sole,Hoof,Roll,Skid };
    struct Print {
        Kind kind=Sole;
        float x=0,y=0,c=1,s=0,pressure=1,radius=5,side=1;
        float height(float px,float py)const{
            using Footing::clamp;
            using Footing::smooth;
            float u=(px-x)*c+(py-y)*s,v=((py-y)*c-(px-x)*s)*side;
            float along=u*.08333f;
            float distance;
            if(kind==Hoof){
                distance=std::sqrt((u*u*.79f+v*v))/6.2f;
            }else if(kind==Roll){
                distance=std::sqrt(u*u+v*v)/std::fmax(1.f,radius*.62f);
            }else{
                // The inside arch barely touches the sand. Hobnails concentrate
                // pressure at the ball and heel. A dragged foot leaves a long rut.
                const float arch=smooth((u+4)*.18f)*smooth((3-u)*.19f);
                float width=4.73f+.75f*along-1.32f*arch;
                float across=(v-.82f*arch+.29f*along)/width;
                float q=std::fabs(along)*(kind==Skid?.78f:1.f);
                distance=std::sqrt(across*across+q*q*q*q);
            }
            if(distance>=1.32f)return 0;
            const float lip=smooth(1-std::fabs(distance-1.03f)*3.68f);
            float load=smooth((1-distance)*3.3f);
            if(kind==Sole){
                float dx=std::remainder(u,4.f),dy=std::fabs(v)-2.57f;
                load*=.67f+.39f*smooth(1-(dx*dx+dy*dy)*.67f)+.10f*along;
            }else if(kind==Hoof){
                load*=.5f+.53f*smooth((distance-.38f)*5);
            }
            return pressure*(lip*.28f-load);
        }
    };
    static constexpr int Side=2048,Max=640;
    struct Pixel { std::uint8_t depth=0,y=128,x=128,a=255; }; // PF_B8G8R8A8
    struct Box { int x,y,w,h; };
    std::vector<Pixel> map;
    std::vector<Box> dirty;
    Print recent[Max]{};
    int cx=0,cy=0,known=0,next=0;
    bool full=false;
    static std::uint8_t pack(float f){return std::uint8_t(Footing::clamp(.5f+f,0,255));}
    void paint(const Print& sample){
        int x=int(std::floor(sample.x))-cx+Side/2,y=int(std::floor(sample.y))-cy+Side/2;
        int r=sample.kind==Roll?8:sample.kind==Sole?17:21;
        int x0=std::max(0,x-r),x1=std::min(Side,x+r+1);
        int y0=std::max(0,y-r),y1=std::min(Side,y+r+1);
        if(x0>=x1||y0>=y1||map.empty())return;
        if(!full)dirty.push_back({x0,y0,x1-x0,y1-y0});
        for(int j=y0;j<y1;++j)for(int i=x0;i<x1;++i){
            const float u=i+cx-Side/2+.5f,v=j+cy-Side/2+.5f;
            const float h=sample.height(u,v);
            const float dx=sample.height(u-.57f,v)-sample.height(u+.57f,v);
            const float dy=sample.height(u,v-.57f)-sample.height(u,v+.57f);
            const float mix=Footing::clamp((std::fabs(dx)+std::fabs(dy)+std::fabs(h))*3);
            if(mix<.001f)continue;
            Pixel& p=map[j*Side+i];
            p.depth=pack(p.depth*(1-mix)+mix*std::fmax(0.f,-h*249));
            p.a=pack(p.a*(1-mix)+mix*(255-std::fmax(0.f,h*249)));
            p.x=pack(p.x*(1-mix)+mix*(128+139*dx));
            p.y=pack(p.y*(1-mix)+mix*(128+139*dy));
        }
    }
    void window(float x,float y,bool clear){
        int a=int(std::round(x/512))*512,b=int(std::round(y/512))*512;
        if(!clear&&!map.empty()&&std::fabs(x-cx)<526&&std::fabs(y-cy)<526)return;
        cx=a;cy=b;
        if(clear)next=known=0;
        map.assign(Side*Side,Pixel{});dirty.clear();full=true;
        for(int i=0;i<known;++i)paint(recent[(next+Max-known+i)%Max]);
    }
    void stamp(Print p){
        if(!(p.pressure>0))return;
        recent[next]=p;next=(next+1)%Max;known=std::min(Max,known+1);
        paint(p);
    }
};
} // namespace Sand
