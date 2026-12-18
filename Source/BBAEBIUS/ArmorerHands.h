#pragma once
#include "Scene.h"
#include <initializer_list>

namespace Sand {
namespace Shop {
namespace Glovework {

// Local dimensions below are millimetres from the tray centre along X, its
// outer edge along Y and the counter along Z. Generate a left hand and
// reflect Y, vertex normals AND triangle winding for the merchant's right.
constexpr Tint Hide=0x935834,Edge=0xb57748,Wax=0xe4b97b,Crease=0x58301f;
constexpr Tint Welt=0x613521,Strap=0x704027,Sleeve=0x812f28,Shadow=0x281a1b;
constexpr float SidePad=.20f,ThumbPad=35.20f;

inline V normal(V a){return a*(1.f/fmaxf(.0000001f,a.len()));}
struct Glove {
    Mesh& out;
    V origin;
    float side,lift,drive,reach;
    float retract=0;
    void add(const Vertex& a){
        out.put({origin.x+.001f*a.p.x,origin.y+.001f*side*a.p.y,1.02f+.001f*a.p.z},
                {a.n.x,side*a.n.y,a.n.z},a.color);
    }
    void triangle(const Vertex& a,const Vertex& b,const Vertex& c){
        add(a);add(side>0?b:c);add(side>0?c:b);
    }
    void flat(V a,V b,V c,Tint shadeColor){
        V n=normal(cross(b-a,c-a));
        triangle({a,n,shadeColor},{b,n,shadeColor},{c,n,shadeColor});
    }

    // A closed, swept surface. Angular samples wrap exactly and each shared
    // normal follows both the taper and the changing direction of the joint.
    template<int Rows,int Sides,class Sample>
    void loft(Sample sample){
        Vertex grid[Rows][Sides];
        for(int j=0;j<Sides;++j){
            const float angle=Tau*j/Sides;
            const float u=cosf(angle),v=sinf(angle);
            for(int i=0;i<Rows;++i)grid[i][j]=sample(i,j,u,v);
        }
        for(int i=0;i<Rows;++i){
            const int lo=i?i-1:0,hi=i+1<Rows?i+1:i;
            for(int j=0;j<Sides;++j){
                const V across=grid[i][(j+1)%Sides].p-grid[i][(j+Sides-1)%Sides].p;
                const V along=grid[hi][j].p-grid[lo][j].p;
                grid[i][j].n=normal(cross(across,along));
            }
        }
        for(int i=1;i<Rows;++i)for(int j=0;j<Sides;++j){
            const int k=(j+1)%Sides;
            triangle(grid[i-1][j],grid[i-1][k],grid[i][k]);
            triangle(grid[i-1][j],grid[i][k],grid[i][j]);
        }
        for(int end=0;end<2;++end){
            const auto& ring=grid[end?Rows-1:0];
            V centre={};
            for(const auto& vert:ring)centre=centre+vert.p;
            centre=centre*(1.f/Sides);
            for(int j=0;j<Sides;++j){
                const int k=(j+1)%Sides;
                flat(centre,ring[end?j:k].p,ring[end?k:j].p,ring[j].color);
            }
        }
    }
    // Raised waxed linen, rolled piping and the brass buckle hardware.
    void cord(V a,V b,float radius,Tint color,int count=5){
        const V w=normal(b-a);
        const V u=normal(cross(w,fabsf(w.z)<.87f?Up:V{1,0,0})),v=cross(w,u);
        V last=u;
        for(int j=1;j<=count;++j){
            const float angle=Tau*j/count;
            V next=j==count?u:u*cosf(angle)+v*sinf(angle);
            Vertex p={a+last*radius,last,color},q={a+next*radius,next,color};
            Vertex r={b+next*radius,next,color},s={b+last*radius,last,color};
            triangle(p,q,r);triangle(p,r,s);
            flat(a,q.p,p.p,color);flat(b,s.p,r.p,color);
            last=next;
        }
    }

