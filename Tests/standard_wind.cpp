#include <initializer_list>
#include "../Source/BBAEBIUS/Standards.h"
#include <cassert>
#include <cstdio>
#include <cmath>

using namespace Sand;

// Reference the vertex offset in BuildHarena.py against the actual embroidered
// mesh. The seam above the first 9% is deliberately pinned more firmly.
static V sample(Vertex vertex,float seconds,int expected,float& v){
    const V pos=vertex.p*100;
    if(vertex.color==Brass||vertex.color==Gold){v=0;return pos;}
    const float arc=Tau/44;
    int id=int(floorf(atan2f(pos.y,pos.x)/arc));
    if(id<0)id+=44;
    assert(id==expected);
    const V radial=dir((id+.48f)*arc), side=radial.right();
    const float span=dot(pos,side),down=1272-pos.z,height=366+28*cosf(id*7.1f);
    float x=0;
    v=cap(down/height);
    for(int j=0;j<3;++j){
        x=(span-13.5f*v*v*sinf(float(id)))/119;
        const float hem=45*x*x-8*cosf(x*9.42f);
        const float dx=-27*v*sinf(float(id))/119;
        const float dh=dx*(90*x+75.36f*sinf(x*9.42f));
        const float slope=height-(4*hem+v*dh)*v*v*v;
        v=cap(v-(height*v-hem*v*v*v*v-down)/fmaxf(slope,32));
    }
    x=(span-13.5f*v*v*sinf(float(id)))/119;
    const float phase=5*x+id+4*v, ripple=19*x+2*v;
    const float wave=18.5f*v*(sinf(phase+seconds*1.3f)-sinf(phase))
                    +4.7f*(sinf(ripple+seconds*.86f)-sinf(ripple));
    const float drag=13.5f*v*v*(sinf(seconds+id)-sinf(float(id)));
    const float t=cap(v/.09f);
    return pos+(side*drag-radial*wave)*(t*t*(3-2*t));
}
int main(){
    Mesh rest,reference;
    standards(rest,0);
    assert(rest.size>0&&rest.size%44==0);
    int moving[44]={},pins=0,count=0;
    double sum=0;
    float largest=0;
    const float times[]={0,.81f,2.15f,5.63f,11.4f};
    for(float time:times){
        standards(reference,time);
        assert(reference.size==rest.size);
        for(int i=0;i<rest.size;++i){
            const int id=i/(rest.size/44);
            const V start=rest.data[i].p*100;
            float v;
            const V pose=sample(rest.data[i],time,id,v);
            const float shift=(pose-start).len();
            assert(std::isfinite(shift)&&shift<55.f&&pose.z==start.z);
            if(time==0||v<.0001f){assert(shift<.001f);++pins;}
            if(shift>5)++moving[id];
            if(v>=.09f){
                const float error=(pose-reference.data[i].p*100).len();
                largest=fmaxf(largest,error);
                sum+=error;
                ++count;
            }
        }
    }
    for(int n:moving)assert(n>100);
    assert(pins>rest.size&&count>2*rest.size);
    std::printf("44 standards, %d vertices, free cloth mean %.4f cm, peak %.4f cm\n",
                rest.size,sum/count,largest);
    std::fflush(stdout);
    assert(sum/count<.01&&largest<.2f);
}
