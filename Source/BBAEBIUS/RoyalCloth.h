#pragma once
#include "CourtDress.h"
#include <array>

// Short wool mantle, continuous elbow sleeves and embroidered cuffs.
// Positions and velocities are in world metres. Render vertices share
// the simulated lattice, including the gold edging on the moving fabric.
namespace Sand::Court {
struct RoyalCloth {
    struct Arm {V shoulder,elbow,wrist;};
    struct Rig {
        V origin{},front=X,side=Y,up=Up,neck{0,0,.356f},head{0,0,.492f};
        Arm arms[2]={
            {{.004f,-.239f,.293f},{-.033f,-.321f,-.004f},{.089f,-.343f,-.295f}},
            {{.004f,.239f,.293f},{-.033f,.321f,-.004f},{.089f,.343f,-.295f}}};
        V orient(V p)const{return front*p.x+side*p.y+up*p.z;}
        V local(V p)const{p=p-origin;return {dot(p,front),dot(p,side),dot(p,up)};}
        V place(V p)const{return origin+orient(p);}
        static Rig between(const Rig& a,const Rig& b,float t){
            Rig r;
            r.origin=mix(a.origin,b.origin,t);
            r.front=mix(a.front,b.front,t).unit();
            r.up=cross(r.front,mix(a.side,b.side,t)).unit();
            r.side=cross(r.up,r.front);
            r.neck=mix(a.neck,b.neck,t);r.head=mix(a.head,b.head,t);
            for(int i=0;i<2;i++)r.arms[i]={mix(a.arms[i].shoulder,b.arms[i].shoulder,t),
                mix(a.arms[i].elbow,b.arms[i].elbow,t),mix(a.arms[i].wrist,b.arms[i].wrist,t)};
            return r;
        }
    };
    static constexpr float Tick=1.f/120;
    struct Node {
        V p{},v{},from{},goal{},rest{},normal{};
        float mobile=1,limit=.08f,returning=0;
    };
    struct Link {int i,j;float rest,stiffness;};
    template<int Width,int Rows> struct Panel {
        static constexpr int count=Width*(Rows+1);
        std::array<Node,count> nodes{};
        std::vector<Link> links;
        static int id(int i,int j){return j*Width+(i+Width)%Width;}
        Node& at(int i,int j){return nodes[id(i,j)];}
        const Node& at(int i,int j)const{return nodes[id(i,j)];}
        void connect(){
            links.clear();links.reserve(6*count);
            for(int j=0;j<=Rows;j++)for(int i=0;i<Width;i++){
                int start=id(i,j);
                auto edge=[&](int dx,int dy,float stiffness){
                    if(j+dy>Rows)return;
                    const int end=id(i+dx,j+dy);
                    links.push_back({start,end,(nodes[start].rest-nodes[end].rest).len(),stiffness});
                };
                edge(1,0,.88f);edge(0,1,.92f); // weft, warp
                edge(1,1,.42f);edge(-1,1,.42f); // bias
                edge(2,0,.17f);edge(0,2,.20f); // bending
            }
        }
        void initialize(){
            for(auto& n:nodes){n.from=n.p=n.goal;n.v={};}
        }
        void integrate(){
            const float keep=expf(-7.8f*Tick);
            for(auto& n:nodes){
                n.from=n.p;
                if(!n.mobile){n.p=n.goal;continue;}
                n.p=n.p+n.v*(keep*Tick)+((n.goal-n.p)*n.returning-Up*9.81f)*(Tick*Tick);
            }
        }
        void relax(){
            for(const auto& e:links){
                auto& a=nodes[e.i];auto& b=nodes[e.j];
                const float w=a.mobile+b.mobile;
                if(w<=0)continue;
                const V v=b.p-a.p;
                const float length=v.len();
                if(length<1.e-6f)continue;
                const V delta=v*((length-e.rest)*e.stiffness/(w*length));
                a.p=a.p+delta*a.mobile;
                b.p=b.p-delta*b.mobile;
            }
            for(auto& n:nodes)if(n.mobile){
                const V diff=n.p-n.goal;
                const float rr=dot(diff,diff);
                if(rr>n.limit*n.limit)n.p=n.goal+diff*(n.limit/sqrtf(rr));
            }
        }
        void finish(){
            for(auto& n:nodes){
                const V v=(n.p-n.from)*(1.f/Tick);
                n.v=v*fminf(1.f,3.4f/fmaxf(.001f,v.len()));
            }
        }
        // Each quad is submitted counter-clockwise in the scene's Z-up frame.
        template<class Dye> void surface(Mesh& m,const Rig& r,Dye dye,bool reverse){
            for(int i=0;i<Width;i++)for(int j=0;j<=Rows;j++){
                auto& n=at(i,j);
                const V width=at(i+1,j).p-at(i-1,j).p;
                const V height=at(i,j?j-1:0).p-at(i,j<Rows?j+1:j).p;
                n.normal=cross(width,height).unit()*(reverse?-1.f:1.f);
            }
            for(int j=0;j<Rows;j++)for(int i=0;i<Width;i++){
                const auto color=dye(i,j);
                auto put=[&](int x,int y){
                    const auto& n=at(x,y);
                    m.put(r.local(n.p),{dot(n.normal,r.front),dot(n.normal,r.side),dot(n.normal,r.up)},color);
                };
                const int a=reverse?i+1:i,b=reverse?i:i+1;
                put(a,j+1);put(b,j+1);put(b,j);
                put(a,j+1);put(b,j);put(a,j);
            }
        }
    };
    static constexpr int Columns=80,Depth=22,Sides=24,Length=20;
    Panel<Columns,Depth> coat;
    Panel<Sides,Length> sleeves[2];
    Rig previous{};
    bool live=false;
    double remainder=0;
    unsigned steps=0;
    float deepest=0,peakMove=0,peakSpeed=0,peakHem=0;

