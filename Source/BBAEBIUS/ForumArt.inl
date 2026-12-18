#pragma once
#include "../Studio/Prologue/Entry.h"
#include "ArenaBrazier.h"
#include "HonorBox.h"
#include "ParadeDoor.h"
#include "Signifer.h"
#include "Velarium.h"
#include "Cavea.h"

// Shared by the UE builders and the independent clearance tests. All coordinates
// here remain in metres. Only the rendering boundary converts to centimetres.
namespace ArenaStory {
namespace ForumArt {
using Sand::Mesh;
using Sand::V;

inline void copy(Mesh& target,const Mesh& source,V translation={}){
    for(int n=0;n<source.size;++n){
        const auto& v=source.data[n];
        target.put(v.p+translation,v.n,v.color);
    }
}
inline void closed(Mesh& oak,Mesh& fittings,const Sand::ParadeLeaf& leaf){
    copy(oak,leaf.planks);
    for(const auto* m:{&leaf.bands,&leaf.handle,&leaf.hinges})copy(fittings,*m);
}

// Inside the west passage the reliefs face Minwoo. This half-turn puts the
// local -X swing into the arena, not into the travelling portcullis.
inline V west(V local){return {Entry::Oak-local.x,-local.y,local.z};}
inline void moving(Mesh& oak,Mesh& fittings,const Sand::ParadeLeaf& leaf){
    const V relative=leaf.pivot*(-1.f);
    copy(oak,leaf.planks,relative);
    copy(fittings,leaf.bands,relative);
    copy(fittings,leaf.handle,relative);
}
inline float yaw(const Sand::ParadeLeaf& leaf,float lift){
    auto pose=Sand::paradeSwing(leaf,Entry::opening(lift));
    return .5f*Sand::Tau+std::atan2(pose.s,pose.c);
}

// The four flame cards and their emitters in Afterglow use these same centres.
inline V flame(int index){return {-116.f+(index/2)*6.15f,index%2?3.01f:-3.01f,2.02f};}

// Keep the embroidered V1 canopy above the top gallery. The old stadium used
// a 24.9 m outer anchor. The revised attic ends 6.50 m below the new anchor.
static_assert(Sand::Sectors==Sand::VelariumPanel::Sectors);
constexpr float Roof=float(Sand::Attic+1471)*.01f;
constexpr float SailLift=Roof+6.50f-24.90f;
constexpr float SeatFloor=8.26f, SeatRadius=122.36f;
// The outer camera boom may go 55 cm beyond FieldRadius. Leave a further
// margin at the lowest point of the stone footings and the oak handles.
constexpr float CameraEdge=Sand::Game::FieldRadius+.55f;
constexpr float GatePlane=Sand::Game::FieldRadius+1.90f;
constexpr float PillarRadius=GatePlane-.32f;
static_assert(PillarRadius-1.43f*.61f>CameraEdge);
}
}
