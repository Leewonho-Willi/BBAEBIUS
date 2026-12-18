#include "../Source/BBAEBIUS/ArmorerHands.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <set>

using namespace Sand;
namespace {
namespace Work=Shop::Glovework;
struct Layout {
    int digit,palm,cuff,cloth,hand;
    Layout(){
        Mesh m;
        Work::Glove g{m,{0,.30f,1.02f},1,0,0,0};
        g.digit(0);digit=m.size;
        for(int i=1;i<5;++i)g.digit(i);
        palm=m.size;g.palm();cuff=m.size;g.cuff();cloth=m.size;g.cloth();hand=m.size;
        assert(palm==digit*5);
    }
    int part(int i) const {
        i%=hand;
        return i<palm?i/digit:i<cuff?5:i<cloth?6:7;
    }
};
struct Limits {
    float low=10,high=0,outer=0,worstPad=0,area=1,normal=1;
    int portal=0,backface=0;
};

void inspect(const Mesh& m,const Layout& layout,Limits& limits,float show,float serve,float mid,float half){
    assert(m.size==layout.hand*2&&m.size%3==0);
    const float x=.28f+show*((-.20f-.49f*serve)-.28f);
    assert(fabsf(x-Shop::trayX(show,serve))<1.e-6f);
    int bad[8]={};
    for(int h=0;h<2;++h){
        float side=h?1.f:-1.f;
        float gap[5]={1,1,1,1,1};
        int touching[5]={};
        for(int i=h*layout.hand;i<(h+1)*layout.hand;i+=3){
            const Vertex* a=m.data+i;
            const int part=layout.part(i);
            const V n=cross(a[1].p-a[0].p,a[2].p-a[0].p);
            const float area=n.len();
            limits.area=std::min(limits.area,area);
            assert(std::isfinite(area)&&area>1.e-10f);
            float minY=1,minZ=1,minX=1,worldMin=10,worldMax=-10;
            for(int k=0;k<3;++k){
                const auto& v=a[k];
                const V p=v.p;
                assert(std::isfinite(p.len())&&std::abs(v.n.len()-1)<.00025f);
                const float d=dot(n,v.n)/area;
                limits.normal=std::min(limits.normal,d);
                if(d<=0){++bad[part];++limits.backface;}
                if(!show)assert(p.x>.30f);
                const float u=p.x-x,s=side*(p.y-mid)-half,z=p.z-1.02f;
                assert(side*(p.y-mid)>.025f);
                assert(z>.005f&&p.z<1.55f&&std::abs(p.y)<1.15f);
                limits.low=std::min(limits.low,z);
                limits.high=std::max(limits.high,p.z);
                limits.outer=std::max(limits.outer,std::abs(p.y));
                minX=std::min(minX,u);minY=std::min(minY,s);minZ=std::min(minZ,z);
                worldMin=std::min(worldMin,p.x);worldMax=std::max(worldMax,p.x);
                if(part<4&&u>0&&u<.19f&&z<=.035f){
                    gap[part]=std::min(gap[part],s);
                    if(s<.0005f)++touching[part];
                }else if(part==4&&s<-.002f&&u>0&&u<.19f){
                    gap[4]=std::min(gap[4],z-.035f);
                    if(z<.0355f)++touching[4];
                }
            }
            // Each entire triangle is separated from the wood by at least
            // one face plane. This also catches an edge crossing the rim.
            assert(minX>.19f||minY>.00012f||minZ>.03512f);
            if(worldMin<=0&&worldMax>=0)++limits.portal;
        }
        for(int digit=0;digit<5;++digit){
            assert(gap[digit]>.00012f&&gap[digit]<.0004f&&touching[digit]>=3);
            limits.worstPad=std::max(limits.worstPad,gap[digit]);
        }
    }
    if(limits.backface&&show==0)for(int i=0;i<8;i++)if(bad[i])
        std::printf("orientation errors in part %d: %d\n",i,bad[i]);
}

void reflection(const Mesh& m,const Layout& l){
    std::set<Tint> dyes;
    for(int i=0;i<l.hand;++i){
        const auto& a=m.data[i];
        const auto& b=m.data[l.hand+i-i%3+(3-i%3)%3];
        assert((a.p-V{b.p.x,-b.p.y,b.p.z}).len()<.000001f);
        assert((a.n-V{b.n.x,-b.n.y,b.n.z}).len()<.000001f);
        assert(a.color==b.color);
        dyes.insert(a.color);
    }
    assert(dyes.size()>=40);
}

void sight(const Mesh& m,const Layout& l,float serve,float side,float y,float width){
    const V eye={-1.45f,0,1.62f};
    const float x=-.20f-.49f*serve;
    for(V mark:{V{.099f,-.022f,.050f},V{.092f,.021f,.064f},V{.217f,.012f,.098f}}){
        V target={x+mark.x,y+side*(width+mark.y),1.02f+mark.z};
        const V ray=target-eye;
        float t=2;
        int hit=-1;
        for(int i=0;i<m.size;i+=3){
            const Vertex* p=m.data+i;
            V a=p[0].p,b=p[1].p-a,c=p[2].p-a;
            V q=cross(ray,c);float det=dot(b,q);
            if(det<1.e-10f)continue;
            const float u=dot(eye-a,q)/det;
            const V o=cross(eye-a,b);
            const float v=dot(ray,o)/det,w=dot(c,o)/det;
            if(u>=0&&v>=0&&u+v<=1&&w>0&&w<t){hit=i;t=w;}
        }
        assert(hit>=0&&t<=1.02f&&t>.82f);
        assert((hit<l.hand)==(side<0));
        assert(l.part(hit)<7);
    }
}
}

int main(){
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Layout l;
    Limits bounds;
    Mesh m;
    for(int frame=0;frame<=120;++frame){
        const float show=cap(frame/48.f),serve=cap((frame-48)/72.f);
        m.size=0;
        Shop::hands(m,frame/60.f,show,serve,0,.30f);
        inspect(m,l,bounds,show,serve,0,.30f);
        if(!frame)reflection(m,l);
        if(frame==48||frame==84||frame==120)for(float side : {-1.f,1.f})
            sight(m,l,serve,side,0,.30f);
    }
    assert(bounds.portal>0);
    for(float offset : {-.21f,.19f})for(float span : {.23f,.38f})for(int i=0;i<16;++i){
        m.size=0;
        Shop::hands(m,i*.83f,1,i/15.f,offset,span);
        inspect(m,l,bounds,1,i/15.f,offset,span);
    }
    const int count=m.size;
    const V saved=m.data[0].p;
    Shop::hands(m,8,1,1,0,.30f);
    assert(m.size==2*count&&(saved-m.data[0].p).len()==0);
    std::printf("%d triangles, clearance %.2f mm, highest %.3f m, widest y %.3f m, worst contact %.3f mm, min area %.8g, min normal %.4f, bad %d\n",
        count/3,1000*bounds.low,bounds.high,bounds.outer,1000*bounds.worstPad,bounds.area,bounds.normal,bounds.backface);
    assert(bounds.backface==0);
}
