// Include after Armory.inl. One instance per principal performer, updated on
// the game thread once the current equipment and the contract set are posed.
#include "CourtPerformance.h"
#include "CourtDress.h"

struct FCourtPerformance {
    TWeakObjectPtr<USkeletalMeshComponent> Body;
    TWeakObjectPtr<UProceduralMeshComponent> PortraitMesh;
    TWeakObjectPtr<UProceduralMeshComponent> RoyalHead;
    Sand::Court::Throat Neck;
    TArray<FVector> NeckPoints,NeckNormals;
    TArray<FVector2D> NeckUV;
    Sand::CourtAct::Expression Expression;
    TArray<float> JawWeights;
    TArray<FVector> Points,Normals,NormalDelta;
    float LastJaw=-1;
    bool SwordFitted=false,ShieldFitted=false;

    static Sand::V Metres(const FVector& P){
        return {float(P.X*.01),float(P.Y*.01),float(P.Z*.01)};
    }

    // Only correct a held component once. Never re-parent a dropped weapon,
    // move the attack trajectory, or accumulate a world-space offset.
    static bool FitHand(USkeletalMeshComponent* Skin,UProceduralMeshComponent* Item,bool Left){
        if(!Item||!Item->IsVisible()||Item->GetAttachParent()!=Skin)return false;
        const FName Upper=Left?TEXT("upperarm_l"):TEXT("upperarm_r");
        const FName Lower=Left?TEXT("lowerarm_l"):TEXT("lowerarm_r");
        const FName Hand=Left?TEXT("hand_l"):TEXT("hand_r");
        if(Item->GetAttachSocketName()!=Hand||Skin->GetBoneIndex(Hand)==INDEX_NONE||
           Skin->GetBoneIndex(Upper)==INDEX_NONE||Skin->GetBoneIndex(Lower)==INDEX_NONE)return false;
        const auto Wrist=Skin->GetSocketTransform(Hand,RTS_Component);
        Sand::WeaponGrip::Arm Arm{};
        Arm.shoulder=Metres(Skin->GetSocketTransform(Upper,RTS_Component).GetLocation());
        Arm.elbow=Metres(Skin->GetSocketTransform(Lower,RTS_Component).GetLocation());
        Arm.wrist=Metres(Wrist.GetLocation());
        Arm.palmOffset=Metres(Wrist.TransformVectorNoScale(WorldPoint(Sand::CourtAct::palm(Left))));
        const FVector Axis=Left?FVector::RightVector:FVector::UpVector;
        const FVector LocalAxis=Item->GetRelativeRotation().RotateVector(Axis);
        const auto Result=Sand::CourtAct::grip(Arm,Metres(Wrist.TransformPosition(Item->GetRelativeLocation())),
            Metres(Wrist.TransformVectorNoScale(LocalAxis)*100.),Left);
        if(!Result.accepted)return false;
        Item->SetRelativeLocation(Wrist.InverseTransformPosition(WorldPoint(Result.origin)));
#if !UE_BUILD_SHIPPING
        if(FParse::Param(FCommandLine::Get(),TEXT("ArenaTeamTest")))
            UE_LOG(LogTemp,Display,TEXT("COURT_GRIP hand=%s residual_mm=%.3f"),*Hand.ToString(),double(Result.remaining)*1000.);
#endif
        return true;
    }

