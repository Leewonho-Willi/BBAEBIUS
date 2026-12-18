#include "RoyalCloth.h"
#include "OathLetter.h"
#include "Components/PointLightComponent.h"

// A small audience chamber dressed into the west vault. All pieces are local
// to the scene, so leaving it restores the team's unmodified entry passage.
struct FContractSet {
    AActor* Room=nullptr;
    UProceduralMeshComponent *Seal=nullptr,*Crown=nullptr,*Impression=nullptr;
    TWeakObjectPtr<USkeletalMeshComponent> KingBody;
    UPointLightComponent* Key=nullptr;
    UProceduralMeshComponent* Outer=nullptr;
    TUniquePtr<Sand::Court::RoyalCloth> Fabric;
    Sand::Mesh Garment;
    TArray<FVector> ClothPoints,ClothNormals;
    void Tailor(USkeletalMeshComponent* Body,float Delta){
        using Cloth=Sand::Court::RoyalCloth;
        const auto Spine=Body->GetSocketTransform("spine_01");
        auto ToMeters=[](FVector P){return Sand::V{float(P.X*.01),float(P.Y*.01),float(P.Z*.01)};};
        auto Joint=[&](FName Name){return ToMeters(Body->GetSocketLocation(Name));};
        Cloth::Rig Rig;
        Rig.origin=ToMeters(Spine.GetLocation());
        Rig.front=ToMeters(Spine.GetUnitAxis(EAxis::X)*100.);
        Rig.side=ToMeters(Spine.GetUnitAxis(EAxis::Y)*100.);
        Rig.up=ToMeters(Spine.GetUnitAxis(EAxis::Z)*100.);
        Rig.neck=Joint("neck_01");Rig.head=Joint("head");
        for(int I=0;I<2;I++){
            Rig.arms[I]={Joint(I?"upperarm_r":"upperarm_l"),Joint(I?"lowerarm_r":"lowerarm_l"),
                Joint(I?"hand_r":"hand_l")};
        }
        if(!Fabric)Fabric=MakeUnique<Cloth>();
        if(Outer&&Delta<=0)return;
        Fabric->step(Rig,Delta);
        Fabric->draw(Garment);
        if(!Outer){
            Outer=ForgePiece(Body,"spine_01",Garment);
            ClothPoints.SetNumUninitialized(Garment.size);
            ClothNormals.SetNumUninitialized(Garment.size);
        }else{
            check(Garment.size==ClothPoints.Num());
            for(int I=0;I<Garment.size;I++){
                ClothPoints[I]=WorldPoint(Garment.data[I].p);
                ClothNormals[I]=WorldPoint(Garment.data[I].n)*.01;
            }
            Outer->UpdateMeshSection(0,ClothPoints,ClothNormals,TArray<FVector2D>(),
                TArray<FColor>(),TArray<FProcMeshTangent>());
        }
    }

