#include "../Source/BBAEBIUS/ForumArt.inl"
#define BBAEBIUS_COURSE_TEST
#include "../Source/BBAEBIUS/Forum.inl"
#undef BBAEBIUS_COURSE_TEST
#include <cassert>
#include <cstdio>
#include <limits>

using ArenaStory::Entry;
namespace Art=ArenaStory::ForumArt;
using Sand::V;
using Sand::Mesh;

static void door(){
    Sand::ParadeDoor model;
    Sand::paradeDoor(model);
    Mesh planks,iron;
    for(auto* leaf:{&model.left,&model.right}){
        Art::closed(planks,iron,*leaf);
        Mesh oak,hardware,wing;
        Art::moving(oak,hardware,*leaf);
        assert(oak.size==leaf->planks.size);
        assert(hardware.size==leaf->bands.size+leaf->handle.size);
        Art::copy(wing,oak);
        Art::copy(wing,hardware);
        assert(wing.size==leaf->planks.size+leaf->bands.size+leaf->handle.size);
        float gap=0;
        for(int index=0;index<=120;++index){
            const float lift=4.54f*Entry::ease(index/120.f);
            const float turn=Art::yaw(*leaf,lift),c=cosf(turn),s=sinf(turn);
            V axis=Art::west(leaf->pivot);
            const auto pose=Sand::paradeSwing(*leaf,Entry::opening(lift));
            float width=10;
            for(int j=0;j<wing.size;++j){
                const V p=wing.data[j].p;
                const V q=axis+V{p.x*c-p.y*s,p.x*s+p.y*c,p.z};
                // Compare the renderer transform with the team's module.
                assert((Art::west(pose.point(p+leaf->pivot))-q).len()<.00003f);
                assert(q.x>Entry::Door+.32f&&q.x<Entry::LeafEnd);
                assert(q.z>.023f&&q.z<5.801f);
                assert(std::abs(q.y)<2.85f);
                if(q.z>=5.f){
                    assert(q.x>-107.58f);
                    assert(q.y*q.y+(q.z-5)*(q.z-5)<2.99f*2.99f);
                }
                width=std::fmin(width,std::abs(q.y));
            }
            assert(width>=gap-.0001f);
            if(lift>=Entry::OpenLift)assert(width>=Entry::Clearance-.0001f);
            gap=width;
        }
        assert(gap<Entry::Clearance+.001f);
    }
    assert(planks.size+iron.size==14468*3);
    for(auto* m:{&planks,&iron})for(int i=0;i<m->size;++i)
        assert(Art::GatePlane-m->data[i].p.x>Art::CameraEdge);
    assert(Entry::opening(std::numeric_limits<float>::quiet_NaN())==0);
    assert(Entry::opening(-1)==0&&Entry::opening(9)==1);
}

static void passage(){
    for(int rate:{24,30,60,120,144}){
        for(float side:{-1.f,1.f}){
            Entry e;
            e.reset(true);
            assert(e.cameraFraction(-109,0,1.6f,4,0,0)<.2f);
            float x=Entry::Exit+1.f,y=0;
            e.collide(Entry::Start,0,x,y);
            assert(x==Entry::Door-.50f);
            x=Entry::Start;
            e.collide(Entry::Exit+1.f,0,x,y);
            assert(x==Entry::Exit);
            x=Entry::Start;
            for(int i=0;i<rate*3;++i){
                const float oldX=x,oldY=y;
                x+=6.44f/rate;
                y+=side*3.8f/rate;
                e.collide(oldX,oldY,x,y);
                e.tick(x,1.f/rate);
                if(x<Entry::Exit)assert(std::abs(y)<=Entry::Clearance-.399f);
                if(x>Entry::Door-.49f)assert(Entry::opening(e.lift)==1);
                if(e.entered)assert(x>=Entry::Exit);
            }
            assert(e.entered&&e.impacts==1);
            // Interior turning, exterior reverse views and grazing approach.
            assert(e.cameraFraction(-106,0,1.6f,0,side*4,0)<.56f);
            assert(e.cameraFraction(-103,side*2.5f,1.6f,-4,0,0)<.49f);
            assert(e.cameraFraction(-106,0,1.6f,-4,0,0)==1);
            assert(e.cameraFraction(-103,0,1.6f,-5,0,0)==1);
            x=Entry::Exit-.25f;y=side*2.45f;
            e.collide(Entry::Exit+.25f,y,x,y);
            assert(x==Entry::Exit);
            e.reset(false);
            assert(e.cameraFraction(-106,0,1.6f,0,side*4,0)==1);
        }
    }
}