    void ProjectedJaw(FPerformer& Actor,const Sand::FacePose& Pose){
        auto* Head=Actor.CastHead;
        if(!Head||Actor.Style<0)return;
        const auto& Rest=FPortrait::For(Actor.Style);
        if(PortraitMesh.Get()!=Head){
            const auto* Section=Head->GetProcMeshSection(0);
            if(!Section||Rest.Points.Num()<478||Section->ProcVertexBuffer.Num()!=Rest.Points.Num())return;
            const auto& Source=Rest.Points;
            const Sand::CourtAct::Portrait Shape{float((Source[13].Z+Source[14].Z)*.005),float(Source[152].Z*.01)};
            if(!Shape.valid())return;
            Points=Source;
            JawWeights.SetNumUninitialized(Source.Num());
            Normals=Rest.Normals;
            NormalDelta.SetNumUninitialized(Source.Num());
            for(int32 I=0;I<Source.Num();++I){
                const auto P=Metres(Source[I]);
                JawWeights[I]=Shape.weight(P);
                const auto N=Metres(Rest.Normals[I]*100.);
                NormalDelta[I]=WorldPoint(Shape.normalDelta(P,N))*.01;
            }
            LastJaw=-1;
            PortraitMesh=Head;
        }
        if(FMath::Abs(LastJaw-Pose.jawOpen)<.004f)return;
        LastJaw=Pose.jawOpen;
        for(int32 I=0;I<Points.Num();++I){
            if(JawWeights[I]<=0)continue;
            Points[I]=Rest.Points[I]+WorldPoint(Sand::CourtAct::Portrait::offset(JawWeights[I],Pose));
            Normals[I]=(Rest.Normals[I]+NormalDelta[I]*double(LastJaw)).GetSafeNormal();
        }
        // Reuse the existing material, indices, UVs and component. The crown
        // stays attached to the head and does not inherit a jaw transform.
        Head->UpdateMeshSection(0,Points,Normals,Rest.Tex,TArray<FColor>(),TArray<FProcMeshTangent>());
    }

    void JoinRoyalNeck(FPerformer& Actor){
        using Profile=Sand::Court::Throat;
        auto* Face=Actor.CastHead;
        if(!Face||PortraitMesh.Get()!=Face||Actor.Style!=5||!(Actor.Equipment&8))return;
        const auto& Rest=FPortrait::For(Actor.Style);
        const bool Create=RoyalHead.Get()!=Face;
        if(Create){
            if(!Neck.fit(Rest.Indices.Num(),[&](int I){return Metres(Rest.Points[I]);},
                [&](int I){return Rest.Indices[I];})){
                UE_LOG(LogTemp,Error,TEXT("Royal neck failed to bind to portrait"));
                return;
            }
            NeckPoints.SetNumUninitialized(Profile::Count);
            NeckNormals.SetNumUninitialized(Profile::Count);
            NeckUV.SetNumUninitialized(Profile::Count);
        }
        // The hidden skeletal head has zero scale. Work from the actual
        // absolute-scale portrait and transform the collar out of spine space.
        const auto FaceFrame=Face->GetComponentTransform();
        const auto Spine=Actor.Skin->GetSocketTransform(TEXT("spine_01"));
        const auto Local=[&](FVector P){return Metres(Spine.InverseTransformPositionNoScale(P));};
        const auto Base=Local(Actor.Skin->GetSocketLocation(TEXT("neck_01")));
        const auto Skull=Local(Actor.Skin->GetSocketLocation(TEXT("head")));
        const auto Vertex=[&](int I){return Metres(Points[I]);};
        for(int I=0;I<Profile::Sides;++I){
            const float Angle=Sand::Tau*I/Profile::Sides;
            const auto Jaw=Neck.ring[I].sample(Vertex);
            const auto Axis=Sand::dir(Angle);
            const auto Lower=Sand::Court::neckOpening(Angle,Base,Skull)+Axis*.0025f-Sand::Up*.002f;
            const auto Opening=Metres(FaceFrame.InverseTransformPositionNoScale(
                Spine.TransformPositionNoScale(WorldPoint(Lower))));
            for(int J=0;J<=Profile::Rows;++J){
                const float T=float(J)/Profile::Rows;
                const int K=Profile::offset(I,J);
                NeckPoints[K]=WorldPoint(Profile::section(Jaw,Opening,Axis,Angle,T));
                // Sample a narrow patch on the shadowed cheek. The larger
                // forehead strip carries a bright line at the hair boundary.
                if(Create)NeckUV[K]=Rest.Tex[123]+FVector2D(.007*Axis.y,.010*(T-.5));
            }
        }
        for(int I=0;I<Profile::Sides;++I)for(int J=0;J<=Profile::Rows;++J){
            const auto Along=NeckPoints[Profile::offset(I+1,J)]-NeckPoints[Profile::offset(I-1,J)];
            const auto Up=NeckPoints[Profile::offset(I,FMath::Max(0,J-1))]-
                NeckPoints[Profile::offset(I,FMath::Min(Profile::Rows,J+1))];
            NeckNormals[Profile::offset(I,J)]=(Along^Up).GetSafeNormal();
        }
        if(Create){
            TArray<int32> Triangles;
            Triangles.Reserve(Profile::Sides*Profile::Rows*6);
            for(int I=0;I<Profile::Sides;++I)for(int J=0;J<Profile::Rows;++J){
                const int A=Profile::offset(I,J),B=Profile::offset(I+1,J);
                const int C=A+Profile::Sides,D=B+Profile::Sides;
                Triangles.Append({A,B,C,B,D,C});
            }
            Face->SetMaterial(1,Face->GetMaterial(0));
            Face->CreateMeshSection(1,NeckPoints,Triangles,NeckNormals,NeckUV,
                TArray<FColor>(),TArray<FProcMeshTangent>(),false);
            RoyalHead=Face;
        }else Face->UpdateMeshSection(1,NeckPoints,NeckNormals,NeckUV,
            TArray<FColor>(),TArray<FProcMeshTangent>());
    }

