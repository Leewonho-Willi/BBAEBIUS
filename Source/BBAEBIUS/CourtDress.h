#pragma once
#include "Scene.h"
#include <initializer_list>
#include <vector>

namespace Sand::Court {
// All dimensions, including the mesh fitted from the actor's portrait, are
// socket-local metres. The bind pose has +X forward, +Y right and +Z up.
constexpr V X={1,0,0},Y={0,1,0},Centre={.008f,0,.036f};
constexpr Tint Purple=0x471534,Velvet=0x6b1b39,Silk=0xc6ae81,
               Braid=0xd9a65c,Enamel=0x163b39,Oxide=0x67411d;

inline void patch(Mesh& m,V a,V b,V c,V d,V normal,Tint colour){
    if(dot(cross(b-a,c-a),normal)<0)m.quad(a,d,c,b,colour);
    else m.quad(a,b,c,d,colour);
}

struct Head {
    static constexpr int Count=80;
    struct Triangle{V a,b,c;};
    std::vector<Triangle> face;
    V surface(float a,float elevation)const{
        const V n=dir(a)*cosf(elevation)+Up*sinf(elevation);
        float distance=0;
        for(const auto& t:face){
            const V edge=t.b-t.a,other=t.c-t.a,h=cross(n,other);
            const float det=dot(edge,h);
            if(fabsf(det)<1.e-10f)continue;
            const V offset=Centre-t.a;
            float u=dot(offset,h)/det;
            if(u<-.0001f||u>1.0001f)continue;
            const V q=cross(offset,edge);
            float v=dot(n,q)/det;
            if(v<-.0001f||u+v>1.0001f)continue;
            distance=fmaxf(distance,dot(other,q)/det);
        }
        if(distance<.036f)distance=1/sqrtf(sq(n.x/.105f)+sq(n.y/.082f)+sq(n.z/.110f));
        return Centre+n*distance;
    }
    static float elevation(float a){return .325f+.132f*cosf(a);}
    static float hairline(float a){
        return -.86f+1.13f*cap((cosf(a)-.365f)*8.f)+.28f*cap((cosf(a)-.50f)*2.f)+.021f*sinf(9*a);
    }
    // Join the inside lining to the sampled skin. A freestanding cylinder
    // would leave visible daylight between the brow and the temple.
    void diadem(Mesh& m)const{
        V rail[Count][2],rim[Count][2];
        for(int i=0;i<Count;i++){
            const float a=i*Tau/Count;
            for(int j=0;j<2;j++){
                float e=elevation(a)+.158f*j;
                V p=surface(a,e),n=(p-Centre).unit();
                float hair=cap((e-hairline(a))/.12f);
                rim[i][j]=p-n*.0012f;
                rail[i][j]=p+n*(.0042f+.008f*hair);
            }
        }
        for(int i=0;i<Count;i++){
            const int k=(i+1)%Count;
            const float a=Tau*i/Count;
            patch(m,rail[i][0],rail[k][0],rail[k][1],rail[i][1],dir(a),Brass);
            for(int j=0;j<2;j++){
                patch(m,rim[i][j],rim[k][j],rail[k][j],rail[i][j],Up*(j?1.f:-1.f),Oxide);
                m.rod(rail[i][j],rail[k][j],.0018f,.0018f,Braid,8);
            }
            V n=dir(a);
            V bead=mix(rail[i][0],rail[i][1],.47f);
            m.rod(bead,bead+n*.0016f,.0017f,.0012f,i%4?Gold:Enamel,8,Up);
        }
        // Paired repoussé olive leaves, curved along the band with a raised vein.
        for(float s:{-1.f,1.f})for(int i=1;i<19;i++){
            int j=s>0?i*2:Count-i*2;
            int k=s>0?j-2:(j+2)%Count;
            V n=dir(Tau*j/Count);
            V p=rail[j][1]+n*.0009f-Up*.0035f;
            V q=rail[k][1]+n*.004f+Up*(.021f+.006f*cosf(i*2.1f));
            V axis=(q-p).unit(),across=cross(n,axis).unit();
            auto leaf=[&](int step,float t){
                float u=step/6.f;
                return mix(p,q,u)+(n*(.0032f-.0022f*fabsf(t))+across*(.006f*t))*sinf(u*Tau*.5f);
            };
            for(int part=0;part<6;part++){
                V v=leaf(part,0),w=leaf(part+1,0);
                for(float b:{-1.f,1.f})patch(m,v,w,leaf(part+1,b),leaf(part,b),n,b<0?Brass:Braid);
                m.rod(v,w,.00062f,.00045f,Gold,5,Up);
            }
        }
        V p=mix(rail[0][0],rail[0][1],.52f);
        m.rod(p,p+X*.004f,.013f,.012f,Braid,28,Up,.81f);
        m.rod(p+X*.004f,p+X*.006f,.0098f,.0096f,Oxide,28,Up,.81f);
        m.rod(p+X*.006f,p+X*.009f,.0086f,.0065f,Enamel,16,Up,.78f);
    }
    void hair(Mesh& m)const{
        constexpr int Rows=25;
        V base[Count][Rows+1];
        for(int i=0;i<Count;i++){
            const float a=Tau*i/Count;
            for(int j=0;j<=Rows;j++){
                const float u=j/float(Rows);
                const float e=hairline(a)*(1-u)+Tau*.25f*u;
                const V point=surface(a,e);
                base[i][j]=point+(point-Centre).unit()*(.0038f+.0039f*u-.0052f*(j==0));
            }
        }
        // Interpolate on the fitted cap. Keep the silhouette and overlap the
        // roots without repeating a radial ring of identical cylinder ends.
        auto scalp=[&](float a,float u){
            float x=(a/Tau+2)*Count;
            const int i=int(x)%Count,k=(i+1)%Count;
            x-=int(x);
            float y=cap(u,0,.9999f)*Rows;
            const int j=int(y);
            return mix(mix(base[i][j],base[k][j],x),
                       mix(base[i][j+1],base[k][j+1],x),y-j);
        };
        for(int i=0;i<Count;i++){
            const int k=(i+1)%Count;
            for(int j=0;j<Rows;j++){
                const V n=(base[i][j]-Centre).unit();
                const float amount=cap((fabsf(n.y)-.5f)*2)*cap(1-n.z);
                const int first=m.size;
                patch(m,base[i][j],base[k][j],base[k][j+1],base[i][j+1],n,
                    shade(0x453932,1.f+.25f*amount));
                for(int q=first;q<m.size;q++)m.data[q].n=(m.data[q].p-Centre).unit();
            }
        }
        Dice dice{76231};
        for(int lock=0;lock<610;lock++){
            const float a=Tau*dice.roll(),u=lock<214?0.f:.91f*dice.roll();
            const float wave=.011f+.045f*dice.roll();
            const float sweep=(.20f+.23f*dice.roll())*sinf(a)+.05f;
            const float length=.18f+.25f*dice.roll();
            const float phase=Tau*dice.roll();
            for(int strand=0;strand<6;strand++){
                const float root=a+.048f*(dice.roll()-.5f);
                const float terminus=fmaxf(0,u+.057f*dice.roll()-.022f);
                const float start=fminf(.995f,terminus+length+.12f*dice.roll());
                const float lift=.0004f+.0018f*dice.roll();
                const float halfWidth=.00013f+.00025f*dice.roll();
                const bool pale=dice.roll()<.09f+.28f*fabsf(sinf(a))*(1-u);
                const Tint tone=shade(pale?0x887d70:0x51473e,.78f+.36f*dice.roll());
                V lastA{},lastB{};
                for(int j=0;j<=10;j++){
                    const float t=j*.10f,arc=sinf(t*Tau*.5f);
                    const float ang=root+sweep*(t-1)+wave*arc*sinf(phase+5*t);
                    const V point=scalp(ang,start+(terminus-start)*t);
                    const V n=(point-Centre).unit();
                    const V mid=point+n*(.00034f+lift*arc);
                    const V side=dir(ang+Tau*.25f)*(halfWidth*(.08f+.92f*arc));
                    if(j){
                        const int first=m.size;
                        patch(m,lastA,lastB,mid+side,mid-side,n,tone);
                        for(int q=first;q<m.size;q++)m.data[q].n=(m.data[q].n*.21f+n*.79f).unit();
                    }
                    lastA=mid-side;lastB=mid+side;
                }
            }
        }
    }
};

// Both the cloth facing and the skin end at this ring in the spine frame.
// The pin at the nape sits higher than the front of the throat.
inline V neckOpening(float a,V neck,V head){
    return mix(neck,head,.215f)+V{.012f+.075f*cosf(a),.079f*sinf(a),-.034f*cosf(a)};
}

// The royal portrait is a closed skull. Bind each upper neck vertex to a
// triangle on its actual underside, including the part that moves in speech.
// A single horizontal ring misses the sloped jaw by several centimetres.
struct Throat {
    static constexpr int Sides=80,Rows=12,Count=Sides*(Rows+1);
    struct Pin {
        int a=-1,b=0,c=0;
        float u=0,v=0;
        template<class Read> V sample(Read point)const{
            return point(a)*(1-u-v)+point(b)*u+point(c)*v;
        }
    };
    Pin ring[Sides]{};
    template<class Read,class Index>
    bool fit(int indices,Read point,Index index){
        for(int i=0;i<Sides;++i){
            const auto axis=dir(Tau*i/Sides);
            const V p={.005f+.054f*axis.x,.052f*axis.y,0};
            float bottom=.01f;
            Pin best;
            for(int j=0;j+2<indices;j+=3){
                const int a=index(j),b=index(j+1),c=index(j+2);
                const V origin=point(a),e=point(b)-origin,h=point(c)-origin,d=p-origin;
                const float det=e.x*h.y-e.y*h.x;
                if(fabsf(det)<1.e-10f)continue;
                const float u=(d.x*h.y-d.y*h.x)/det,v=(e.x*d.y-e.y*d.x)/det;
                if(u<-.00001f||v<-.00001f||u+v>1.00001f)continue;
                const float z=origin.z+u*e.z+v*h.z;
                if(z<bottom){bottom=z;best={a,b,c,u,v};}
            }
            if(best.a<0||bottom>-.015f||bottom<-.115f)return false;
            ring[i]=best;
        }
        return true;
    }
    static int offset(int i,int j){return j*Sides+(i+Sides)%Sides;}
    // At each boundary the skin continues a few millimetres inside its
    // neighbour to leave no open edge during a nod or under a moving chin.
    static V section(V jaw,V opening,V outer,float a,float t){
        const float u=cap(t),wave=4*u*(1-u);
        const float ca=cosf(a),sa=sinf(a);
        const float tendon=expf(-sq((fabsf(sa)-(.82f-.51f*u))/.17f))*cap(1.6f*ca);
        const float throat=expf(-sq(sa/.23f)-sq((u-.49f)/.25f))*cap(ca);
        const float radius=wave*(-.0037f+.0034f*tendon+.0036f*throat);
        return mix(jaw+Up*.0035f,opening,u)+outer*radius;
    }
};
// Cutting pattern in the spine bind frame. The mantle and the sleeves
// are integrated in world space by RoyalCloth. Only the under-tunic is fitted.
inline V drape(float a,float t){
    const float ca=cosf(a),sa=sinf(a),side=sa*sa;
    const float roll=cap((t-.51f)/.49f),turn=roll*roll*(1.3f-.3f*roll);
    const float hem=-.53f+.335f*fmaxf(0,ca)+.66f*side*side+.02f*sa;
    const float curl=t*.41f+.19f*ca-.22f*sa;
    const float grain=.004f*sinf(21*a+2*t)+.008f*cosf(15*a-1.5f*t);
    const float fold=(grain+.014f*sinf(11*(a+curl))+.008f*cosf(7*a+1.7f*t+sa))*(1.f-.86f*turn);
    const float w=.279f+.067f*side-(.158f+.067f*side)*turn+fold*.65f;
    const float x=.236f-.122f*turn+fold*.76f;
    const float top=.422f-.053f*ca-.005f*sa;
    return {.017f+x*ca,w*sa,hem+(top-hem)*sinf(t*1.5707963f)+.012f*sinf(4*a+.38f)*sinf(t*3.14159265f)};
}
inline void tunic(Mesh& m){
    constexpr int Steps=96,Rows=26;
    auto chest=[](float a,float t){
        const float peak=cap((t-.72f)/.28f);
        const float fold=.006f*sinf(21*a+3*t)+.005f*sinf(13*a-2*t)+.002f*cosf(39*a);
        const float x=.174f+.019f*sinf(t*2.f)-.102f*peak+fold;
        const float y=.217f+.029f*t-.156f*peak+fold;
        return V{.022f+x*cosf(a),y*sinf(a),-.375f+.756f*t-.042f*peak*cosf(a)};
    };
    for(int i=0;i<Steps;i++){
        const float a=i*Tau/Steps,b=(i+1)*Tau/Steps;
        for(int j=0;j<Rows;j++){
            const float u=j/float(Rows),v=(j+1)/float(Rows);
            patch(m,chest(a,u),chest(b,u),chest(b,v),chest(a,v),dir(a)+Up*u*u,
                  j>=Rows-6?Purple:j==1||j==3?Braid:Silk);
        }
    }
}
inline void fibula(Mesh& m,V pin,V n){
    V l=cross(n,Up).unit(),r=cross(n,l);
    m.rod(pin-n*.027f,pin+n*.006f,.047f,.054f,Brass,48,l);
    m.rod(pin+n*.006f,pin+n*.010f,.054f,.05f,Braid,48,l);
    m.rod(pin+n*.010f,pin+n*.012f,.045f,.044f,Oxide,48,l);
    for(int i=0;i<16;i++){
        float a=Tau*i/16;
        V edge=pin+n*.012f+(l*cosf(a)+r*sinf(a))*.041f;
        m.rod(edge,pin+n*.017f,.003f,.006f,Braid,8,n);
        m.rod(edge,edge+n*.0035f,.003f,.002f,Gold,8,l);
    }
    m.rod(pin+n*.016f,pin+n*.022f,.021f,.019f,Braid,32,l);
    m.rod(pin+n*.022f,pin+n*.031f,.016f,.011f,Enamel,18,l);
}
 } // namespace Sand::Court
