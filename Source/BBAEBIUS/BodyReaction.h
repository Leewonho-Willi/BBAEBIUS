#pragma once
#include "Duel.h"
#include "RecoverySupport.h"

namespace Sand {
// Shared additive pose cues. All amplitudes are art direction in radians or cm.
// The observed fall timing is already selected by Trauma::drop. Do not sample it twice.
struct BodyReaction {
    float chestPitch=0,chestRoll=0,turn=0,head=0,breathing=0,shake=0;
    float drop=0,hop=0,braceLeft=0,braceRight=0,limp=0;
    float release=0,sway=0,lookYaw=0,lookPitch=0;
    bool active=false,shieldArm=false,oneLeg=false;
    // Snapshot the existing fall clock, never an extra get-up timer. The
    // proxy keeps B2 history per skeleton and never reads a live Fighter.
    SupportInput support;
    int sequence=0;
    float groundAge=0,pull=0,settled=0,leftHeight=9;
    bool low=false;
    static BodyReaction derive(const Fighter& f,float seconds,float flinch){
        BodyReaction out;
        if(f.hp<=0||f.headLost||f.trauma.ending!=Condition::Active)return out;
        out.active=true;out.shieldArm=!f.severed;
        const float deficit=cap(1-f.breath*.01f);
        const float effort=cap(.13f*f.speed+.45f*f.trauma.fatigue+deficit);
        const float lung=cap(f.lung/9);
        const float cold=cap(1-f.warmth*.01f);
        const float pain=cap(flinch/.36f);
        const float impulse=cap(f.trauma.kick/1.4f)*pain*pain;
        const float side=cap(dot(f.face.right(),f.push),-1,1);
        const float forward=cap(dot(f.face,f.push),-1,1);
        const float stagger=(f.lastZone==Head?1.f:f.lastZone==Leg?.44f:.74f)*impulse;
        const float inhale=.5f+.5f*sinf(seconds*(2.15f+lung*1.8f)+f.step*.13f);
        out.breathing=(.022f+effort*.045f+lung*.084f)*inhale;
        out.chestPitch=out.breathing+.19f*lung+.17f*cold+.105f*deficit+.23f*forward*stagger;
        out.chestRoll=-.24f*side*stagger+(f.severed?.135f:0);
        out.turn=(f.lastZone==Arm?.26f:.09f)*impulse*(side>.05f?-1.f:1.f);
        out.head=.18f*deficit+.1f*cold+.29f*stagger*(f.lastZone==Head?1:.47f);
        out.shake=(.016f*cold+.009f*f.trauma.grip)*(sinf(48*seconds)+.38f*sinf(79*seconds));
        out.limp=cap(f.trauma.limp+.17f*f.injury[Leg]);
        if(!f.prone()&&!f.trauma.falling()&&!f.mounted&&!f.dodge&&!f.knock){
            // Brief visual check of the actual impact, then eyes back on
            // the opponent. Don't compete with a roll, a brace or a strike.
            auto ease=[](float t){t=cap(t);return t*t*(3-2*t);};
            const float gaze=ease((f.hitAge-.09f)/.19f)*(1-ease((f.hitAge-.47f)/.37f))*
                (1-cap(f.swing*4))*(f.block?.23f:1.f);
            if(f.lastZone!=Head){
                const float sign=f.lastSide==1?1.f:-1.f;
                out.lookYaw=sign*gaze*(f.lastZone==Arm?.61f:f.lastZone==Leg?.25f:.09f);
                out.lookPitch=gaze*(f.lastZone==Leg?.60f:f.lastZone==Arm?.41f:.45f);
            }
            if(!f.severed){
                const float onset=f.lastZone==Arm&&f.lastSide!=1?ease(f.hitAge/.12f):1.f;
                out.release=onset*f.armPain*(f.block?.19f:1.f);
                out.sway=out.release*sinf((1-f.armPain)*27.f)*.83f;
                out.chestRoll-=.062f*out.release;
            }
        }
        out.drop=.8f*effort+2.1f*cold+2*lung+2.4f*impulse;
        out.support=SupportInput::from(f);
        if(f.mounted)return out;
        const auto& t=f.trauma;
        out.sequence=t.sequence;
        out.oneLeg=out.support.hopping&&!f.ankle&&!f.knock&&!t.falling();
        out.support.hopping=out.oneLeg;
        out.low=t.falling()||f.prone();
        out.support.grounded=out.oneLeg||(out.low&&(t.contact>0?t.fallTime>=t.contact:f.grounded));
        // An occupied wrist cannot brace and perform a weapon action at once.
        // Otherwise the forearm or shield edge can catch the fall without
        // releasing the hand's existing grasp or moving the weapon socket.
        if(f.block||f.parry||f.recoil||f.throwing==Throw::CastNet||(f.swing&&f.move==Bash))
            out.support.usable[0].palm=false;
        if(f.swing||f.held||f.charging||f.throwing!=Throw::None)out.support.usable[1].palm=false;
        if(usesShield(f.school))out.leftHeight=f.school==School::Murmillo||f.school==School::Secutor?40.f:28.f;
        if(out.oneLeg){
            // Same phase as Game::walk. The right leg is the only remaining support.
            out.hop=cap(sinf(f.hop*8.38f));
            out.chestRoll-=.22f-.08f*out.hop;
            out.drop+=6*(1-out.hop);
        }
        if(out.low){
            if(out.support.grounded)out.groundAge=t.contact>0?t.fallTime-t.contact:f.collapse;
            const float landing=t.contact>0?cap((t.fallTime/t.contact-.26f)/.64f):float(f.grounded);
            const float rise=cap((out.groundAge-t.settle)/fmaxf(.01f,t.rise));
            const float catchWeight=landing*(f.prone()?1.f:1-rise);
            const bool left=out.support.usable[0].palm,right=out.support.usable[1].palm;
            out.braceLeft=left?catchWeight*(right&&t.orientation==3?.2f:1.f):0;
            out.braceRight=right?catchWeight*(left&&t.orientation==4?.2f:1.f):0;
            out.chestPitch+=(t.orientation==2?-.19f:.23f)*landing*(1-rise);
            if(f.prone()&&out.support.grounded){
                out.settled=cap(out.groundAge/fmaxf(.1f,t.settle));
                // Couple the pull to distance travelled, not global idle time.
                const bool canPull=left||right||out.support.usable[0].knee||out.support.usable[1].knee;
                if(canPull&&f.crawling()&&!f.root&&!f.knock&&!f.stun&&!f.broken)
                    out.pull=cap(f.speed/.79f)*sinf(f.step*2.4f);
            }
        }
        return out;
    }
};
} // namespace Sand