    void Update(FPerformer& Actor,const Sand::Fighter& F,float Dt,const Sand::StoryEntrance& Scene){
        if(!Actor.Skin||Actor.Extra||Actor.Fallen||Actor.Head||F.headLost||F.hp<=0||!(Dt>0))return;
        auto* Skin=Actor.Skin;
        const bool Hero=Actor.Style<0;
        if(Body.Get()!=Skin){
            Body=Skin;
            PortraitMesh.Reset();
            Expression.reset(Hero?0u:unsigned(Actor.Style+1));
            SwordFitted=ShieldFitted=false;
        }
        const float Speech=Sand::CourtAct::speech(Scene.shot,Scene.age(),Hero);
        const auto Pose=Expression.update(F,Dt,Speech);
        if(Actor.CastHead)ProjectedJaw(Actor,Pose);
        else{
            Skin->SetMorphTarget(TEXT("BlinkR"),Pose.blinkR);
            Skin->SetMorphTarget(TEXT("BlinkL"),Pose.blinkL);
            Skin->SetMorphTarget(TEXT("JawOpen"),Pose.jawOpen);
            Skin->SetMorphTarget(TEXT("ActCheek"),Pose.cheek);
            Skin->SetMorphTarget(TEXT("ActCrease"),Pose.crease);
            Skin->SetMorphTarget(TEXT("ActNose"),Pose.nose);
        }

        if(Scene.court()){
            if(!Hero)JoinRoyalNeck(Actor);
            // The existing signet IK owns wrist rotation and reach. An open
            // palm is used for the oath. FoldL/FoldR belong to the garment.
            Skin->SetMorphTarget(TEXT("ClaspR"),Hero||!Actor.Pose?0.f:Actor.Pose->SealHand);
            Skin->SetMorphTarget(TEXT("ClaspL"),0.f);
            return;
        }
        if(!SwordFitted)SwordFitted=FitHand(Skin,Actor.Sword,false);
        if(!ShieldFitted&&F.canBlock()&&!Actor.Arm&&!Actor.GroundShield.Released)
            ShieldFitted=FitHand(Skin,Actor.Shield,true);
        Skin->SetMorphTarget(TEXT("ClaspR"),SwordFitted?1.f:.88f);
        if(!Actor.Arm&&!F.severed){
            const float Hold=ShieldFitted&&!Actor.GroundShield.Released?1.f:.88f;
            Skin->SetMorphTarget(TEXT("ClaspL"),Hold-.17f*Sand::cap(F.trauma.grip));
        }
    }
};