    static FVector Origin(){return FVector(100.0*Sand::StoryEntrance::TableX,0,0);}
    void Build(UWorld* World){
        using namespace Sand;
        Room=World->SpawnActor<AActor>();
        auto* Root=NewObject<USceneComponent>(Room);
        Room->SetRootComponent(Root);
        Root->RegisterComponent();
        Root->SetWorldLocation(Origin());
        Mesh M;
        const V X={1,0,0},Y={0,1,0};
        auto Block=[&](V p,float x,float y,float z,Tint col){
            M.box(p,X*x,Y*y,Up*z,col);
        };
        // Jointed walnut desk. Two round brass bosses and the treaty face
        // the camera on the same side of the table throughout the exchange.
        for(float s:{-1.f,1.f}){
            for(float d:{-1.f,1.f}){
                V p={.26f*d,.69f*s,0};
                M.rod(p,p+Up*.91f,.049f,.063f,Leather,16);
                for(float h:{.025f,.116f,.83f})M.rod(p+Up*h,p+Up*(h+.03f),.064f,.065f,Brass,20);
            }
            Block({.29f*s,0,.84f},.024f,.76f,.058f,0x512b1a);
            Block({.315f*s,0,.84f},.004f,.75f,.005f,Brass);
        }
        for(int n=-2;n<=2;++n)Block({.14f*n,0,.916f},.0696f,.835f,.034f,n%2?0x5d3020:0x623522);
        Block({0,0,.952f},.344f,.29f,.002f,0x601924);
        for(float s:{-1.f,1.f})Block({0,s*.275f,.954f},.343f,.006f,.001f,Gold);
        Block({0,0,.956f},.234f,.164f,.0018f,0xc2a574);
        for(float s:{-1.f,1.f}){
            V head={.218f*s,0,.972f};
            M.rod(head-Y*.194f,head+Y*.194f,.009f,.009f,0x4f2d16,20,X);
            M.rod(head-Y*.167f,head+Y*.167f,.024f,.024f,0xd4a86c,32,X);
            for(float d:{-1.f,1.f})
                M.rod(head+Y*(.18f*d),head+Y*(.19f*d),.016f,.016f,Brass,12,X);
        }
        Court::charter(M);
        // Wool hangings catch the side light behind each character.
        for(float sign:{-1.f,1.f}){
            for(int i=0;i<72;++i){
                auto Fold=[&](int k,float z){
                    const float y=-2.88f+.08f*k;
                    return V{sign*(1.99f+.068f*cosf(k*.85f)+.021f*sinf(k*.46f)),y,z};
                };
                const float lo=.10f+.027f*sinf(.5f*i);
                const Tint cloth=i==24||i==47?Brass:i<24||i>47?0x242330:0x681623;
                const int j=sign>0?i+1:i,k=sign>0?i:i+1;
                M.quad(Fold(j,lo),Fold(k,lo),Fold(k,3.98f),Fold(j,3.98f),cloth);
            }
            for(float d:{-1.f,1.f}){
                V p={1.64f*sign,1.25f*d,0};
                M.rod(p,p+Up*3.8f,.196f,.158f,0x9b7760,24);
                for(float z:{.1f,.22f,2.44f,2.56f,2.74f})M.rod(p+Up*z,p+Up*(z+.055f),.215f,.217f,Brass,24);
            }
            for(int i=0;i<24;++i){
                const float a=i*Tau/24;
                V p={1.871f*sign,0,1.94f},ray={0,cosf(a),sinf(a)};
                M.rod(p,p+ray*(i%2?.39f:.53f),.042f,.001f,Brass,8,X);
            }
        }
        ForumPiece(Root,M);
        M.size=0;
        const V wax={.127f,-.091f,.958f};
        for(int i=0;i<64;i++){
            auto WaxEdge=[&](int k,float r,float z){
                float a=Tau*k/64;
                return wax+dir(a)*(r+.0011f*sinf(7*a)+.0006f*sinf(19*a))+Up*z;
            };
            auto p=WaxEdge(i,.033f,.0045f),q=WaxEdge(i+1,.033f,.0045f);
            M.quad(WaxEdge(i,.034f,0),WaxEdge(i+1,.034f,0),q,p,0x6b1019);
            M.tri(wax+Up*.0065f,p,q,0x861725);
            M.rod(p,q,.0023f,.0023f,0x971d24,6,Up);
        }
        ForumPiece(Root,M);
        M.size=0;
        M.rod(wax+Up*.006f,wax+Up*.0067f,.022f,.022f,0x570c14,48);
        for(int i=0;i<16;++i){
            const float a=i*Tau/16;
            M.rod(wax+Up*.0068f,wax+Up*.007f+dir(a)*(i%2?.013f:.019f),.003f,.0008f,0xbc3028,8,Up);
        }
        Impression=ForumPiece(Root,M);
        Impression->SetVisibility(false);
        M.size=0;
        M.rod({},Up*.005f,.024f,.025f,Brass,48);
        M.rod(Up*.005f,Up*.011f,.025f,.022f,Gold,48);
        M.rod(Up*.011f,Up*.029f,.021f,.012f,Brass,36);
        M.rod(Up*.029f,Up*.071f,.012f,.018f,0x3c1c16,36);
        for(int i=0;i<5;i++){
            float z=.026f+i*.003f;
            M.rod(Up*z,Up*(z+.0016f),.014f,.014f,i%2?Gold:Brass,32);
        }
        M.rod(Up*.068f,Up*.087f,.017f,.022f,0x381610,36);
        M.rod(Up*.087f,Up*.093f,.022f,.015f,Brass,36);
        Seal=ForumPiece(Root,M);
        Key=NewObject<UPointLightComponent>(Room);
        Key->SetupAttachment(Root);
        Key->SetRelativeLocation(FVector(-20,-96,174));
        Key->SetLightColor(FLinearColor(1.f,.82f,.64f));
        Key->SetIntensityUnits(ELightUnits::Lumens);
        Key->SetIntensity(540.f);
        Key->SetAttenuationRadius(460);
        Key->SetSourceRadius(38);
        Key->SetCastShadows(true);
        Key->RegisterComponent();
        // Soft return from the courtyard side to expose the eye on the
        // unlit side of the face. This light dies with the chamber.
        auto* Bounce=NewObject<UPointLightComponent>(Room);
        Bounce->SetupAttachment(Root);
        Bounce->SetRelativeLocation(FVector(12,104,169));
        Bounce->SetLightColor(FLinearColor(.78f,.86f,1.f));
        Bounce->SetIntensityUnits(ELightUnits::Lumens);
        Bounce->SetIntensity(118.f);
        Bounce->SetAttenuationRadius(235);
        Bounce->SetSourceRadius(58);
        Bounce->SetCastShadows(false);
        Bounce->RegisterComponent();
    }
    void Dress(FPerformer& King){
        if(KingBody.Get()==King.Skin)return;
        using namespace Sand;
        KingBody=King.Skin;
        Mesh M;
        check(King.CastHead);
        const auto& Model=FPortrait::For(King.Style);
        Court::Head HeadModel;
        auto Point=[&](int i){
            const auto& P=Model.Points[Model.Indices[i]];
            return V{float(P.X*.01),float(P.Y*.01),float(P.Z*.01)};
        };
        for(int i=0;i<Model.Indices.Num();i+=3)
            HeadModel.face.push_back({Point(i),Point(i+1),Point(i+2)});
        HeadModel.hair(M);
        HeadModel.diadem(M);
        Crown=ForumPiece(King.CastHead,M);
        // The prop follows the animated palm throughout the stroke, even
        // between two render frames. The impression remains on the desk.
        Seal->AttachToComponent(King.Skin,FAttachmentTransformRules::SnapToTargetNotIncludingScale,TEXT("hand_r"));
        Seal->SetRelativeLocationAndRotation(FVector(-5.9,-4.4,-7.3),FQuat(FVector::RightVector,UE_DOUBLE_PI*.5));
        M.size=0;Court::tunic(M);
        ForgePiece(King.Skin,"spine_01",M);
        Outer=nullptr;Fabric.Reset();
    }
    void Update(UWorld* World,const Sand::StoryEntrance& Seq,FPerformer& Hero,FPerformer& Other,float Delta){
        using Scene=Sand::StoryEntrance;
        if(!Seq.court()){
            if(Room){
                if(Fabric)UE_LOG(LogTemp,Display,TEXT("COURT_CLOTH steps=%u vertex_count=%d relative_cm=%.3f speed=%.3f sag_cm=%.3f overlap_mm=%.3f"),
                    Fabric->steps,Garment.size,Fabric->peakMove*100,Fabric->peakSpeed,Fabric->peakHem*100,Fabric->deepest*1000);
                Outer=nullptr;Fabric.Reset();
                Room->Destroy();Room=nullptr;
                Key=nullptr;Seal=nullptr;Impression=nullptr;Crown=nullptr;KingBody.Reset();
            }
            return;
        }
        if(!Room)Build(World);
        Dress(Other);
        Tailor(Other.Skin,Delta);
        if(Other.Helm)Other.Helm->SetVisibility(false);
        for(auto* Man:{&Hero,&Other}){
            Man->Sword->SetVisibility(false);Man->Shield->SetVisibility(false);
        }
        const float t=Seq.age();
        const float Bow=Scene::pulse(t,3.73f,4.54f,5.1f,6.15f);
        const float Stamp=Scene::pulse(t,6.25f,7.05f,9.37f,9.65f);
        const float Press=Scene::pulse(t,7.59f,7.99f,8.22f,8.83f);
        const float Lift=12.f*(1.f-Press)*Stamp;
        Impression->SetVisibility(Seq.stamps>0);
        Seal->SetVisibility(t>=Scene::Sign);
        Hero.Pose->Oath=Bow;
        Other.Pose->Oath=.48f*Stamp;
        Other.Pose->SealHand=Stamp;
        Other.Pose->SealLift=Lift;
    }
};
