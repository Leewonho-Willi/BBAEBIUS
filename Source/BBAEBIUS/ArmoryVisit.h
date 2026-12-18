#pragma once
#include "Duel.h"

namespace Sand::Shop {
// Free first-person navigation and the one transaction the merchant is
// willing to make after a bout. The combat simulation never sees shop input.
struct Visit {
    enum Stage {Explore,Approach,Inspect,Exchange,Handover,Withdraw,Depart,Recline,Night,Dawn,Wake,SitUp};
    enum Cue {Quiet,Foot,Slide,Refuse,Coins,Take,Latch};
    Stage stage=Explore;
    Cue cue=Quiet;
    V position={-3.54f,0,0};
    float yaw=0,pitch=-.115f,pace=0,bob=0;
    float age=0,elapsed=0,blend=0,reach=0,push=0,lift=0,denial=0,drawBack=1;
    int held=0,display=0,wanted=0;
    bool sold=false,seen=false,catalog=false;
    // Opt in once the HUD and scene can both present the second page.
    void openCatalog(const Game& g){
        if(catalog)return;
        catalog=true;
        if(stage==Explore&&g.purse.weapon==Armorer::Spear)display=wanted=Armorer::Spear;
    }
    static bool atLimit(const Armorer& p,int id){
        return p.tier(id)>=(id==Armorer::Shield?4:Armorer::MaxTier);
    }
    void browse(int tap,int step){
        const bool extra=wanted>=Armorer::Shield;
        const int first=extra?Armorer::Shield:Armorer::Sword,count=extra?2:3;
        if(catalog&&(tap&Aim))wanted=extra?Armorer::Sword:Armorer::Shield;
        else if(tap&One)wanted=first;
        else if(tap&Two)wanted=first+1;
        else if(tap&Three){if(!extra)wanted=Armorer::Cuirass;}
        else wanted=first+(wanted-first+(step>0?1:count-1))%count;
    }
    unsigned bout=0;
    static float ease(float t){t=cap(t);return t*t*(3-2*t);}
    void begin(const Game& g,int keys){
        *this={};
        bout=g.boutId;held=keys;
        sold=g.purse.boughtBout==bout;
        display=wanted=g.purse.mace?1:0;
    }
    bool atCounter()const{
        return position.x>=-2.12f&&fabsf(position.y)<.99f&&
            dot(dir(yaw),(V{-.42f,0,0}-position).unit())>.54f&&fabsf(pitch)<1.06f;
    }
    bool atDoor()const{
        return fabsf(position.x+2.60f)<.83f&&position.y>=1.53f;
    }
    bool lodging=false,rested=false,departed=false;
    void enterRoom(const Game& g){lodging=g.series==Series::Story;}
    bool needsBed()const{return lodging&&sold&&!rested;}
    bool atBed()const{
        return position.x<=-2.63f&&position.x>=-3.16f&&position.y>=.34f&&position.y<=1.5f;
    }
    bool resting()const{return stage>=Recline&&stage<=SitUp;}
    static constexpr float LieTime=1.35f,DarkTime=1.72f,DawnTime=1.20f,WakeTime=1.55f;
    float prone()const{
        if(stage==Recline||stage==SitUp)return ease(elapsed/LieTime);
        if(stage==Wake)return 1-ease((elapsed-.45f)/(WakeTime-.45f));
        return resting()?1.f:0.f;
    }
    float night()const{
        if(stage==Recline||stage==SitUp)return ease((elapsed-.44f)/.91f);
        if(stage==Night)return 1;
        return stage==Dawn?1-ease(elapsed/DawnTime):0;
    }
    float fade()const{
        if(stage==Depart)return ease(elapsed/.38f);
        if(stage==Recline||stage==SitUp)return .73f*ease((elapsed-.86f)/.49f);
        if(stage==Night)return .73f+.27f*ease(elapsed/.55f);
        if(stage==Dawn)return 1-.22f*ease(elapsed/DawnTime);
        if(stage==Wake)return .78f*(1-ease(elapsed/.48f));
        return 1-ease(age/.40f);
    }
    struct RestSave {
        unsigned version,bout;
        int state;
        float time;
        V feet;
        float yaw,pitch;
        bool rested;
    };
    RestSave saveRest()const{return {1,bout,int(stage),elapsed,position,yaw,pitch,rested};}
    // Restore after the wallet. Only a settled story visit can own a night.
    bool restoreRest(const Game& g,const RestSave& s,int keys){
        if(g.phase!=Reward||g.series!=Series::Story||!s.bout||s.version!=1||
            s.bout!=g.boutId||g.purse.paidBout!=s.bout||g.purse.boughtBout!=s.bout||
            !(s.time>=0&&s.time<=86400)||!(fabsf(s.yaw)<=Tau)||
            !(s.pitch>=-1.20f&&s.pitch<=.9f)||s.feet.z!=0||
            !(s.feet.x>=-3.92f&&s.feet.x<=-1.355f&&s.feet.y>=-1.52f&&s.feet.y<=2.105f)||
            (s.feet.x< -3.16f&&s.feet.y>.12f)||(s.feet.x> -1.73f&&s.feet.y>1.67f))return false;
        Visit v;v.begin(g,keys);v.enterRoom(g);v.openCatalog(g);
        v.position=s.feet;v.yaw=s.yaw;v.pitch=s.pitch;v.rested=s.rested;v.age=4;v.seen=true;
        if(s.state!=Explore){
            if(s.rested||!v.atBed()||s.state<Recline||s.state>SitUp)return false;
            constexpr float duration[]={LieTime,DarkTime,DawnTime,WakeTime,LieTime};
            if(s.time>duration[s.state-Recline])return false;
            v.stage=Stage(s.state);v.elapsed=s.time;
        }
        *this=v;return true;
    }
    bool hasProduct()const{return !sold||(stage==Handover&&lift<1);}
    float focus()const{return blend;}
    // One continuous dolly, preserving yaw wrap and the player's previous
    // eye on cancellation. The delivered item crosses the counter first.
    V eye()const{
        if(resting())return mix(position+Up*1.605f,V{-3.83f,2.01f,.735f},prone());
        return mix(position+Up*(1.605f+bob*.019f),V{-1.525f-.26f*push,0,1.655f+.12f*push},blend);
    }
    V direction()const{
        if(resting()){
            const float t=prone(),a=yaw+t*remainderf(-1.28f-yaw,Tau),b=pitch+(.81f-pitch)*t;
            return dir(a)*cosf(b)+Up*sinf(b);
        }
        V look=dir(yaw)*cosf(pitch)+Up*sinf(pitch);
        return mix(look,(V{-.25f-.43f*push,0,1.11f+(display==2?.064f:0)*reach}-eye()).unit(),blend).unit();
    }
    void walk(float dt,int keys,float dx,float dy){
        yaw=remainderf(yaw+dx+2.1f*dt*(!!(keys&TurnRight)-!!(keys&TurnLeft)),Tau);
        // ArenaMode supplies the duel's positive-down delta. Shop pitch is positive up.
        pitch=cap(pitch-dy,-1.20f,.9f);
        V f=dir(yaw);
        V move=f*float(!!(keys&Forward)-!!(keys&Back))+f.right()*float(!!(keys&Right)-!!(keys&Left));
        V old=position;
        position=position+move.unit()*(dt*(keys&Creep?.93f:2.05f));
        position.x=cap(position.x,-3.92f,-1.355f);
        position.y=cap(position.y,-1.52f,2.105f);
        if(position.x>-1.73f&&position.y>1.67f){
            if(old.x<=-1.73f)position.x=-1.73f;else position.y=1.67f;
        }
        if(position.x< -3.16f&&position.y>.12f){
            if(old.x>=-3.16f)position.x=-3.16f;else position.y=.12f;
        }
        float meters=(position-old).len(),before=pace;
        pace+=meters/.715f;
        if(int(pace)!=int(before))cue=Foot;
        bob+=(meters>.001f?sinf(pace*Tau)-bob:-bob)*cap(dt*16);
    }
    void next(Stage to){stage=to;elapsed=0;denial=0;}
    // Return true only after the player used the exit. Settlement happens
    // in Game on victory and payment happens here once, at the counter.
    bool advance(Game& g,float dt,int keys,float dx=0,float dy=0,int wheel=0){
        cue=Quiet;
        if(g.phase!=Reward||g.wait<=.85f||g.purse.paidBout!=g.boutId)return false;
        if(bout!=g.boutId)begin(g,keys);
        if(departed||!(dt>0)||!std::isfinite(dt))return false;
        int tap=keys&~held;held=keys;
        const bool use=tap&(Shove|ContinueRun|Sand::Light);
        dt=cap(dt,0,.10f);age+=dt;elapsed+=dt;
        denial=fmaxf(0,denial-dt);
        if(stage==Explore){
            walk(dt,keys,dx,dy);
            // The merchant rests behind the opening until spoken to.
            if(needsBed()&&atBed()&&(tap&Shove)){bob=0;next(Recline);}
            else if(use&&atDoor()){
                if(needsBed()){cue=Refuse;denial=1.6f;}
                else{next(Depart);cue=Latch;}
            }
            else if(use&&atCounter()&&!sold){next(Approach);seen=true;cue=Slide;}
        }else if(resting()){
            if(stage==Recline&&(tap&(Heavy|Back))){
                stage=SitUp;elapsed=fmaxf(0,elapsed-dt);
            }else if(stage==SitUp){
                elapsed-=2*dt;
                if(elapsed<=0)next(Explore);
            }else if((tap&ContinueRun)&&stage!=Wake){
                next(Wake);
            }else if(stage==Recline&&elapsed>=LieTime)next(Night);
            else if(stage==Night&&elapsed>=DarkTime)next(Dawn);
            else if(stage==Dawn&&elapsed>=DawnTime)next(Wake);
            else if(stage==Wake&&elapsed>=WakeTime){rested=true;next(Explore);}
        }else if(stage==Approach){
            blend=ease(elapsed/.58f);
            reach=ease((elapsed-.1f)/.66f);
            if(reach>=1)next(Inspect);
        }else if(stage==Inspect||stage==Exchange){
            const int step=!!(tap&(Right|TurnRight))-!!(tap&(Left|TurnLeft))+wheel;
            if(tap&(Heavy|Back)){
                if(stage==Exchange)wanted=display;
                drawBack=reach;
                next(Withdraw);cue=Slide;
            }else if(step||(tap&(One|Two|Three))||(catalog&&(tap&Aim))){
                browse(tap,step);
                if(stage==Inspect&&display!=wanted){next(Exchange);cue=Slide;}
            }else if(stage==Inspect&&use){
                auto& p=g.purse;
                p.selected=display;
                const int tier=p.tier(display);
                if(tier&&!(keys&Dodge)){
                    // Owned armour is already worn. Equipping a weapon
                    // neither spends gold nor consumes today's purchase.
                    if(p.weapon!=display&&p.equip(display)){denial=p.denied=0;cue=Slide;}
                }else if(!atLimit(p,display)&&p.order(bout,display,tier+1,g.upgrades)){
                    sold=true;cue=Coins;next(Handover);
                }else{denial=1.65f;cue=Refuse;}
            }
            if(stage==Exchange){
                // Swap behind the wall. Queued browsing never substitutes
                // a product out in the open or accepts a trailing click.
                reach=ease(fabsf(elapsed-.34f)/.34f);
                if(elapsed>=.30f&&elapsed<=.4f)display=wanted;
                if(elapsed>=.68f){
                    if(display==wanted)next(Inspect);
                    else elapsed=0;
                }
            }
        }else if(stage==Handover){
            push=ease((elapsed-.12f)/.73f);
            if(!lift&&elapsed>.97f)cue=Take;
            lift=ease((elapsed-.97f)/.55f);
            if(elapsed>=1.84f){drawBack=1;next(Withdraw);cue=Slide;}
        }else if(stage==Withdraw){
            reach=drawBack*(1-ease(elapsed/.65f));
            blend=1-ease((elapsed-.12f)/.58f);
            if(elapsed>=.70f){push=0;next(Explore);}
        }
        departed=stage==Depart&&elapsed>=.40f;
        return departed;
    }
};
} // namespace Sand::Shop
