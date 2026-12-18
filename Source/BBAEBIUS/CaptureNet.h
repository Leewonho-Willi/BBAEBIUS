#pragma once
#include "Scene.h"

namespace Sand {
namespace Cordage {
constexpr Tint Hemp=0xb68f5a,Tar=0x684c31,Lead=0x4e4641;

// Four faces, no end caps at the hundreds of overlapping knots.
inline void line(Mesh& m,V a,V b,float r,Tint tint){
    const V v=b-a;
    if(dot(v,v)<.000001f)return;
    V d=v.unit(),x=cross(d,fabsf(d.z)<.9f?Up:V{1,0,0}).unit()*r,y=cross(d,x);
    V f[]={x,y,x*(-1),y*(-1),x};
    for(int i=0;i<4;++i)m.quad(a+f[i],a+f[i+1],b+f[i+1],b+f[i],shade(tint,i%2?.90f:1));
}

inline void cast(Mesh& m,V center,V axis,V tangent,float radius,float depth){
    V normal=cross(axis,tangent);
    constexpr int Rings=7,Links=24;
    auto point=[&](int row,int column){
        const float u=(column+.5f*(row%2))*Tau/Links,t=float(row)/Rings;
        const float r=radius*t*(1+.043f*sinf(3*u+t)+.037f*sinf(5*u-1.4f));
        return center+(axis*cosf(u)+tangent*sinf(u))*r-normal*(depth*t*t*(1+.09f*cosf(4*u)));
    };
    const float thick=radius<.32f?.0024f:.0038f;
    for(int k=1;k<=Rings;++k)for(int col=0;col<Links;++col){
        V p=point(k,col);
        line(m,p,point(k-1,col),thick,Hemp);
        if(k>1)line(m,p,point(k-1,col+2*(k%2)-1),thick,0xaa8049);
        if(k!=Rings)continue;
        V q=point(k,col+1);
        line(m,p,q,thick*1.7f,Tar);
        if(col%2==0)m.rod(p,mix(p,q,.26f),.014f,.012f,Lead,7);
    }
}

// Sample the actual pose, including the buckler. Cross sections of this
// convex envelope let the mesh bridge the space from the forearm to the hip
// instead of drawing a plane through the victim. No clinical or damage logic.
struct Form {
    struct Ball {V center;float r;};
    Ball parts[104]{};
    int count=0;
    V waist,neck,face;
    float floor=0;
    void add(V p,float r){if(count<104)parts[count++]={p,r};}
    void limb(V a,V b,float r){
        for(int i=0;i<=5;++i)add(mix(a,b,i*.2f),r);
    }
    void shield(V base,V normal,V across,V high){
        add(base+normal*.109f,.154f);
        for(int ring=1;ring<=2;++ring)for(int i=0;i<20;++i){
            const float angle=Tau*i/20;
            add(base+normal*(ring==2?.066f:.113f)+(across*cosf(angle)+high*sinf(angle))*(ring*.168f),
                ring==2?.074f:.112f);
        }
    }
};
struct Snare {
    static constexpr int Rows=15,Cols=19,Directions=32;
    V nodes[Rows][Cols]{};
    float reach[Rows][Cols]{},velocity[Rows][Cols]{};
    float age=0,last=0;
    void reset(){age=last=0;}
    void wrap(Mesh& m,const Form& form,float time,float dt){
        if(time<=0){reset();return;}
        const bool fresh=last==0||time>last+.02f;
        if(fresh)age=0;
        last=time;
        age+=dt;
        const float release=cap(1-(time-.05f)/.31f),fall=release*release;
        const float height=fmaxf(.26f,form.neck.z-form.floor);
        const float spread=cap(age*4.5f);
        V planes[Directions];
        for(int k=0;k<Directions;++k)planes[k]=dir(k*Tau/Directions);
        for(int j=0;j<Rows;++j){
            const float t=float(j)/(Rows-1);
            V base=mix(form.neck,form.waist,cap(2.2f*t));
            base.z=form.floor+.035f+height*(1-fall)*(.94f-.78f*t);
            float support[Directions];
            for(int i=0;i<Directions;++i)support[i]=.22f+.055f*t;
            for(int b=0;b<form.count;++b){
                const Form::Ball& part=form.parts[b];
                V p=part.center-base;
                const float dz=fmaxf(0,fabsf(p.z)-.068f);
                if(dz>=part.r)continue;
                const float r=sqrtf(sq(part.r)-sq(dz));
                for(int k=0;k<Directions;++k)
                    support[k]=fmaxf(support[k],dot(p,planes[k])+r);
            }
            for(int i=0;i<Cols;++i){
                float u=(i+.5f*(j%2))/(Cols-1)-.5f;
                float a=u*(3.42f+1.56f*spread-.39f*t)+.047f*sinf(t*5+age*3);
                V out=form.face*cosf(a)+form.face.right()*sinf(a);
                float target=1.65f;
                for(int k=0;k<Directions;++k){
                    float c=dot(planes[k],out);
                    if(c>0)target=fminf(target,support[k]/c);
                }
                target+=.022f+fall*t*.23f+.006f*cosf(19*u+j);
                float& r=reach[j][i];
                float& speed=velocity[j][i];
                if(fresh){r=target+(.09f+.42f*fabsf(u))*(1-spread);speed=0;}
                // Damped radial relaxation with a unilateral contact constraint.
                float left=cap(dt,0,.1f);
                while(left>0){
                    float h=fminf(left,1.f/120);
                    speed+=h*(275*(target-r)-26*speed);
                    r+=h*speed;
                    if(r<target){r=target;speed=fmaxf(0,speed);}
                    left-=h;
                }
                const float ripple=.011f*sinf(i*1.9f+t*8+age*6)-.055f*u*u;
                nodes[j][i]=base+out*r+Up*(ripple*(1-fall));
            }
        }
        for(int j=0;j<Rows;++j)for(int i=0;i<Cols;++i){
            V p=nodes[j][i];
            if(j>0){
                line(m,p,nodes[j-1][i],.0038f,Hemp);
                int k=i+(j%2?1:-1);
                if(k>=0&&k<Cols)line(m,p,nodes[j-1][k],.0038f,0x9f754c);
                if(i==0||i==Cols-1)line(m,p,nodes[j-1][i],.0059f,Tar);
            }
            if((j==0||j==Rows-1)&&i>0)line(m,p,nodes[j][i-1],.0063f,Tar);
            if(j==Rows-1&&i%2==0){
                V bottom=p-Up*(.034f*(1-fall)+.012f);
                m.rod(p,bottom,.014f,.018f,Lead,7);
                m.rod(bottom,bottom-Up*.009f,.018f,.009f,Iron,7);
            }
        }
    }
};
} // namespace Cordage
} // namespace Sand