    // Four distinct distal pads, two interphalangeal centres and a knuckle.
    // The thumb opposes the four fingers from above. Only 5 mm of daylight
    // separates the tray from the counter, so no finger can fit underneath.
    struct Digit {
        V pad,distal,middle,root;
        float radius;
    };
    static constexpr Digit anatomy(int id){
        constexpr Digit shapes[]={
            {{43,8.0f,20},{46,9.3f,36},{62,13,56},{94,14,74},9.0f},
            {{65,8.6f,17},{69,11,34},{83,21,55},{111,30,70},9.6f},
            {{88,8.1f,18},{92,13,33},{104,31,51},{130,44,65},9.1f},
            {{110,7.0f,23},{116,13,34},{129,34,45},{146,57,57},8.0f},
            {{86,-19,46},{109,-25,48},{136,-24,63},{161,-6,80},11.9f}
        };
        return shapes[id];
    }
    void digit(int id){
        const Digit finger=anatomy(id);
        const bool thumb=id==4;
        const float r=finger.radius;
        // Finger pads remain planted while the proximal joints take up load.
        const V a=finger.pad,b=finger.distal;
        const V c=finger.middle+V{-.74f*drive,.35f*lift,.55f*lift+drive};
        const V d=finger.root+V{0,0,lift};
        const V bones[]={a,b,c,d};
        const V tangent[]={b-a,(c-a)*.5f,(d-b)*.5f,d-c};
        struct Row {float t,radius;Tint tone;};
        constexpr Row folds[]={
            {-.955f,.30f,Hide},{-.72f,.72f,Edge},{-.39f,.95f,Edge},{0,1,Hide},
            {.30f,.99f,Hide},{.57f,.95f,Hide},{.74f,.94f,Hide},{.83f,.89f,Crease},
            {.94f,1.f,Hide},{1.08f,1.04f,Edge},{1.22f,.98f,Hide},{1.52f,.97f,Hide},
            {1.71f,.98f,Hide},{1.81f,.95f,Crease},{1.89f,1.025f,Edge},
            {2.01f,1.09f,Hide},{2.14f,1.07f,Hide},{2.23f,1.01f,Crease},
            {2.34f,1.02f,Hide},{2.66f,1.055f,Hide},{2.91f,1.15f,Edge},
            {3.05f,1.18f,Hide},{3.31f,1.16f,Hide}
        };
        constexpr int count=sizeof(folds)/sizeof(folds[0]);
        struct Frame {V p,u,v;};
        Frame frames[count];
        for(int i=0;i<count;++i){
            const float t=folds[i].t;
            V p,axis;
            if(t<0){axis=normal(tangent[0]);p=a+axis*(r*t);}
            else if(t>=3){axis=normal(tangent[3]);p=d+tangent[3]*(t-3);}
            else{
                const int k=int(t);
                const float f=t-k;
                const V ab=bones[k+1]-bones[k],left=tangent[k],right=tangent[k+1];
                const V q=ab*3-left*2-right,z=left+right-ab*2;
                p=bones[k]+left*f+q*(f*f)+z*(f*f*f);
                axis=normal(left+q*(2*f)+z*(3*f*f));
            }
            const V guide=thumb?Up:V{0,1,0};
            const V u=normal(guide-axis*dot(guide,axis));
            frames[i]={p,u,cross(axis,u)};
        }
        loft<count,12>([&](int i,int j,float u,float v){
            const Row row=folds[i];
            const Frame& basis=frames[i];
            // A rolled welt follows both sides of each finger. The distal
            // contact flattens against the board instead of crossing it.
            const bool seam=(j==3||j==9)&&i>1;
            const float size=r*row.radius+(seam?.44f:0);
            V p=basis.p+basis.u*(size*u)+basis.v*(size*v*(thumb?1.065f:.96f));
            if(thumb)p.z=fmaxf(p.z,ThumbPad);
            else p.y=fmaxf(p.y,SidePad);
            const float worn=.95f+.073f*u+.036f*sinf(float(id+3*j+5*i));
            return Vertex{p,{},shade(seam?Welt:row.tone,worn)};
        });
    }

