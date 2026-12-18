#pragma once
#include "MountClearance.h"
#include "ForumArt.inl"

namespace Sand::Mounted {
using Profile=MountClearance::Mount;
inline constexpr Profile horse{};
inline constexpr float pole=.066f; // same base radius as battlefield and Fieldstone
inline constexpr float walker=Game::WalkingPost-pole;

// Local envelope in metres. The extremes of the Warhorse.glb coat above
// 36 cm over all six takes are -1.362 and +1.714 m in Gallop. The rounded
// ends need extra room for the outside hind leg and the flexing jaw.
// Keep O2's body and rider profile, widen the head by 6 cm for the neck.
inline constexpr float rear=1.43f, nose=1.73f, neck=horse.headRadius+.06f;
struct Hull { float start,end,radius; };
inline constexpr float shoulder=horse.halfLength-horse.halfWidth;
inline constexpr Hull parts[]={
    {horse.halfWidth-rear,shoulder,horse.halfWidth},
    {shoulder,nose-neck,neck},
    {0,0,horse.riderSide+horse.riderRadius}
};

// Reuse the closed processional leaves. The handles protrude farther than
// the boards, but do not span the centre seam. Compute this once, never in
// the contact loop. No coordinates for individual gates or poles are stored.
struct Portal {
    float seam=0,boards=0,iron=0,nearHandle=ArenaStory::Entry::Clearance,farHandle=0;
    Portal(){
        ParadeDoor door;
        paradeDoor(door);
        const auto& leaf=door.left;
        for(int i=0;i<leaf.handle.size;++i){
            const auto p=leaf.handle.data[i].p;
            iron=fmaxf(iron,p.x);
            nearHandle=fminf(nearHandle,fabsf(p.y));farHandle=fmaxf(farHandle,fabsf(p.y));
        }
        for(const Mesh* part:{&leaf.planks,&leaf.bands,&leaf.hinges}){
            for(int i=0;i<part->size;++i){
                const auto p=part->data[i].p;
                if(fabsf(p.y)<nearHandle)seam=fmaxf(seam,p.x);
                boards=fmaxf(boards,p.x);
            }
        }
    }
    float wall(V p,float r)const{
        using namespace ArenaStory::ForumArt;
        const float side=fminf(fabsf(p.x),fabsf(p.y));
        const float room=ArenaStory::Entry::Clearance-side-r;
        if(room<=0)return CameraEdge;
        const bool ring=side+r>=nearHandle&&side-r<=farHandle;
        const float leaf=GatePlane-(side+r<nearHandle?seam:ring?iron:boards);
        // Rejoin the safe stone perimeter before the jamb.
        return CameraEdge+(leaf-CameraEdge)*ArenaStory::Entry::ease(room/horse.halfWidth);
    }
};
inline const Portal& portal(){
    static const Portal geometry;
    return geometry;
}

inline V separate(V center,V forward,V obstacle,float radius,bool ridden){
    V away=obstacle-center;away.z=0;
    const float x=dot(away,forward);
    const V side=forward.right();
    if(fabsf(x)>nose+radius||fabsf(dot(away,side))>horse.riderSide+horse.riderRadius+radius)return {};
    V shift{};
    for(const auto& part:parts){
        if(!ridden&&part.start==part.end)continue;
        const float along=cap(dot(away,forward),part.start,part.end);
        const V offset=away-forward*along;
        const float reach=part.radius+radius;
        if(dot(offset,offset)>=reach*reach)continue;
        const float length=offset.len();
        const V normal=length>.0001f?offset*(1/length):side;
        const V correction=normal*(reach-length);
        away=away+correction;
        shift=shift+correction;
    }
    return shift;
}

// Wall contact can consume part of a pole correction when a turn wedges
// the horse between them. Search along the boundary for the nearer clear
// position instead of repeatedly pushing the horse into the same obstacle.
inline void rim(const Game& game,V& p,V forward,bool ridden){
    if(p.len()>game.radius())p=p.unit()*game.radius();
    for(const auto& part:parts){
        if(!ridden&&part.start==part.end)continue;
        for(float end:{part.start,part.end}){
            const V capCenter=p+forward*end;
            const float excess=capCenter.len()+part.radius-portal().wall(capCenter,part.radius);
            if(excess>0)p=p-capCenter.unit()*excess;
        }
    }
}

inline void perimeter(const Game& game,V& p,V forward,bool ridden){
    if(p.len()+nose<Game::PoleBand)return;
    rim(game,p,forward,ridden);
    if(!game.posts)return;
    for(int k=0;k<Game::PoleCount;++k){
        const V post=game.posts[k];
        if(fabsf(post.x-p.x)>nose+pole||fabsf(post.y-p.y)>nose+pole)continue;
        const V shift=separate(p,forward,post,pole,ridden);
        if(shift.len()<.00001f)continue;
        p=p-shift;
        rim(game,p,forward,ridden);
        if(separate(p,forward,post,pole,ridden).len()<.0001f)continue;
        const V tangent=p.unit().right();
        float nearest=2*(nose+pole);
        V best=p;
        for(float side:{-1.f,1.f}){
            float lo=0,hi=nearest;
            for(int step=0;step<15;++step){
                const float distance=(lo+hi)*.5f;
                V trial=p+tangent*(side*distance);
                rim(game,trial,forward,ridden);
                if(separate(trial,forward,post,pole,ridden).len()>.00001f)lo=distance;
                else{
                    nearest=hi=distance;
                    best=trial;
                }
            }
        }
        p=best;
    }
}
} // namespace Sand::Mounted

