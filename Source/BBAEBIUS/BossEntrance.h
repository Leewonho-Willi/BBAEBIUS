#pragma once
#include "Performance.h"

namespace Sand {
// Play after Prologue and StoryEntrance, before the first simulation step.
// All animation, including the walk, lives on a presentation copy.
struct BossEntrance {
    // Performer.inl EAct, Portrait24 locomotion and Littoral41 weapon takes.
    enum Take {Idle=0,Walk=1,Cut=4,Lunge=5,HeavyCut=6,Guard=7};
    struct Plan {
        int level;
        const wchar_t* name;
        Take action;
        int steps;
        float tread,beat,turn,side,height,announce,hold,peak;
    };
    inline static constexpr Plan roster[]={
        {2,L"장방패의 마르쿠스 아틸리우스",Guard,3,.54f,.53f,-.41f, 1.38f,.72f,1.02f,1.34f,.76f},
        {4,L"곡검의 켈라두스",Cut,4,.52f,.39f,.58f,-1.46f,1.14f,.78f,1.14f,.61f},
        {6,L"창끝의 우르비쿠스",Lunge,3,.65f,.54f,-.31f,-1.78f,.89f,1.35f,1.32f,.55f},
        {8,L"교량의 파수꾼 힐라루스",Lunge,2,.49f,.64f,.27f,1.13f,1.69f,.65f,1.65f,.35f},
        {11,L"추격자 플람마",Guard,4,.62f,.43f,.38f,-1.21f,.81f,1.42f,1.27f,.53f},
        {13,L"그물의 힐라루스",Cut,3,.60f,.48f,-.68f,1.82f,1.42f,.94f,1.48f,.42f},
        {16,L"반격의 우르비쿠스",Cut,2,.56f,.51f,-.49f,-1.54f,1.16f,1.13f,1.56f,.83f},
        {18,L"최후의 방패 플람마",HeavyCut,4,.64f,.59f,.52f,1.71f,.56f,1.88f,1.81f,.69f}
    };
    struct View {Fighter rival;V eye,aim;float lens;};
    int index=0,footfalls=0;
    unsigned bout=0;
    double time=0;
    bool live=false,call=false;
    bool active()const{return live;}
    const Plan& plan()const{return roster[index];}
    const wchar_t* title()const{return plan().name;}
    float walkTime()const{return plan().steps*plan().beat;}
    float duration()const{return walkTime()+plan().hold+.66f;}
    static float ease(float t){t=cap(t);return t*t*(3-2*t);}
    bool begin(const Game& g,bool originalPlaying){
        if(originalPlaying||live||g.series!=Series::Story||g.phase!=Fight||g.roundTime!=0||
           !storyBoss(g.level)||g.boutId==bout||g.card.stage!=storyFixture(g.level).stage||
           g.card.bout!=2||g.b.school!=storyFixture(g.level).school||g.card.teams())return false;
        for(int i=0;i<int(sizeof(roster)/sizeof(roster[0]));i++){
            if(roster[i].level!=g.level)continue;
            index=i;bout=g.boutId;time=0;live=true;call=false;footfalls=0;
            return true;
        }
        return false;
    }
    void advance(float dt,bool skip,bool paused=false){
        call=false;footfalls=0;
        if(!live||paused)return;
        if(skip){live=false;return;}
        if(!(dt>0)||!std::isfinite(dt))return;
        const auto& p=plan();
        const double before=time;
        time=fmin(time+dt,duration());
        call=before<p.announce&&time>=p.announce;
        for(int i=0;i<p.steps;i++){
            const float strike=(i+.79f)*p.beat;
            footfalls+=before<strike&&time>=strike;
        }
        live=time<duration();
    }
    float travel()const{
        // Linear planted strides with a short ease at each end.
        const float t=cap(float(time)/walkTime()),r=.12f;
        if(t<r)return t*t/(2*r*(1-r));
        if(t>1-r)return 1-sq(1-t)/(2*r*(1-r));
        return (t-r*.5f)/(1-r);
    }
    View frame(const Game& g)const{
        View v{g.b,{},g.b.p+Up*1.35f,52};
        if(!active())return v;
        auto& f=v.rival;
        const auto& p=plan();
        const float age=float(time),walk=travel(),pose=ease((age-walkTime())/p.hold);
        const V forward=g.b.face,side=forward.right();
        const float turn=p.turn*(1-ease((age-p.announce+.40f)/.84f));
        f.p=g.b.p-forward*((1-walk)*p.tread*p.steps)+side*(.27f*p.turn*sinf(Tau*.5f*walk));
        f.face=forward*cosf(turn)+side*sinf(turn);
        f.stride=forward;
        f.speed=age<walkTime()?p.tread/p.beat:0;
        f.step=walk*p.steps*Tau*.5f;
        f.block=p.action==Guard&&age>=walkTime()&&age<walkTime()+p.hold;
        const float reveal=ease(age/duration());
        v.eye=f.p+forward*(3.64f-1.47f*reveal)+side*(p.side*(1-.62f*reveal))+
            Up*(p.height+(1.52f-p.height)*reveal);
        v.aim=f.p+Up*(1.01f+.40f*reveal+.15f*pose)+side*(p.turn*.44f*(1-pose));
        v.lens=61-17*reveal;
        return v;
    }
    // Bind to the existing UCastMotion after Rival.Update. No attacks,
    // damage, AI changes or separate asset loads during the introduction.
    template<class Motion> bool bind(Motion& pose)const{
        if(!live)return false;
        const Plan& p=plan();
        const float beat=float(time)-walkTime();
        const bool walking=beat<0,returning=beat>=p.hold;
        const int take=walking?Walk:returning?Idle:p.action;
        const int previous=walking?Idle:returning?p.action:Walk;
        auto valid=[&](int i){
            return pose.Takes.IsValidIndex(i)&&pose.Takes[i]&&pose.Takes[i]->GetPlayLength()>0;
        };
        if(!valid(take)||!valid(previous))return false;
        const float t=walking?float(time):returning?beat-p.hold:beat;
        const float fraction=walking?fmodf(.5f*p.steps*travel(),1.f):
            returning?cap(t/pose.Takes[Idle]->GetPlayLength()):p.peak*ease(t/p.hold);
        pose.Previous=previous;pose.Current=take;
        pose.From=(walking?0:returning?p.peak:(p.steps%2)*.5f)*pose.Takes[previous]->GetPlayLength();
        pose.At=fraction*pose.Takes[take]->GetPlayLength();
        pose.Mix=ease(t/(returning?.31f:.18f));
        const float weight=ease(beat/.23f)*(1-ease((beat-p.hold)/.31f));
        pose.Cue=PerformanceCue{};
        if(walking)pose.Cue={7,fraction,.76f,true};
        else if(!returning&&take!=Guard){
            const int id=take==Lunge?13:take==HeavyCut?12:p.turn>0?10:11;
            pose.Cue={id,fraction,.52f*weight};
        }
        pose.Weight=p.action==Guard?weight:0;
        pose.GuardLift=pose.Weight*(p.turn<0?15.f:-8.f);
        pose.Stride=walking?.61f:.85f*(1-weight);
        return true;
    }
};
} // namespace Sand