    void palm(){
        // Oblique metacarpal fan. The little finger sits lower and farther
        // back than the index. The thenar pad rolls onto the inboard side.
        struct Slice {V centre,across,depth;Tint dye;};
        constexpr Slice layers[]={
            {{110,34,65},{24,22,-9},{-2,3,8},Crease},
            {{119,35,68},{30,27,-11},{-4,4,14},Hide},
            {{128,34,71},{31,31,-12},{-5,5,17},Edge},
            {{139,31,75},{27,36,-11},{-5,5,20},Hide},
            {{151,26,79},{21,40,-10},{-5,6,21},Hide},
            {{164,21,84},{15,40,-8},{-4,6,22},Hide},
            {{178,17,88},{9,38,-6},{-3,5,21},Hide},
            {{190,15,91},{6,35,-5},{-2,5,21},Hide},
            {{197,14,93},{4,34,-4},{-2,4,20},Welt},
            {{202,13,94},{2,35,-3},{-1,4,22},Hide},
            {{208,13,95},{1,33,-3},{0,3,21},Hide},
            {{218,13,96},{0,32,-3},{0,3,20},Welt}
        };
        constexpr int count=sizeof(layers)/sizeof(layers[0]);
        auto surface=[&](int i,float u,float v){
            const auto& s=layers[i];
            V p=s.centre+s.across*u+s.depth*v;
            const float dorsal=fmaxf(0,v);
            const float corded=.5f+.5f*cosf(13.f*u+.08f*i);
            const float tension=(i<3?1.85f:i<7?1.15f:.42f)+.45f*drive;
            p.z+=lift+tension*corded*corded*dorsal*dorsal;
            p.y-=fmaxf(0,-u)*fmaxf(0,-v)*(i>2&&i<7?8:2);
            return p;
        };
        loft<count,28>([&](int i,int j,float u,float v){
            const Tint tone=j==1||j==13?Welt:layers[i].dye;
            return Vertex{surface(i,u,v),{},shade(tone,.91f+.11f*v+.043f*sinf(float(7*j+i)))};
        });
        // Split stitches climb both edges of the leather back panel.
        for(float sign : {-1.f,1.f})for(int i=2;i<8;++i){
            const V off=V{0,sign*.4f,.58f};
            const V a=surface(i,sign*.8660254f,.5f)+off;
            const V b=surface(i+1,sign*.8660254f,.5f)+off;
            cord(mix(a,b,.12f),mix(a,b,.82f),.63f,Wax);
        }
    }

    // The elbow opens out as the tray is withdrawn. The distance to the
    // wrist remains 282 mm at both ends of the reach.
    V wrist()const{return {228,13,96+lift};}
    V forearm()const{
        // Opening the elbow on the empty stroke keeps the weight off the
        // thumb. Solve X last so the forearm cannot stretch.
        const float dy=137-83*reach+lift*2.1f+26*retract-7*drive;
        const float dz=112-32*reach+lift+12*retract-4*drive;
        return {sqrtf(282*282-dy*dy-dz*dz),dy,dz};
    }
    V cuffPoint(float x,float u,float v,float radius)const{
        V axis=forearm(),p=wrist();
        const float t=fmaxf(x-p.x,0)/axis.x;
        p.z+=fminf(0,x-p.x)*.12f;
        p.x=x;p.y+=t*axis.y;p.z+=t*axis.z;
        return p+V{0,u*radius,v*radius*.78f};
    }
    void cuff(){
        struct EdgeRow {float x,r;Tint dye;};
        constexpr EdgeRow rows[]={
            {201,33,Welt},{206,37,Edge},{210,36,Crease},{214,38,Hide},
            {218,38,Hide},{221,42,Crease},{223,42,Strap},{237,42,Strap},
            {240,41,Welt},{243,40,Hide},{250,43,Hide},{258,44,Welt},
            {262,47,Edge},{267,47,Hide},{271,45,Crease}
        };
        constexpr int count=sizeof(rows)/sizeof(rows[0]);
        loft<count,24>([&](int i,int j,float u,float v){
            const EdgeRow row=rows[i];
            const float ridges=(i>=5&&i<=8?.20f:.83f)*sinf(float(j)*Tau/6.f+i*.43f);
            return Vertex{cuffPoint(row.x,u,v,row.r+ridges),{},shade(row.dye,.95f+v*.08f)};
        });
        auto strap=[&](float x,float t,float r){
            return cuffPoint(x,sinf(t),cosf(t),r);
        };
        for(int i=-5;i<=5;++i)
            cord(strap(255,i*.23f,44.5f),strap(255,i*.23f+.137f,44.5f),.68f,Wax);
        for(float x : {221.f,239.f})for(int n=0;n<4;++n){
            const float t=-.82f+n*.18f;
            cord(strap(x,t,44),strap(x,t+.18f,44),1.48f,Brass,7);
        }
        for(float t : {-.82f,-.10f}){
            cord(strap(221,t,44),strap(228,t,44),1.42f,Brass,7);
            cord(strap(228,t,44),strap(239,t,44),1.42f,Brass,7);
        }
        cord(strap(231,-.83f,45),strap(231,-.52f,45),1.1f,Gold,7);
        for(float t : {.22f,.56f})
            cord(strap(230,t,41),strap(230,t,45),2.38f,Brass,9);
    }

