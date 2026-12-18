#include "../Source/BBAEBIUS/GladiatorGear.h"
#include "../Source/BBAEBIUS/Harness.h"
#include "../Source/BBAEBIUS/Caliga.h"
#include "../Source/BBAEBIUS/Standards.h"
#include "../Source/BBAEBIUS/Terraces.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>

using namespace Sand;
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"%d %s\n",__LINE__,#x);std::exit(1);}}while(false)

static void verify(Mesh& m,float range=5){
    CHECK(m.size>=3&&m.size%3==0);
    for(int i=0;i<m.size;++i){
        const auto& v=m.data[i];
        CHECK(std::isfinite(v.p.len())&&v.p.len()<range);
        CHECK(std::isfinite(v.n.len())&&v.n.len()<1.01f);
    }
    m.size=0;
}

static void drape(){
    using namespace Cordage;
    Mesh m;
    Snare net;
    const V front={1,0,0},y={0,1,0};
    for(int fps:{24,60,144}){
        Form form;
        form.face=front;
        form.neck=Up*1.54f;form.waist=Up*.97f;
        form.limb(form.neck,form.waist,.24f);
        form.limb({0,.27f,1.42f},{.19f,.31f,1.11f},.11f);
        form.limb({.19f,.31f,1.11f},{.37f,.14f,1.08f},.096f);
        Form bare=form;
        form.shield({.44f,-.24f,1.24f},front,y,Up);
        CHECK(form.count==59);
        float dt=1.f/fps;
        float advance=0;
        for(int n=0;n<fps;++n){
            net.wrap(m,form,1-n*dt,dt);
            for(auto& row:net.nodes)for(V p:row){
                CHECK(p.z>=form.floor&&p.z<1.56f);
                for(int i=0;i<form.count;++i){
                    const auto& b=form.parts[i];
                    CHECK((p-b.center).len()>=b.r-.002f);
                }
            }
            if(n==fps/2){
                advance=net.nodes[3][7].x;
                CHECK(advance>.63f);
                CHECK(net.nodes[7][16].x<net.nodes[7][10].x);
            }
            if(n%11==0)verify(m);
            m.size=0;
        }
        CHECK(net.nodes[0][8].z<.22f);
        net.wrap(m,bare,0,dt);
        CHECK(!net.age&&!net.last&&m.size==0);
        for(int n=0;n<fps/2;++n){net.wrap(m,bare,1-n*dt,dt);m.size=0;}
        CHECK(net.nodes[3][7].x<advance-.2f);
        net.reset();
    }
}
static float outerRadius(const Mesh& m,int start=0){
    float radius=0;
    for(int i=start;i<m.size;++i){
        V p=m.data[i].p;
        radius=fmaxf(radius,sqrtf(p.x*p.x+p.y*p.y));
    }
    return radius;
}

// Orthographic depth at a local Y/Z sample, measured along the socket X axis.
static float extent(const Mesh& m,float y,float z,bool front){
    float depth=front?-1.f:1.f;
    for(int i=0;i<m.size;i+=3){
        V a=m.data[i].p,b=m.data[i+1].p-a,c=m.data[i+2].p-a;
        float area=b.y*c.z-b.z*c.y;
        if(fabsf(area)<1.e-10f)continue;
        float u=((y-a.y)*c.z-(z-a.z)*c.y)/area;
        float w=((z-a.z)*b.y-(y-a.y)*b.z)/area;
        if(u<0||w<0||u+w>1)continue;
        float x=a.x+b.x*u+c.x*w;
        depth=front?fmaxf(x,depth):fminf(x,depth);
    }
    return depth;
}