    struct Capsule {
        V start,span;
        float inverse,radius;
        Capsule(V a,V b,float radiusIn):start(a),span(b-a),
            inverse(1.f/fmaxf(1.e-8f,dot(span,span))),radius(radiusIn){}
        V difference(V p)const{
            const V d=p-start;return d-span*cap(dot(d,span)*inverse);
        }
        void project(V& p,V fallback)const{
            V d=difference(p);
            const float rr=dot(d,d);
            if(rr>=radius*radius)return;
            p=p-d+(rr>1.e-10f?d*(radius/sqrtf(rr)):fallback*radius);
        }
    };
    struct Colliders {
        Capsule skin[6];
        explicit Colliders(const Rig& r):skin{
            {r.origin+r.up*.304f,r.neck,.098f},
            {r.neck,r.head,.087f},
            {r.arms[0].shoulder,r.arms[0].elbow,.103f},
            {r.arms[0].elbow,r.arms[0].wrist,.087f},
            {r.arms[1].shoulder,r.arms[1].elbow,.103f},
            {r.arms[1].elbow,r.arms[1].wrist,.087f}}{}
    };
    // A smoothly bent arm has a single skin from shoulder to wrist.
    // The cuff is attached to the forearm, so the hand can reach the seal.
    void sleeveGoals(const Rig& r,int arm,bool bind){
        auto& sleeve=sleeves[arm];
        const Arm& limb=r.arms[arm];
        const V above=(limb.elbow-limb.shoulder).unit();
        const V below=(limb.wrist-limb.elbow).unit();
        V guide=r.side;
        for(int j=0;j<=Length;j++){
            const float t=j/float(Length);
            V center=t<=.5f?mix(limb.shoulder,limb.elbow,t*2):mix(limb.elbow,limb.wrist,1.88f*(t-.5f));
            const V axis=mix(above,below,cap((t-.40f)*5)).unit();
            V h=cross(axis,guide);
            if(dot(h,h)<.01f)h=cross(axis,r.front);
            h=h.unit();guide=cross(h,axis).unit();
            const float thickness=.089f-.023f*t-.008f*cap((t-.85f)*7.f);
            for(int i=0;i<Sides;i++){
                auto& n=sleeve.at(i,j);
                float a=Tau*i/Sides;
                const V radial=h*cosf(a)+guide*sinf(a);
                const float gather=.0033f*sinf(7*a+4*t)+.0029f*cosf(13*t+3*a);
                n.goal=center+radial*(thickness+gather);
                if(bind){
                    n.rest=n.goal;n.mobile=j==0||j==Length?0.f:1.f;
                    n.limit=.012f+.018f*sinf(Tau*.5f*t);n.returning=350.f;
                }
            }
        }
    }
    RoyalCloth(){
        for(int i=0;i<Columns;i++)for(int j=0;j<=Depth;j++){
            auto& n=coat.at(i,j);const float t=j/float(Depth);
            n.rest=drape(Tau*i/Columns,1-t);
            n.mobile=j?1.f:0.f;
            n.limit=.008f+.125f*t;
            n.returning=54.f+360.f*sq(1-t);
        }
        coat.connect();
        for(int k=0;k<2;k++){sleeveGoals(Rig{},k,true);sleeves[k].connect();}
    }
    void targets(const Rig& r){
        const V bend=r.neck-r.place({0,0,.356f});
        for(int i=0;i<Columns;i++)for(int j=0;j<=Depth;j++){
            auto& n=coat.at(i,j);
            n.goal=r.place(n.rest)+bend*cap(1-j*.18f);
        }
        for(int k=0;k<2;k++)sleeveGoals(r,k,false);
    }
    void solve(const Rig& r){
        targets(r);
        Colliders hit(r);
        coat.integrate();
        for(auto& s:sleeves)s.integrate();
        for(int pass=0;pass<5;pass++){
            coat.relax();
            for(auto& n:coat.nodes)if(n.mobile){
                const V q=r.local(n.p);
                // Inner tunic is elliptical and tapers towards the neck.
                const float taper=cap((q.z-.175f)*5.3f);
                const float rx=.222f-.126f*taper,ry=.263f-.157f*taper;
                const float d=sq((q.x-.022f)/rx)+sq(q.y/ry);
                if(d<1&&q.z>-.39f){
                    const float scale=1.f/sqrtf(fmaxf(d,.000001f));
                    n.p=r.place({.022f+(q.x-.022f)*scale,q.y*scale,q.z});
                }
                for(const auto& body:hit.skin)body.project(n.p,r.up);
            }
            for(int arm=0;arm<2;arm++){
                auto& sleeve=sleeves[arm];
                sleeve.relax();
                const auto& a=r.arms[arm];
                Capsule upper(a.shoulder,a.elbow,.075f),lower(a.elbow,a.wrist,.056f);
                for(auto& n:sleeve.nodes)if(n.mobile){
                    upper.project(n.p,r.front);lower.project(n.p,r.front);
                }
            }
        }
        coat.finish();
        for(auto& s:sleeves)s.finish();
        ++steps;
    }
    void measure(const Rig& r){
        Colliders hit(r);
        for(const auto& n:coat.nodes){
            peakMove=fmaxf(peakMove,(n.p-n.goal).len());
            peakSpeed=fmaxf(peakSpeed,n.v.len());
            for(const auto& body:hit.skin)deepest=fmaxf(deepest,body.radius-body.difference(n.p).len());
        }
        for(int i=0;i<Columns;i++){
            const auto& n=coat.at(i,Depth);
            peakHem=fmaxf(peakHem,n.goal.z-n.p.z);
        }
    }
    void reset(){live=false;steps=0;peakHem=peakMove=peakSpeed=deepest=0;remainder=0;}
    void step(const Rig& r,float dt){
        if(!live||dt>.25f||(r.origin-previous.origin).len()>.60f||dot(r.front,previous.front)<.35f){
            reset();live=true;previous=r;targets(r);
            coat.initialize();
            for(auto& s:sleeves)s.initialize();
            // Pre-roll the cloth before the first visible shot.
            for(int i=0;i<24;i++)solve(r);
        }else if(dt>0){
            remainder+=dt;
            const int count=int((remainder+1.e-7)/Tick);
            for(int i=1;i<=count;i++)solve(Rig::between(previous,r,i/float(count)));
            if(count){remainder=fmax(0.,remainder-double(Tick)*count);previous=r;}
        }
        measure(previous);
    }
    void draw(Mesh& m){
        m.size=0;
        const Rig& r=previous;
        coat.surface(m,r,[](int i,int j){
            const int center=i<Columns/2?i:Columns-1-i;
            if(j<=4)return j==2?0x68182eu:Purple;
            if(j==Depth-1)return Braid;
            if(center<2)return Silk;
            if(center==2)return Oxide;
            return Velvet;
        },false);
        auto sample=[&](int i,int j,float raise=0.f){
            const auto& n=coat.at(i,j);
            return r.local(n.p+n.normal*raise);
        };
        // The facing closes the gap from the moving collar to the neck.
        const V neck=r.local(r.neck),head=r.local(r.head);
        auto inner=[&](int i){
            const float a=Tau*i/Columns;
            return neckOpening(a,neck,head);
        };
        for(int i=0;i<Columns;i++){
            V a=sample(i,0),b=sample(i+1,0),c=inner(i+1),d=inner(i);
            // A rolled inner collar overlaps the base of the fitted throat.
            // Its inside seam follows neck_01 even when the shoulders rise.
            const V out=dir(Tau*(i+.5f)/Columns);
            auto lip=[&](int k){
                const V n=dir(Tau*k/Columns);
                return inner(k)+n*.010f+Up*(.022f-.006f*n.x);
            };
            const V e=lip(i),f=lip(i+1);
            patch(m,a,b,f,e,Up+out,Purple);
            patch(m,e,f,c,d,Up-out,0x391323);
            patch(m,d,c,c-Up*.102f,d-Up*.102f,out*(-1),Purple);
            m.rod(e,f,.0016f,.0016f,Oxide,6,Up);
            for(int j:{0,1,4,Depth-2}){
                const float thick=j==0?.0024f:.0017f;
                m.rod(sample(i,j,.001f),sample(i+1,j,.001f),thick,thick,j==1?Brass:Braid,5,Up);
            }
            const int row=i%2?3:2;
            m.rod(sample(i,row,.001f),sample(i+1,5-row,.001f),.0012f,.0012f,Braid,5,Up);
        }
        const int pin=9;
        const auto& n=coat.at(pin,7);
        const V axis={dot(n.normal,r.front),dot(n.normal,r.side),dot(n.normal,r.up)};
        const V front=mix(axis,V{.8f,.5f,.3f},.38f).unit();
        fibula(m,sample(pin,7)+front*.026f,front);
        for(int arm=0;arm<2;arm++){
            auto& sleeve=sleeves[arm];
            // Close the open armhole under the edge of the mantle. A lifted
            // elbow can otherwise expose the original model through a slit.
            const V pivot=r.local(r.arms[arm].shoulder);
            const V inset=V{.015f,pivot.y*.61f,pivot.z+.040f};
            for(int i=0;i<Sides;i++){
                auto ring=[&](int k){return r.local(sleeve.at(k,0).p);};
                auto bend=[&](V p,float t){
                    V middle=mix(pivot,inset,t);
                    return middle+(p-pivot)*(1-.29f*t)+Up*(.011f*sinf(t*Tau*.5f));
                };
                for(int j=0;j<4;++j){
                    const V a=ring(i),b=ring(i+1);
                    const float u=j*.25f,v=u+.25f;
                    patch(m,bend(a,u),bend(b,u),bend(b,v),bend(a,v),mix(a,b,.5f)-pivot,Velvet);
                }
            }
            sleeve.surface(m,r,[](int,int j){
                if(j==Length-1||j==Length-3||j==Length-6)return Braid;
                return j>=Length-6?Purple:j>=Length/2?Silk:Velvet;
            },false);
            for(int i=0;i<Sides;i++){
                const V a=r.local(sleeve.at(i,Length).p),b=r.local(sleeve.at(i+1,Length).p);
                const V center=r.local(mix(sleeve.at(i,Length).p,sleeve.at((i+Sides/2)%Sides,Length).p,.5f));
                patch(m,a,b,mix(b,center,.35f),mix(a,center,.35f),Up*(-1.f),Braid);
                const int row=i%2?Length-4:Length-5;
                const auto& first=sleeve.at(i,row);
                const auto& last=sleeve.at(i+1,2*Length-9-row);
                m.rod(r.local(first.p+first.normal*.001f),r.local(last.p+last.normal*.001f),.001f,.001f,Braid,5);
            }
        }
    }
};
} // namespace Sand::Court