namespace Sand {
// Sole mounted contact path, invoked at the existing per-substep limitArena.
// The active duellists keep Game::update's own separation and attack ranges.
inline void resolveMounted(Game& game,Fighter& f){
    const bool ridden=game.a.mounted;
    V& center=ridden?game.a.p:game.parked;
    const V front=ridden&&game.a.face.len()>.5f?game.a.face.unit():dir(game.horseYaw);
    if(&f==&game.a){
        const V requested=center;
        for(int pass=0;pass<5;++pass){
            const V before=center;
            if(ridden&&game.card.teams()){
                for(const auto& lane:game.lanes){
                    for(const Fighter* other:{&lane.ally,&lane.rival})if(other->hp>0&&!other->prone())
                        center=center-Mounted::separate(center,front,other->p,Mounted::walker,true);
                }
            }
            Mounted::perimeter(game,center,front,ridden);
            if(dot(center-before,center-before)<1.e-10f)break;
        }
        auto& prior=game.rimPose;
        if(ridden){
            // When wedged against a post the next orientation may only fit
            // on the opposite side. Keep the last valid heading, slide in
            // the requested direction and retry the turn on the next step.
            const float dt=game.time-prior.time;
            const float turn=(front-prior.front).len()*Mounted::nose;
            const float stride=fminf(Game::Gallop*dt,(requested-prior.center).len()+turn);
            if(prior.bout==game.boutId&&dt>0&&requested.len()>Game::PoleBand&&
               (requested-prior.center).len()<=stride+.001f&&(center-prior.center).len()>stride+.001f){
                V slide=prior.center+(center-prior.center).unit()*stride;
                Mounted::perimeter(game,slide,prior.front,true);
                center=(slide-prior.center).len()<=stride+.001f?slide:prior.center;
                game.a.face=prior.front;
                game.horseYaw=atan2f(prior.front.y,prior.front.x);
            }
            prior={center,game.a.face.len()>.5f?game.a.face.unit():front,game.time,game.boutId};
            return;
        }
        prior={};
    }
    // Paired lanes move before the horse. Parked horses also occupy the
    // ground after dismount, without blocking a rider's remount command.
    game.limitGround(f);
    if((ridden&& &f==&game.b)||f.hp<=0||f.prone())return;
    for(int pass=0;pass<3;++pass){
        const V shift=Mounted::separate(center,front,f.p,Mounted::walker,ridden);
        if(dot(shift,shift)<1.e-10f)break;
        f.p=f.p+shift;
        game.limitGround(f);
    }
}
} // namespace Sand