static void checkFit(){
    using namespace Harness;
    Mesh m,left,right;
    const V mark={.013f,.019f,-.004f};
    for(int style=-1;style<=4;++style){
        secondaryGear(m,School::Open,style);
        CHECK(m.size>30000&&fabsf(outerRadius(m)-.35f)<.001f);
        const int roundSize=m.size;
        verify(m,.37f);
        for(auto school:{School::Thraex,School::Hoplomachus}){
            m.tri(mark,mark+Up*.1f,mark+V{.1f,0,0},Silver);
            secondaryGear(m,school,style);
            CHECK(m.size==roundSize+3&&(m.data[0].p-mark).len()<1.e-6f);
            CHECK(fabsf(outerRadius(m,3)-.252f)<.001f);
            verify(m,.31f);
        }
        secondaryGear(m,School::Open,style,true);
        CHECK(m.size<roundSize);
        verify(m,.37f);
        cuirass(m,true,style);
        CHECK(m.size>=34000*3);
        float front=0,back=0;
        for(int i=0;i<m.size;++i){
            const auto v=m.data[i];
            CHECK(fabsf(v.n.len()-1)<.001f);
            if(v.p.z<0){
                front=fmaxf(front,v.p.x);
                back=fminf(back,v.p.x);
            }
        }
        CHECK(front>.214f&&back<-.130f);
        verify(m,.51f);
        cuirass(m,false,style);verify(m,.51f);
        for(bool side:{false,true})for(bool heavy:{false,true}){
            greave(m,side,style,heavy);
            CHECK(m.size>=5272*3);
            float frontKnee=0,backStrap=0;
            for(int i=0;i<m.size;++i){
                const auto v=m.data[i];
                CHECK(fabsf(v.n.len()-1)<.001f);
                if(fabsf(v.p.z)<.022f)frontKnee=fmaxf(frontKnee,v.p.x);
                if(v.p.z<-.1f&&v.p.z>-.19f)backStrap=fminf(backStrap,v.p.x);
                CHECK((v.p-V{-.034f,0,-.375f}).len()>.058f);
            }
            CHECK(frontKnee>.100f&&backStrap<-.120f);
            // The upper strap follows the calf bulge. The lower strap must
            // come in at the Achilles instead of hovering at that radius.
            const float high=extent(m,0,-.148f,false);
            const float low=extent(m,0,-.276f,false);
            CHECK(high<-.117f&&high>-.128f);
            CHECK(low<-.094f&&low>-.104f);
            CHECK(extent(m,0,-.22f,true)>.034f);
            verify(m,.42f);
        }
    }
    for(bool rival:{false,true}){
        belt(m,left,right,rival);
        CHECK(left.size==right.size&&left.size>10000);
        CHECK(m.size+left.size+right.size==(11944+2*48+2*48*6*2)*3);
        for(const auto* half:{&left,&right}){
            const float sign=half==&right?1.f:-1.f;
            float hem=0,breadth=0;
            for(int i=0;i<half->size;++i){
                const V p=half->data[i].p+V{Hip.x,Hip.y*sign,Hip.z};
                CHECK(p.y*sign>-.04f);
                hem=fminf(hem,p.z);breadth=fmaxf(breadth,p.y*sign);
            }
            CHECK(hem<-.322f&&hem>-.355f&&breadth>.257f&&breadth<.310f);
            CHECK(extent(*half,-sign*.142f,-.026f,false)<-.105f);
            CHECK(extent(*half,0,-.201f,true)>.173f);
        }
        CHECK(extent(m,0,-.082f,true)>.182f);
        CHECK(extent(m,0,-.082f,false)<-.129f);
        verify(m,.34f);verify(left,.48f);verify(right,.48f);
    }
    CHECK(swordArm(m,right));
    CHECK(m.size>10000&&right.size>10000);
    const V hinge=(UpperArm.unit()+Forearm.unit()).unit();
    int shared=0;
    for(int i=0;i<m.size;++i){
        const V p=m.data[i].p-UpperArm;
        if(fabsf(dot(p,hinge))>2.e-6f)continue;
        bool found=false;
        for(int j=0;j<right.size;++j)if((p-right.data[j].p).len()<2.e-6f){
            found=true;break;
        }
        CHECK(found);
        ++shared;
    }
    CHECK(shared>=144);
    verify(m,.39f);verify(right,.39f);
    for(bool heavy:{false,true}){shieldArm(m,heavy);verify(m,.35f);}
    crossbelt(m);verify(m,.5f);
    for(bool side:{false,true}){
        Mesh raw;
        caliga(raw,side);boot(m,side);
        CHECK(raw.size==m.size);
        for(int i=0;i<m.size;++i){
            const V ref=raw.data[i].p;
            if(ref.z<=-.07f)CHECK((ref-m.data[i].p).len()==0);
        }
        CHECK(extent(m,0,.018f,true)>.055f);
        CHECK(extent(m,0,.018f,false)>-.066f);
        CHECK(fabsf(caligaRoll(m,0).lift)<.001f);
        verify(m,.25f);
    }
}

int main(){
    Mesh m;
    for(auto s:{School::Open,School::Murmillo,School::Hoplomachus,School::Thraex,
                School::Retiarius,School::Secutor,School::Slinger}){
        primaryGear(m,s,false);verify(m);
        secondaryGear(m,s,3);verify(m);
    }
    checkFit();
    for(float clock:{0.f,.5f,1.2f,2.7f}){standards(m,clock);verify(m,150);}
    V posts[172]{};
    battlefield(m,posts);verify(m,125);
    for(auto p:posts)CHECK(std::abs(p.x)>12&&std::abs(p.y)>12);
    drape();
    std::puts("gear: seven loadouts, Q1-S2 sockets, standards and net clearance at 24/60/144 Hz passed");
}