    void cloth(){
        // Gathered linen below the glove cuff and compression folds at
        // the elbow. A dark return continues into the booth behind x=0.
        struct Pleat {float time,r;Tint dye;};
        constexpr Pleat folds[]={
            {.068f,31,Shadow},{.110f,36,Sleeve},{.166f,39,Sleeve},
            {.212f,45,0x923729},{.252f,42,Sleeve},{.281f,47,0x983e32},
            {.355f,49,Sleeve},{.441f,52,0x762924},{.584f,56,Sleeve},
            {.65f,54,0x672621},{.699f,58,Sleeve},{.767f,56,0x682924},
            {.82f,60,Sleeve},{.89f,58,0x662623},{.94f,60,0x57211f},
            {1.f,58,0x49201d},{1.07f,62,0x411c1a},{1.16f,65,0x381918},
            {1.32f,66,Shadow},{1.52f,69,0x181217},{1.76f,69,0x120e11},{2.f,63,0x100d0f}
        };
        constexpr int count=sizeof(folds)/sizeof(folds[0]);
        const V lower=forearm(),upper={316,-84,104};
        const V joint=(lower+upper)*.5f;
        const V elbow=wrist()+lower;
        loft<count,20>([&](int i,int j,float u,float v){
            const float f=folds[i].time;
            const float t=f>1?f-1:f;
            const V centre=f<=1?wrist()+lower*t+(joint-lower)*(t*t*(t-1)):
                elbow+upper*t+(joint-upper)*(t*sq(1-t));
            const float roll=Tau*j/20+f*.54f+.042f*lift+.21f*retract*f;
            const float ripple=(.051f*cosf(5*roll+f)+.029f*sinf(8*roll-4*f))*(f<1.1f?1.f:.52f);
            const float radius=folds[i].r*(1+ripple);
            const V p=centre+V{2.45f*sinf(roll*3+f*6),u*radius,v*radius*.90f};
            return Vertex{p,{},shade(folds[i].dye,.95f+ripple+.075f*v)};
        });
    }
    void build(){
        for(int i=0;i<5;++i)digit(i);
        palm();cuff();cloth();
    }
};
} // namespace Glovework

inline float trayX(float show,float serve){
    return .28f-cap(show)*(.48f+.49f*cap(serve));
}

// Append rather than clear. Every frame, even a retracted pair of hands,
// has an identical triangle layout for the procedural mesh update path.
inline void hands(Mesh& m,float clock,float show,float serve,float centerY,float halfWidth){
    const float x=trayX(show,serve);
    const float reach=cap((.28f-x)/.97f);
    const float visible=cap(show),forward=cap(serve);
    // Serve stays at one while the empty tray is brought back. Ease in
    // and out at both stops without integrating velocity across frames.
    const float turn=4*visible*(1-visible);
    const float pull=forward*turn*turn;
    const float load=4*forward*(1-forward);
    for(float side : {-1.f,1.f}){
        // The supporting hand takes the load just before its partner.
        const float drive=visible*load*(1+side*.34f*(1-2*forward));
        const float retract=pull*(1+side*.31f*(2*visible-1));
        const float lift=(1.24f+side*.12f)*sinf(clock*1.51f)+.45f*sinf(clock*3.02f)+1.65f*drive+.95f*retract;
        Glovework::Glove glove{m,{x,centerY+side*halfWidth,1.02f},side,lift,drive,reach,retract};
        glove.build();
    }
}
} // namespace Shop
} // namespace Sand
