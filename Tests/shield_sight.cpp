#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/BBAEBIUS/ShieldSight.h"
#include "../Source/BBAEBIUS/Duel.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>

using namespace Sand;
using ViewRig=ShieldSight;
using Mode=ViewRig::Mode;
using Frame=ViewRig::Frame;

static Frame field() {
	Frame f;
	f.eye={-4,0,1.5f}; f.target={4,0,1.5f};
	f.player={{0,-.78f,.28f},{0,-.78f,1.7f},.28f};
	f.shield={{-.5f,0,.95f},{-.5f,0,2.05f},.24f};
	f.liftRoom=0;
	return f;
}

static void shoulder(bool right) {
	ViewRig rig;
	auto f=field();
	f.rightShoulder=right;
	auto result=rig.step(f,1);
	assert(result.mode==Mode::Tracking && result.obscured>.9f && result.remaining<=.12f);
	assert((right?1:-1)*result.offset.y>0 && result.requested<=.9f);
	// The adjacent smaller offset is insufficient.
	auto near=f;
	near.eye.y=(right?1:-1)*(result.requested-.1f);
	assert(ViewRig{}.step(near,0).obscured>.12f);
	f.shield={};
	auto smooth=rig.step(f,1.f/60);
	assert(smooth.obscured==0 && smooth.offset.len()>0 && smooth.offset.len()<result.offset.len());
	f.manual=true;
	auto manual=rig.step(f,.02f);
	assert(manual.mode==Mode::Manual && !manual.requested && manual.offset.len()<smooth.offset.len());
	f.focus=false;
	auto unlock=rig.step(f,.01f);
	assert(unlock.mode==Mode::Unlocked && unlock.offset.len()>0);
	f.firstPerson=true;
	auto first=rig.step(f,.01f);
	assert(first.mode==Mode::FirstPerson && !first.offset.len());
}

static void weaponHand(){
	Frame f;
	f.eye={-2.48f,.84f,1.65f};f.target={2.88f,.2f,1.24f};
	f.horizontalFov=1.39626f;f.rightRoom=.6976f;f.leftRoom=f.liftRoom=0;
	f.player={{0,0,1},{0,0,1.71f},.28f};f.keepPlayer=true;
	f.shield={{.43f,.10f,1.38f},{.43f,.10f,1.38f},.23f};
	assert(ViewRig{}.step(f,1).obscured<=.12f);
	f.threat={{2.88f,-.17f,1.3f},{2.72f,-.25f,1.22f},.095f};
	const auto r=ViewRig{}.step(f,1);
	assert(r.obscured>.12f && r.remaining<=.12f && r.requested<=f.rightRoom);
	f.shield={}; f.arm={{0,.44f,1.40f},{.35f,.30f,1.38f},.13f};
	const auto arm=ViewRig{}.step(f,1);
	assert(arm.obscured>.12f&&arm.remaining<arm.obscured);
	f.manual=true;
	assert(!ViewRig{}.step(f,1).requested);
}
int main() {
	weaponHand();
	shoulder(true); shoulder(false);
	auto f=field();
	ViewRig rig;
	rig.step(f,1);
	f.leftRoom=.08f; f.rightRoom=.04f;
	const auto wall=rig.step(f,.01f);
	assert(wall.offset.y<=.04f && wall.offset.y>=-.08f && wall.remaining>.6f);
	f=field();
	f.shield={}; f.horse={{.7f,0,1.35f},{.9f,0,1.64f},.22f};
	assert(rig.step(f,.1f).obscured>.3f);
	f.horse={};
	f.spear={{0,-1.2f,1.5f},{0,1.3f,1.5f},.015f};
	auto sweep=ViewRig{}.step(f,.03f);
	assert(sweep.obscured>0 && sweep.obscured<=.12f && !sweep.requested);
	f.spear={{5,0,1},{6,0,2},.5f};
	assert(!rig.step(f,.01f).obscured);
	f.target={-1,0,1.5f};
	assert(rig.step(f,.1f).mode==Mode::Behind);
	f.target={-8,0,1.5f};
	assert(rig.step(f,.1f).mode==Mode::Behind);
	f=field(); f.aspect=32.f/9;
	auto wide=ViewRig{}.step(f,1);
	assert(wide.mode==Mode::Tracking && wide.remaining<=.12f);
	f.target.z+=2;
	assert(rig.step(f,.1f).mode==Mode::OffScreen);
	f=field(); f.manual=true;
	assert(!ViewRig{}.step(f,1).requested);
	std::puts("ShieldSight: shoulder clearance, thin spear, wall, camera intent and 32:9 passed");
}
