#include "../Source/BBAEBIUS/RoyalCloth.h"
#include "../Source/BBAEBIUS/CourtPerformance.h"
#include "../Source/BBAEBIUS/OathLetter.h"
#include <cstdio>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <memory>

using namespace Sand;
static void finiteParts(const Mesh& m,float bound){
    assert(m.size>0&&m.size%3==0&&m.size<1000000);
    for(int i=0;i<m.size;i++){
        const auto& v=m.data[i];
        assert(v.p.len()<bound&&std::isfinite(v.n.len()));
    }
}
static void inspectNeck(const std::vector<V>& points,const std::vector<int>& indices){
    using N=Court::Throat;
    static_assert(N::Sides==Court::RoyalCloth::Columns);
    N model;
    auto point=[&](int id){return points.at(id);};
    auto index=[&](int id){return indices.at(id);};
    assert(model.fit(int(indices.size()),point,index));
    const CourtAct::Portrait shape{.5f*(points.at(13).z+points.at(14).z),points.at(152).z};
    assert(shape.valid());
    float maxGap=0,maxTravel=0,minDot=1,minOverlap=1;
    const auto front=model.ring[0].sample(point);
    const auto nape=model.ring[N::Sides/2].sample(point);
    assert(front.z<nape.z-.025f);
    for(int frame=0;frame<=96;++frame){
        const float t=frame*Tau/96;
        FacePose pose;
        pose.jawOpen=.5f-.5f*cosf(t*5);
        const auto moved=[&](int id){
            const V p=point(id);
            return p+CourtAct::Portrait::offset(shape.weight(p),pose);
        };
        // Spine-local metres, measured 13.6 cm from neck_01 to the head.
        // Sweep a nod, a turn in both directions and a moving jaw together.
        const float nod=.14f*sinf(t),pitch=.24f*sinf(t),yaw=.31f*cosf(t);
        const V neck={0,0,.356f},head=neck+V{sinf(nod),0,cosf(nod)}*.136f;
        auto toFace=[&](V p){
            const V delta=p-head;
            const float x=dot(delta,dir(yaw));
            return V{x*cosf(pitch)-delta.z*sinf(pitch),dot(delta,dir(yaw).right()),
                x*sinf(pitch)+delta.z*cosf(pitch)};
        };
        V skin[N::Count];
        for(int i=0;i<N::Sides;i++){
            const float a=Tau*i/N::Sides;
            const auto& pin=model.ring[i];
            assert(pin.a>=0&&pin.u>=-.00001f&&pin.v>=-.00001f&&pin.u+pin.v<=1.00001f);
            const V jaw=pin.sample(moved);
            const V edge=Court::neckOpening(a,neck,head);
            const V opening=toFace(edge+dir(a)*.0025f-Up*.002f);
            for(int j=0;j<=N::Rows;++j){
                V& v=skin[N::offset(i,j)];
                v=N::section(jaw,opening,dir(a),a,float(j)/N::Rows);
                assert(std::isfinite(v.len())&&v.len()<.21f);
            }
            const V top=skin[N::offset(i,0)],lower=skin[N::offset(i,N::Rows)];
            assert(fabsf(top.z-jaw.z-.0035f)<.000001f);
            maxGap=fmaxf(maxGap,(lower-opening).len());
            assert((lower-toFace(edge)).len()<.0033f);
            if(!i)maxTravel=fmaxf(maxTravel,(jaw-front).len());
        }
        // The links between pins can open even if each individual pin is
        // correct. Intersect their midpoints with the deformed portrait.
        std::vector<V> face;
        face.reserve(points.size());
        for(int id=0;id<int(points.size());++id)face.push_back(moved(id));
        for(int i=0;i<N::Sides;++i){
            const V p=mix(skin[N::offset(i,0)],skin[N::offset(i+1,0)],.5f);
            float floor=1,ceiling=-1;
            for(std::size_t k=0;k<indices.size();k+=3){
                const V a=face[indices[k]],b=face[indices[k+1]],c=face[indices[k+2]];
                if((a.x<p.x&&b.x<p.x&&c.x<p.x)||(a.x>p.x&&b.x>p.x&&c.x>p.x))continue;
                const V n=cross(b-a,c-a);
                if(fabsf(n.z)<1.e-10f)continue;
                const float side=n.z<0?-1.f:1.f;
                if(side*cross(b-a,p-a).z<0||side*cross(c-b,p-b).z<0||side*cross(a-c,p-c).z<0)continue;
                const float hit=p.z+dot(n,a-p)/n.z;
                floor=fminf(floor,hit);ceiling=fmaxf(ceiling,hit);
            }
            assert(floor<p.z&&p.z<ceiling);
            minOverlap=fminf(minOverlap,p.z-floor);
        }
        for(int i=0;i<N::Sides;++i)for(int j=0;j<N::Rows;++j){
            const V a=skin[N::offset(i,j)],b=skin[N::offset(i+1,j)];
            const V c=skin[N::offset(i,j+1)],d=skin[N::offset(i+1,j+1)];
            for(V normal:{cross(b-a,a-c),cross(d-c,b-d)}){
                assert(normal.len()>1.e-7f);
                minDot=fminf(minDot,dot(normal,dir(Tau*i/N::Sides))/normal.len());
            }
        }
    }
    std::printf("Royal neck: 80 jaw contacts x 97 poses, chin %.2f mm, seam error %.4f mm, min radial normal %.3f\n",
        maxTravel*1000,maxGap*1000,minDot);
    std::fflush(stdout);
    std::printf("Skin bridge: smallest midpoint overlap inside moving face %.3f mm\n",minOverlap*1000);
    assert(maxGap<1.e-6f&&maxTravel>.005f&&minDot>0&&minOverlap>.001f);
}
int main(){
    Mesh m;
    Court::charter(m);
    finiteParts(m,1.1f);
    for(int i=0;i<m.size;i++){
        V v=m.data[i].p;
        assert(fabsf(v.x)<.191f&&fabsf(v.y)<.151f&&v.z>.9578f&&v.z<.959f);
    }
    for(auto text:{"PACTVM","BAEBIVS.GLADIATOR","INARENAPROREGEPVGNABIT",
                   "SIADSVMMVMGRADVMVENERIT","LIBERTATEMACCIPIET","EXFIDEREGIS","SIGNVM.REGIVM"}){
        for(auto s=text;*s;++s){
            const char* stroke=Court::paths(*s);
            assert(*stroke);
            for(;*stroke;){
                if(*stroke==' '){++stroke;continue;}
                assert(stroke[0]>='0'&&stroke[0]<='8'&&stroke[1]>='0'&&stroke[1]<='9');
                stroke+=2;
            }
        }
    }
    m.size=0;Court::tunic(m);finiteParts(m,.85f);
    auto robe=std::make_unique<Court::RoyalCloth>();
    robe->step({},0);robe->draw(m);finiteParts(m,.9f);
    const auto topology=m.size;
    const auto initial=robe->coat.at(38,22).p;
    Court::RoyalCloth::Rig pose;
    for(int i=0;i<62;i++){
        float t=cap(i/30.f);
        pose.arms[1].wrist=mix({.089f,.343f,-.295f},{.39f,.11f,.065f},t);
        pose.arms[1].elbow=mix({-.033f,.321f,-.004f},{.175f,.302f,.026f},t);
        pose.origin.z=.012f*sinf(i*.13f);
        robe->step(pose,1.f/60);
        if(i%10==0){robe->draw(m);finiteParts(m,.98f);assert(topology==m.size);}
        for(int j=0;j<robe->Columns;j++){
            const auto& pin=robe->coat.at(j,0);
            assert((pin.p-pin.goal).len()<1.e-5f);
        }
    }
    assert(robe->steps==148&&robe->peakHem>.004f&&robe->peakSpeed>.05f);
    assert((robe->coat.at(38,22).p-initial).len()>.0005f);
    const auto last=robe->coat.at(38,22).p;
    robe->step(pose,0);
    assert((robe->coat.at(38,22).p-last).len()<1.e-6f);
    std::printf("Drape: %d vertices, motion %.2f cm, sag %.2f cm, capsule overlap %.3f mm\n",
        topology,100*robe->peakMove,100*robe->peakHem,1000*robe->deepest);
    robe->step({},.5f);assert(robe->steps==24);
    Court::Head shape;
    auto* file=std::fopen("Content/Field/Heads.bin","rb");
    if(file){
        for(int k=0;k<6;k++){
            std::int32_t sizes[2];assert(std::fread(sizes,4,2,file)==2);
            assert(sizes[0]>478&&sizes[0]<4096&&sizes[1]>0&&sizes[1]<8192);
            std::vector<V> points;
            std::vector<int> indices;
            for(int i=0;i<sizes[0];i++){
                float p[5];assert(std::fread(p,4,5,file)==5);
                points.push_back(V{p[0],p[1],p[2]}*.01f);
            }
            for(int i=0;i<sizes[1];i++){
                int id[3];assert(std::fread(id,4,3,file)==3);
                if(k==5){
                    shape.face.push_back({points.at(id[0]),points.at(id[1]),points.at(id[2])});
                    indices.insert(indices.end(),id,id+3);
                }
            }
            if(k==5)inspectNeck(points,indices);
        }
        std::fclose(file);
        assert(!shape.face.empty());
    }
    m.size=0;shape.diadem(m);finiteParts(m,.2f);
    float deepest=0;
    for(int i=0;i<Court::Head::Count;i++){
        const float a=i*Tau/Court::Head::Count;
        V point=shape.surface(a,Court::Head::elevation(a));
        assert(point.z>.038f&&point.z<.105f);
        float error=1;
        for(int j=0;j<m.size;j++)error=fminf(error,(m.data[j].p-point).len());
        // The lining must intersect the brow all the way around.
        assert(error<.0013f);deepest=fmaxf(deepest,error);
    }
    m.size=0;shape.hair(m);finiteParts(m,.21f);
    std::printf("Court: 80 lining stations within %.2f mm of %s. Charter, mantle and continuous sleeves finite.\n",
        deepest*1000,shape.face.empty()?"standalone test ellipsoid":"local portrait");
}
