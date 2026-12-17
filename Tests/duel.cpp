#include <initializer_list>
#include "../Source/BBAEBIUS/Scene.h"
#include <cassert>
#include <cstdio>
using namespace Sand;
static bool near(float x,float y){return fabsf(x-y)<.002f;}
static void advance(Game& g,int n,int buttons=0){while(n-->0)g.tick(1.f/60,buttons);}
static void checkMesh(const Mesh& m){
    assert(m.size>0 && m.size%3==0);
    for(int i=0;i<m.size;i++){
        auto v=m.data[i];
        assert(isfinite(v.p.len())&&isfinite(v.n.len()));
    }
}
int main(){
    for(int i=0;i<7;i++){
        Fighter f;f.block=true;
        assert(f.receive(i,Chest,1,0)==0);
        assert(f.hp==100 && f.guard==100-Rules[i][0].guard);
        f.block=false;f.receive(i,Chest,1,0);
        assert(f.hp==100-Rules[i][1].hp);
        f.broken=1;f.receive(i,Chest,1,0);
        assert(f.hp==100-Rules[i][1].hp-Rules[i][2].hp);
    }
    puts("21 balance rows OK");
    Fighter f;
    f.dodge=.24f;assert(f.receive(Slash,Head,1,1)<0 && f.hp==100);
    f.dodge=0;f.block=true;f.guard=4;f.receive(Bash,Arm,1,1);
    assert(f.broken>0&&!f.block&&f.hp==100);
    puts("dodge and guard break OK");
    for(int fps: {30,60,120}){
        Game g;g.think=50;
        g.a.receive(Slash,Arm,1,1);assert(!g.a.severed);
        g.a.receive(Slash,Arm,1,1);assert(g.a.severed);
        float hp=g.a.hp;
        for(int i=0;i<fps;i++)g.tick(1.f/fps,Guard);
        assert(!g.a.block&&near(hp-g.a.hp,8)&&near(g.a.warmth,92.64f));
        assert(g.count>0);
        g.b.receive(Thrust,Chest,1,1);
        assert(g.b.lung==9);
        g.b.breath=.05f;
        g.tick(.02f,0);assert(g.phase==Reward);
        advance(g,61);advance(g,3,Two);
        assert(g.level==2 && g.upgrades[1]==1 && g.a.armor>.09f);
        assert(!g.a.severed&&g.a.warmth==100&&g.b.breath==100);
        g.a.receive(Slash,Leg,1,1);g.a.receive(Slash,Leg,1,1);
        assert(g.a.legLost&&g.a.hop>2);
        for(int i=0;i<fps;i++)g.tick(1.f/fps,Dodge);
        assert(!g.a.dodge&&g.phase==Fight);
        for(int i=0;i<fps*2;i++)g.tick(1.f/fps,0);
        assert(g.phase==Defeat && g.a.fall>0);
        advance(g,64);advance(g,1,Restart);
        assert(g.level==1&&!g.upgrades[1]&&!g.a.legLost);
        for(int i=0;i<3;i++)g.b.receive(Slash,Head,1,1);
        assert(g.b.headLost && g.b.hp==0);
        g.tick(.02f,0);assert(g.phase==Reward);
        Mesh m;advance(g,17);moving(m,g);checkMesh(m);
        g.round();g.a.hp=g.b.hp=0;
        g.tick(.02f,0);assert(g.phase==Defeat);
    }
    puts("injuries, collapse, reward and restart at 30/60/120 Hz OK");
    {
        Game camera;
        camera.think=10;
        camera.rotateView(Tau/4,.1f);
        advance(camera,6,Forward);
        assert(!camera.focused && near(camera.a.p.x,-1.65f) && camera.a.p.y>.33f);
        advance(camera,6,Focus);
        assert(camera.focused && dot(camera.forward(),(camera.b.p-camera.a.p).unit())>.999f);
        advance(camera,1);advance(camera,1,Focus);
        assert(!camera.focused);
        camera.round();
        assert(near(camera.yaw,0) && near(camera.elevation,0));
        camera.a.p={0,0,0};camera.b.p={-1.1f,0,0};
        camera.a.face=camera.b.face={1,0,0};
        camera.a.start(Slash,1,false);
        camera.strike(camera.a,camera.b,.32f);
        assert(camera.b.hp==camera.b.maxHp);
        camera.a.block=true;
        camera.b.start(Slash,1,false);
        camera.strike(camera.b,camera.a,.65f);
        assert(camera.a.hp<camera.a.maxHp && camera.a.guard==100);
    }
    puts("free camera, movement, focus and rear attack checks OK");
    Game g;
    advance(g,1,Aim);advance(g,1,0);advance(g,1,Aim);
    assert(g.a.target==Leg);
    g.round();
    for(int i=0;i<1500 && g.phase==Fight;i++)g.tick(1.f/60,Heavy|Forward|Focus);
    assert(g.phase==Reward);
    advance(g,64);advance(g,1,One);assert(g.level==2&&g.a.power>1);
    advance(g,3000);assert(g.phase==Defeat);
    puts("button-driven duel, AI victory and stage transition OK");
    Mesh m;stadium(m);checkMesh(m);
    printf("arena: %d triangles, ",m.size/3);
    moving(m,g);checkMesh(m);
    printf("actors: %d triangles OK\n",m.size/3);
}
