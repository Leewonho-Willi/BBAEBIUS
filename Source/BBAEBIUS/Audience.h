#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include "Cavea.h"
#include "CrowdWave.h"
#include "AudienceWardrobe.h"

namespace Sand {
// Views into the studio file. The buffer owns the data until the GPU copies it.
// BCW2 is little endian on all supported desktop targets.
struct CrowdFile {
    using Byte=std::uint8_t;
    using Word=std::uint32_t;
    static constexpr int People=6,Levels=3,Frames=24,Clips=4,Width=1024;
    struct Vertex {
        float position[3],normal[3],face[2],fabric[2];
        Byte dye[4];
    };
    static_assert(sizeof(Vertex)==44);
    struct Body {
        Word points=0,indices=0,rows=0;
        const Byte *vertices=nullptr,*triangles=nullptr,*deltas=nullptr;
        Vertex vertex(Word i)const{
            Vertex p;
            std::memcpy(&p,vertices+i*sizeof(p),sizeof(p));
            return p;
        }
        Word index(Word i)const{
            Word id;
            std::memcpy(&id,triangles+i*sizeof(id),sizeof(id));
            return id;
        }
        Word height()const{return rows*Frames*Clips;}
        Word bytes()const{return height()*Width*8;}
    } bodies[Levels][People];
    bool parse(const Byte* data,std::size_t length){
        const Byte signature[]={'B','C','W','2',People*Levels,0,Frames,0};
        if(!data||length<8||std::memcmp(data,signature,8))return false;
        data+=8;length-=8;
        CrowdFile file{};
        for(auto& level:file.bodies)for(auto& b:level){
            Word header[3];
            if(length<sizeof(header))return false;
            std::memcpy(header,data,sizeof(header));
            data+=sizeof(header);length-=sizeof(header);
            b.points=header[0];b.indices=header[1];b.rows=header[2];
            if(b.points<3||b.points>16384||b.indices<3||b.indices>98304||b.indices%3||
               b.rows!=(b.points+Width-1)/Width)return false;
            const std::size_t points=b.points*sizeof(Vertex),indices=b.indices*sizeof(Word);
            if(length<points+indices+b.bytes())return false;
            b.vertices=data;b.triangles=data+points;b.deltas=data+points+indices;
            for(Word i=0;i<b.points;++i){
                const Vertex v=b.vertex(i);
                for(float z:v.position)if(!(std::abs(z)<=512.f))return false;
                for(float z:v.normal)if(!(std::abs(z)<=1.01f))return false;
                for(float z:v.face)if(!(std::abs(z)<=32.f))return false;
                for(float z:v.fabric)if(!(std::abs(z)<=128.f))return false;
            }
            for(Word i=0;i<b.indices;i+=3){
                const Word x=b.index(i),y=b.index(i+1),z=b.index(i+2);
                if(x>=b.points||y>=b.points||z>=b.points||x==y||x==z||y==z)return false;
            }
            // Reject half float NaNs, infinities and implausible offsets before WPO.
            for(Word i=1;i<b.bytes();i+=2)if((b.deltas[i]&127)>=96)return false;
            data+=points+indices+b.bytes();length-=points+indices+b.bytes();
        }
        if(length)return false;
        *this=file;
        return true;
    }
};

// M_Audience uses a 22 x 5 grid. Keep the seat assignment identical for the
// animated studio meshes, the fallback, the first row and the throwing hands.
struct AudienceSeats {
    static_assert(Sectors==CrowdWave::Sectors&&CrowdWave::Tiers==5);
    static constexpr int Front=840;
    static constexpr float Rail=122.42f,Floor=3.03f;
    static constexpr float Turn=6.283185307f;
    static int tierFor(int band,int row){
        return band==0?(row<3?0:1):band==1?2:row<8?3:4;
    }
    // Preserve occupancy and jitter but fit the usable arc of each bank to
    // the current portals and stairs. At either edge allow 25 cm for the
    // feet, a 1 cm margin and the full 4.5 cm radial placement variation.
    static double galleryAngle(int band,int sector,int row,int seat,double jitter){
        constexpr double sectorArc=6.283185307179586/Sectors;
        const auto& plan=Cavea[band];
        const int width=row<4?3:1;
        const int half=plan.seats/2;
        const bool right=seat>=half;
        const double begin=band&&right?half+1:width;
        const double finish=band&&!right?half-1:plan.seats-width;
        const double radius=plan.distance(row)-4.5;
        const double step=sectorArc/plan.seats;
        const double edge=std::asin(((row<4?217.:72.)+26.)/radius)/step;
        const double middle=std::asin((64.+26.)/radius)/step;
        const double low=std::fmax(begin,band&&right?half+middle:edge);
        const double high=std::fmin(finish,band&&!right?half-middle:plan.seats-edge);
        const double t=(seat-begin+.25+(row%2)*.43+jitter)/(finish-begin);
        return sector*sectorArc+(low+t*(high-low))*step;
    }
    static bool reserved(int band,int row,double angle){
        return !band&&row<7&&(std::abs(std::sin(angle))<.1||std::abs(std::cos(angle))<.063);
    }
    static int sector(float angle){
        if(!std::isfinite(angle))return 0;
        const int index=int(std::floor(std::fmod(angle,Turn)*(Sectors/Turn)));
        return (index%Sectors+Sectors)%Sectors;
    }
    static AudienceWardrobe::Outfit outfit(int seat){
        // Four of the 840 rail positions are the gate axes. Removing only
        // those four maps the remaining IDs one-to-one into I2's 22 x 38 ring.
        static_assert(Front-4==AudienceWardrobe::Circle);
        const int id=(seat%Front+Front)%Front;
        const unsigned column=unsigned(id-(id+Front/4-1)/(Front/4));
        return AudienceWardrobe(3411).make(0,column/AudienceWardrobe::PerSector,
                                          column%AudienceWardrobe::PerSector);
    }
    static float angle(int seat){return seat*Turn/Front;}
    static bool open(int seat){
        const float a=angle(seat);
        return std::abs(std::sin(a))>=.101f&&std::abs(std::cos(a))>=.063f;
    }
};
} // namespace Sand
