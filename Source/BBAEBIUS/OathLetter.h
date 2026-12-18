#pragma once
#include "Scene.h"
#include <initializer_list>

namespace Sand::Court {
// Original Roman capitals. Each pair gives a pen coordinate in an 8 x 9
// em square. A space lifts the pen. No host font or scene texture required.
inline const char* paths(char c){
    switch(c){
    case 'A':return "004980 2464 0020 6080";
    case 'B':return "100919697877645414 547382816010";
    case 'C':return "877959291706031120507182";
    case 'D':return "0010190959788683715000";
    case 'E':return "7919107081 1454 5653";
    case 'F':return "791910 0030 1464 6663";
    case 'G':return "8779592917060311205072828454";
    case 'H':return "1019 7079 1474 0030 5080 0939 5989";
    case 'I':return "1910 0929 0020";
    case 'K':return "1019 1479 3480 0030 0939";
    case 'L':return "19107082 0939";
    case 'M':return "1019437970 0020 6080 0919 7989";
    case 'N':return "10197079 0020 5989 0919";
    case 'O':return "29597786837150200103061729";
    case 'P':return "1019597887756414 0030 0919";
    case 'Q':return "29597786837150200103061729 4280";
    case 'R':return "1019597887756414 4480 0030 0919";
    case 'S':return "87795929190817256473828160200103";
    case 'T':return "07098987 4940 2060";
    case 'V':return "094089 0929 6989";
    case 'X':return "0980 0089 0020 6080 0929 6989";
    case 'Y':return "094589 4540 2060";
    case 'Z':return "070989008082";
    case '.':return "0415";
    default:return "";
    }
}
inline int width(char c){return c==' '?5:c=='.'?4:c=='I'?5:11;}
inline void ink(Mesh& m,V p,V q,float w,Tint c){
    V axis=(q-p).unit(),r=axis.right()*w,t=axis*(w*.58f);
    m.quad(p-r-t,q-r+t,q+r+t,p+r-t,c);
}
inline void line(Mesh& m,const char* phrase,float x,float y,float height,Tint c){
    int n=0;
    for(auto s=phrase;*s;++s)n+=width(*s);
    float h=height/9.f;
    x+=h*(n-3)*.5f;
    for(;*phrase;phrase++){
        V prev{};
        bool start=true;
        for(const char* p=paths(*phrase);*p;){
            if(*p==' '){++p;start=true;continue;}
            V next={x-h*(p[0]-'0'),y+h*(p[1]-'0'),.95812f};
            if(!start)ink(m,prev,next,h*(.33f+.23f*fabsf((next-prev).unit().y)),c);
            prev=next;start=false;p+=2;
        }
        x-=h*width(*phrase);
    }
}
inline void charter(Mesh& m){
    constexpr Tint Sepia=0x301711,Carmine=0x731f22;
    for(float sign:{-1.f,1.f}){
        for(float h:{.138f,.143f}){
            float x=h+.037f;
            ink(m,{-x,h*sign,.95807f},{x,h*sign,.95807f},.00043f,Carmine);
            ink(m,{x*sign,-h,.95807f},{x*sign,h,.95807f},.00043f,Carmine);
        }
        for(float s:{-1.f,1.f}){
            V base={.162f*s,.125f*sign,.9581f},u={.012f*s,0,0},v={0,.012f*sign,0};
            ink(m,base+u,base-v,.00085f,Carmine);
            ink(m,base-v,base-u,.00085f,Carmine);
            ink(m,base-u,base+v,.00085f,Carmine);
            ink(m,base+v,base+u,.00085f,Carmine);
        }
        ink(m,{.073f*sign,.098f,.9581f},{.138f*sign,.098f,.9581f},.0005f,Carmine);
    }
    line(m,"PACTVM",0,.088f,.019f,Carmine);
    line(m,"BAEBIVS . GLADIATOR",0,.056f,.012f,Sepia);
    line(m,"IN ARENA PRO REGE PVGNABIT",0,.022f,.0091f,Sepia);
    line(m,"SI AD SVMMVM GRADVM VENERIT",0,.000f,.0091f,Sepia);
    line(m,"LIBERTATEM ACCIPIET",0,-.022f,.0091f,Sepia);
    ink(m,{.143f,-.044f,.9581f},{-.143f,-.044f,.9581f},.0006f,Carmine);
    line(m,"EX FIDE REGIS",-.038f,-.074f,.010f,Carmine);
    line(m,"SIGNVM . REGIVM",-.038f,-.104f,.0075f,Sepia);
}
} // namespace Sand::Court
