#include "../Source/BBAEBIUS/Saddle.h"
#include "../Source/BBAEBIUS/ReinMotion.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Sand;
// Check the measured neutral rider chain against both the stock Studio pack
// and the optional shortened tack. The toe is the actual leather underside.
static void fit(bool adjustable){
    const float thigh=std::hypot(3.8f,37.9f),calf=std::hypot(3.4f,37.5f);
    for(int side:{-1,1}){
        const float p=SaddleFit::pitch(adjustable),y=.076f*side;
        const float toeX=std::cos(p)*SaddleFit::Toe-std::sin(p)*SaddleFit::Depth;
        const float toeZ=-std::sin(p)*SaddleFit::Toe-std::cos(p)*SaddleFit::Depth;
        const auto& rest=side>0?SaddleMotion::rightRest:SaddleMotion::leftRest;
        RiderOffset hip{-.4f,14.3f*side,SaddleFit::hip(adjustable)-1.6f};
        const float bar=SaddleFit::Tread-SaddleFit::Origin+SaddleFit::lift(adjustable);
        RiderOffset ankle{rest.forward-std::cos(y)*toeX,rest.right-std::sin(y)*toeX,bar-toeZ};
        const float reach=std::sqrt(ankle.squaredDistance(hip));
        assert(reach<thigh+calf-.15f&&reach>std::abs(thigh-calf));
        assert(std::abs(ankle.up+toeZ+SaddleFit::Origin-SaddleFit::Tread-
                        (adjustable?11.25f:0.f))<.0001f);
        if(side>0)std::printf("Tack shortened %.2f cm, neutral reach %.2f of %.2f cm\n",
                              SaddleFit::lift(adjustable),reach,thigh+calf);
    }
}
int main(){
    fit(false);fit(true);
    for(int hz:{24,30,60,120,144}){
        Game game{};
        game.field=true;game.level=4;game.round();
        const float dt=1.f/hz;
        Saddle s;
        RiderBalance balance;
        RiderPose posture;
        auto sample=[&](float seconds,float phase,const SaddleMotion* support=nullptr){
            s.step(game,seconds,phase);
            posture=s.drive.evaluate(balance,support);
        };
        for(int i=0;i<hz;++i){
            game.roundTime=i*dt;
            game.a.face=dir(Tau*.5f-.5f+i*dt);
            game.a.stride=game.a.face;
            game.a.speed=Game::Gallop;
            sample(dt,2.7f*game.roundTime);
            assert(posture.back.bank>=0&&posture.back.bank<.21f);
        }
        auto p=posture;
        assert(p.back.bank>.12f&&p.pelvis.right>2);
        assert(p.rightFoot.up>p.leftFoot.up);
        sample(0,0);
        assert(p.back.bank==posture.back.bank);
        game.roundTime=0;game.a.speed=0;
        sample(dt,0);
        assert(!posture.back.bank&&!posture.pelvis.up);
        game.a.speed=9;sample(dt,0);
        SaddleMotion support{};
        support.seat.up=5.5f;support.leftStirrup.up=3.0f;support.rightStirrup.up=4.3f;
        for(int k=0;k<hz;++k)sample(dt,0,&support);
        assert(posture.contactWeight==1&&posture.pelvis.up==support.seat.up);
        assert(posture.leftFoot.up==3.f&&posture.rightFoot.up==4.3f);
        sample(dt,0);
        assert(posture.contactWeight==1);
        game.a.mounted=false;sample(dt,0);
        assert(!posture.pelvis.forward&&!posture.back.pitch);
        game.a.mounted=true;
        sample(dt,0,&support);
        assert(s.drive.reset&&posture.contactWeight==1);
        game.a.ankle=true;
        sample(dt,0,&support);
        assert(!s.drive.mounted&&posture.contactWeight==0);
        game.a.ankle=false;
        sample(dt,0,&support);
        game.a.hp=0;
        sample(dt,0,&support);
        assert(!s.drive.mounted&&posture.contactWeight==0);
        game.round();sample(dt,0,&support);
        assert(s.drive.reset);
        sample(dt,0,&support);
        assert(!s.drive.reset);
        game.round();sample(dt,0,&support);
        assert(s.drive.reset);
        ReinMotion rein;
        for(int j=0;j<hz;++j)rein.update(dt,1.8f,.98f,0,true);
        assert(rein.amount>.999f&&rein.amount<=1.f);
        for(int j=0;j<hz;++j)rein.update(dt,1.8f,.98f,0,false);
        assert(rein.amount<.001f&&rein.amount>=0);
        std::printf("Saddle %d Hz through +/-pi: %.4f rad, outside stirrup %.3f cm lower\n",
            hz,p.back.bank,p.rightFoot.up-p.leftFoot.up);
    }
}
