#include "FallingBlade.h"

// One sampler for each live pair of weapon and target. This path only
// evaluates a falling fighter's equipment. Game::strike owns normal attacks.
struct FFallingWeapon {
    Sand::FallingBlade Sweep;
    static Sand::V Point(FVector P){return {float(P.X*.01),float(P.Y*.01),float(P.Z*.01)};}
    static Sand::Segment Transform(const FTransform& Pose,Sand::Segment Part){
        return {Point(Pose.TransformPosition(WorldPoint(Part.a))),
                Point(Pose.TransformPosition(WorldPoint(Part.b))),Part.radius};
    }
    static void Collect(Sand::FallingBlade::Frame& Frame,FPerformer& Attacker,
                        FPerformer& Target,const Sand::Fighter& Source,const Sand::Fighter& Victim,
                        bool ShieldHeld){
        Sand::FallingBlade::weapon(Frame,Attacker.Kit,Source.weapon!=0);
        const auto& Weapon=Attacker.Sword->GetComponentTransform();
        Frame.blade=Transform(Weapon,Frame.blade);
        for(int I=0;I<Frame.extras;++I)Frame.extra[I]=Transform(Weapon,Frame.extra[I]);
        // Nine overlapping strips approximate the shield held by hand_l.
        // Distinct negative IDs let the sweep match each moving strip.
        if(ShieldHeld&&!Target.GroundShield.Released&&
           Target.Shield&&Target.Shield->IsVisible()&&Target.Shield->GetAttachParent()==Target.Skin){
            const auto& Shield=Target.Shield->GetComponentTransform();
            for(int I=0;I<9;++I){
                const auto Strip=Transform(Shield,Sand::FallingBlade::guard(Target.Kit,I));
                Frame.body[Frame.count++]={Strip,-2-I,Sand::Arm,false,false,true};
            }
        }
        // Impact.inl supplies 15 capsules. The world poses come from the
        // evaluated sockets, including the current foot placement and lean.
        auto* Skin=Target.Skin;
        auto* Rig=Skin->GetPhysicsAsset();
        if(!Rig)return;
        for(const auto& Body:Rig->SkeletalBodySetups){
            if(!Body||Body->AggGeom.SphylElems.IsEmpty()||Frame.count>=24)continue;
            FName Joint=Body->BoneName;
            int32 Index=Skin->GetBoneIndex(Joint);
            // A portrait retains the animated head socket and its collider.
            // Hiding only the underlying face does not remove the head.
            bool Portrait=Index==4&&Target.CastHead&&!Victim.headLost;
            if(Index<1||Index>18||(!Portrait&&Skin->IsBoneHiddenByName(Joint)))continue;
            bool Upper=(Index>=6&&Index<=8)||(Index>=13&&Index<=15);
            bool Lower=(Index>=9&&Index<=11)||Index>=16;
            bool R=Index>=6&&Index<=11;
            bool Foot=Index==11||Index==18;
            const int Zone=Index==4?Sand::Head:Upper?Sand::Arm:Lower?Sand::Leg:Sand::Chest;
            if(!Sand::Game::fallPartPresent(Victim,Zone,R,Foot))continue;
            const auto& Form=Body->AggGeom.SphylElems[0];
            FTransform World=Skin->GetSocketTransform(Joint);
            FVector Center=World.TransformPositionNoScale(Form.Center);
            FVector Half=World.TransformVectorNoScale(Form.Rotation.RotateVector(FVector::UpVector)*(.5*Form.Length));
            Frame.body[Frame.count++]={{Point(Center-Half),Point(Center+Half),float(Form.Radius*.01)},
                                       Index,Zone,R,Foot,false};
        }
    }

    void Check(Sand::Game& G,FPerformer& Cast,FPerformer& Other,
               Sand::Fighter& Owner,Sand::Fighter& Victim,float Dt){
        const auto& Body=Owner.trauma;
        if(!G.fallWindow(Owner,Victim)||G.distance()>4.f||!Cast.Skin||!Other.Skin||
           !Cast.Sword||!Cast.Sword->IsVisible()||Cast.Sword->GetAttachParent()!=Cast.Skin||
           Cast.Skin->GetOwner()->IsHidden()||Other.Skin->GetOwner()->IsHidden()){
            Sweep.reset();
            return;
        }
        Sand::FallingBlade::Frame Frame;
        Frame.level=G.level;Frame.bout=G.boutId;
        Frame.sequence=Body.sequence;Frame.time=Body.fallTime;
        Collect(Frame,Cast,Other,Owner,Victim,G.fallGuard(Victim));
        Sand::Contact Touch;
        if(Sweep.sample(Frame,Dt,Touch)&&G.fallHit(Owner,Victim,Touch)){
            UE_LOG(LogTemp,Display,TEXT("EDGE_CONTACT owner=%d side=%d phase=%d speed=%.2f closing=%.2f lost=%d zone=%d bone=%d guard=%d time=%.4f"),
                &Owner==&G.a?0:1,int(Touch.right),Body.sequence,Touch.velocity,Touch.closing,
                int(!Sand::Game::fallPartPresent(Victim,Touch.zone,Touch.right,Touch.foot)),
                Touch.zone,Touch.bone,int(Touch.shield),Touch.time);
        }
    }
};
