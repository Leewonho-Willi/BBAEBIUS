#include "../Source/BBAEBIUS/Scene.h"
using namespace Sand;
static Game game;
static Mesh fixedScene,actors;
static float info[54];
#define EXPORT(fn) extern "C" __attribute__((export_name(#fn)))
EXPORT(arena) Vertex* arena(){stadium(fixedScene);return fixedScene.data;}
EXPORT(vertices) int vertices(int dynamic){return dynamic?actors.size:fixedScene.size;}
EXPORT(stats) float* stats(){return info;}
EXPORT(tick) Vertex* tick(float dt,int keys){
    game.tick(dt,keys);
    moving(actors,game);
    Camera c(game);
    float* p=info;
    V views[]={c.eye,c.look};
    for(V v:views){*p++=v.x;*p++=v.y;*p++=v.z;}
    Fighter* pair[]={&game.a,&game.b};
    for(Fighter* f:pair){
        *p++=f->hp/f->maxHp;*p++=f->guard;*p++=f->breath;*p++=f->charging;
        *p++=f->target;*p++=f->bleed;*p++=f->lung;*p++=f->severed;
        *p++=f->broken;*p++=f->slow;*p++=f->swing;*p++=f->block;
        *p++=f->p.x;*p++=f->p.y;*p++=f->flash;
    }
    *p++=game.level;*p++=game.phase;*p++=game.wait;*p++=game.sounds;*p++=game.cheer;
    *p++=game.time;*p++=game.a.held;*p++=game.b.move;
    for(auto n:game.upgrades)*p++=n;
    for(Fighter* f:pair){
        *p++=f->warmth;*p++=f->legLost;*p++=f->headLost;
    }
    return actors.data;
}
