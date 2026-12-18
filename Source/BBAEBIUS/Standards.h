#pragma once
#include "Scene.h"
namespace Sand {
// Each cloth strip is fixed at its top edge. A travelling fold carries the edge embroidery.
inline void standards(Mesh& mesh,float clock){
    mesh.size=0;
    for(int i=0;i<44;++i){
        const float angle=(i+.48f)*Tau/44;
        V axis=dir(angle),side=axis.right();
        V anchor=axis*133.39f+Up*12.72f;
        const float length=3.66f+.28f*cosf(i*7.1f);
        auto cloth=[&](float x,float t,float offset=0.f){
            float swell=sinf(5*x+clock*1.3f+i+t*4);
            float ripple=sinf(x*19+t*2+clock*.86f);
            float fold=cosf(x*15+.43f*sinf(5*t+i))*.042f;
            float depth=fold+(.047f*ripple+t*(.185f*swell+.12f))+.16f;
            float hem=(.45f*x*x-.08f*cosf(x*9.42f))*t*t*t*t;
            return anchor-axis*(depth+offset)+side*(x*1.19f+t*t*.135f*sinf(clock+i))+Up*(hem-length*t);
        };
        const Tint Colour=i%7==0?0x1d343b:i%3==0?0x4e1620:0x751d27;
        constexpr int Across=24,Down=20;
        for(int j=0;j<Across;++j)for(int k=0;k<Down;++k){
            float x=j*(2.f/Across)-1,t=k*(1.f/Down);
            const float sun=.89f+.105f*sinf(14*x)+.06f*cosf(2.1f*k+j);
            mesh.quad(cloth(x,t),cloth(x+2.f/Across,t),cloth(x+2.f/Across,t+1.f/Down),
                cloth(x,t+1.f/Down),shade(Colour,sun));
        }
        // Bind each side of the applique to the waving cloth instead of painting
        // one colour per coarse cloth cell. The centre motif is a laurel and star.
        auto stitch=[&](float x,float y,float px,float py,float width,Tint colour,float z=.018f){
            float dx=px-x,dy=py-y,inv=width/fmaxf(.0001f,sqrtf(dx*dx+dy*dy));
            float sx=-dy*inv,sy=dx*inv*.31f;
            mesh.quad(cloth(x-sx,y-sy,z),cloth(x+sx,y+sy,z),
                cloth(px+sx,py+sy,z),cloth(px-sx,py-sy,z),colour);
        };
        for(float sign:{-1.f,1.f}){
            for(int j=0;j<Down;++j){
                float t=float(j)/Down,q=float(j+1)/Down;
                stitch(sign*.895f,t,sign*.895f,q,.023f,0xcda25d);
                stitch(sign*.953f,t,sign*.953f,q,.007f,0xefa552);
            }
            for(int j=0;j<13;++j){
                float t=.27f+j*.171f,q=t+.171f;
                float x=sign*.566f*sinf(t),y=.422f+.178f*cosf(t);
                float u=sign*.566f*sinf(q),v=.422f+.178f*cosf(q);
                stitch(x,y,u,v,.011f,0xe4b25b);
                const float dx=sign*(.061f*cosf(t)+.12f*sinf(t)),dy=.024f*cosf(t)-.034f*sinf(t);
                V p=cloth(x,y,.032f),tip=cloth(x+dx,y+dy,.032f);
                V a=cloth(x+dx*.49f+.047f*sinf(t),y+dy*.49f+.011f*cosf(t),.037f);
                V b=cloth(x+dx*.49f-.047f*sinf(t),y+dy*.49f-.011f*cosf(t),.037f);
                mesh.quad(p,a,tip,b,j%2?0xe9b963:0xc29347);
            }
        }
        for(int j=0;j<Across;++j){
            float u=j*(2.f/Across)-1,v=u+2.f/Across;
            stitch(u,.91f,v,.91f,.028f,0xd4ab58);
            stitch(u,.943f,v,.943f,.014f,0xca9847);
            stitch(u,.07f,v,.07f,.043f,0xbd8d48);
        }
        for(int j=0;j<8;++j){
            auto ray=[&](float a,float r){return cloth(r*sinf(a),.409f+.31f*r*cosf(a),.034f);};
            float a=j*Tau/8;
            mesh.quad(ray(a-.3f,.119f),ray(a,.38f),ray(a+.3f,.119f),ray(a,.062f),j%2?0xbc8834:0xffce77);
        }
        mesh.rod(anchor-side*1.4f,anchor+side*1.4f,.047f,.047f,Brass,10,Up);
        for(float s:{-1.f,1.f}){
            mesh.rod(anchor+side*(s*1.35f),anchor+side*(s*1.49f),.113f,.01f,Gold,10,Up);
        }
    }
}
}