static void gallery(){
    Mesh lamp,standard;
    const auto sockets=Sand::arenaBrazier(lamp,false,false);
    for(int i=0;i<4;++i){
        V fire=Art::flame(i);
        V foot=fire-sockets.fire;
        for(int j=0;j<lamp.size;++j){
            V p=lamp.data[j].p+foot;
            assert(std::abs(p.y)>Entry::Clearance&&std::abs(p.y)<Entry::Width);
            assert(p.z>=foot.z-.0001f&&p.z<fire.z+.04f);
        }
    }
    Sand::signifer(standard,false);
    for(int j=0;j<standard.size;++j){
        V v=standard.data[j].p;
        assert(2.79f-std::abs(v.x)>Entry::Clearance);
    }
    for(bool royal:{false,true}){
        Mesh seat;
        Sand::honorBox(seat,royal,true);
        for(int j=0;j<seat.size;++j){
            V vertex=seat.data[j].p;
            assert(std::abs(vertex.y)<.42f);
            assert(Art::SeatRadius-vertex.x>120.f&&Art::SeatRadius-vertex.x<124.8f);
            assert(Art::SeatFloor+vertex.z<13.3f);
        }
    }
    Sand::VelariumPanel panel;
    Mesh sail;
    int count=0;
    for(int i=0;i<Sand::Sectors;++i){
        sail.size=0;
        assert(Sand::velarium(sail,panel,i,0.f,.35f,0.f));
        for(int j=0;j<sail.size;++j)assert(sail.data[j].p.z+Art::SailLift>Art::Roof);
        count+=sail.size/3;
    }
    std::printf("West portal 14468 triangles, 5 rates, both shoulders, 22 canopy sectors (%d triangles) passed\n",count);
}

static void masonry(){
    constexpr int spans=Sand::Sectors*6;
    constexpr double turn=6.283185307179586,step=turn/spans;
    const double slope=std::tan(step*.5);
    struct Band { double distance,base,depth,height; };
    const Band bands[]={
        {12185+85,-60,315,359}, {12185+165,-60,315,359},
        {Sand::Cavea[1].radius-203,Sand::Cavea[1].base-304,342,294},
        {Sand::Cavea[2].radius-203,Sand::Cavea[2].base-304,342,294},
        {Sand::BackWall,Sand::Attic-508,668,503},
        {Sand::BackWall+369,Sand::Attic,105,679},
        {Sand::BackWall+66,Sand::Attic+1471,393,116}
    };
    double previousGap=0;
    float largest=0;
    for(const auto& band:bands){
        previousGap=std::fmax(previousGap,(2*band.distance+band.depth)*slope-(band.distance*step+4));
        V start[2],previous[2];
        for(int i=0;i<spans;++i){
            const V radial{float(std::cos(i*step)),float(std::sin(i*step)),0};
            const V center=radial*band.distance+Sand::Up*(band.base+band.height*.5);
            int faces=0;
            ArenaStory::Masonry::course(radial,radial.right(),Sand::Up,slope,
                band.distance,band.base,band.depth,band.height,[&](V a,V b,V c,V d){
                    const V normal=Sand::cross(b-a,d-a).unit();
                    assert(Sand::dot(normal,(a+b+c+d)*.25f-center)>0);
                    assert(Sand::dot(normal,Sand::cross(b-a,c-a))>0);
                    assert(Sand::dot(normal,Sand::cross(c-a,d-a))>0);
                    if(faces++==0){
                        if(i==0){start[0]=d;start[1]=c;}
                        else largest=fmaxf(largest,fmaxf((previous[0]-d).len(),(previous[1]-c).len()));
                        previous[0]=a;previous[1]=b;
                    }
                });
            assert(faces==6);
        }
        for(int k:{0,1})largest=fmaxf(largest,(start[k]-previous[k]).len());
    }
    assert(previousGap>12&&largest<.01f);
    std::printf("%d spans, %zu masonry courses, outer seam %.3f -> %.4f cm, six outward faces per block\n",
        spans,sizeof(bands)/sizeof(*bands),previousGap,largest);
}

int main(){
    masonry();
    door();
    passage();
    gallery();
}
