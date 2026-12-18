#include "ArmorerGoods.h"
#include "ArmorerRoom.h"
#include "ArmoryVisit.h"

// A self-contained underground space, streamed only during the intermission.
// All component transforms are relative to a single root in centimetres.
struct FArmoryScene {
    AActor* Room=nullptr;
    UProceduralMeshComponent *Tray=nullptr,*Hands=nullptr,*Goods[Sand::Armorer::Count]={};
    UPointLightComponent *Lamp[2]={};
    TArray<FVector> Points,Normals;
    TArray<FColor> SleeveShade;
    Sand::Mesh Gloves;
    static FVector Origin(){return FVector(0,0,-8500);}
    void Close(){
        if(Room)Room->Destroy();
        Room=nullptr;Tray=Hands=nullptr;
        for(auto& Item:Goods)Item=nullptr;
        for(auto& Wick:Lamp)Wick=nullptr;
        Points.Empty();Normals.Empty();SleeveShade.Empty();
    }
    void Build(UWorld* World){
        Room=World->SpawnActor<AActor>();
        auto* Root=NewObject<USceneComponent>(Room);
        Room->SetRootComponent(Root);
        Root->RegisterComponent();
        Root->SetWorldLocation(Origin());
        Sand::Mesh M;
        Sand::Shop::buildRoom(M);
        ForumPiece(Root,M);
        Sand::Shop::bench(M);
        Tray=ForumPiece(Root,M);
        for(int I=0;I<Sand::Armorer::Count;++I){
            if(!Sand::Armorer::item(I))continue;
            Sand::Shop::product(M,I);
            Goods[I]=ForumPiece(Tray,M);
        }
        auto Light=[&](FVector At,FLinearColor Color,float Lumens,float Radius,float Size,bool Shadows){
            auto* L=NewObject<UPointLightComponent>(Room);
            L->SetupAttachment(Root);
            L->SetRelativeLocation(At);
            L->SetIntensityUnits(ELightUnits::Lumens);
            L->SetLightColor(Color);
            L->SetIntensity(Lumens);
            L->SetAttenuationRadius(Radius);
            L->SetSourceRadius(Size);
            L->SetCastShadows(Shadows);
            L->RegisterComponent();
            return L;
        };
        for(int I=0;I<2;++I)
            Lamp[I]=Light(WorldPoint(Sand::Shop::Light[I]),FLinearColor(1.f,.52f,.23f),430,510,18,true);
        // Diffuse skylight leaking in from the arena door. The aperture
        // behind the counter stays dark, with only gloves and sleeves lit.
        Light(FVector(-300,162,208),FLinearColor(.58f,.76f,1.f),215,390,75,false);
        Light(FVector(-114,-55,205),FLinearColor(1.f,.83f,.61f),182,225,32,true);
    }
    void Frame(UWorld* World,AArenaView* View,const Sand::Shop::Visit& V,float Aspect){
        if(!Room)Build(World);
        for(int I=0;I<2;++I){
            const float T=V.age+I*.79f;
            Lamp[I]->SetIntensity(430+17*FMath::Sin(T*4.4f)+9*FMath::Cos(T*14.3f));
        }
        const bool Visible=V.reach>.0001f;
        Tray->SetVisibility(Visible,false);
        auto* Active=Sand::Armorer::item(V.display)?Goods[V.display]:nullptr;
        for(auto* Item:Goods)if(Item)
            Item->SetVisibility(Visible&&Item==Active&&V.hasProduct(),false);
        if(Visible){
            const float X=Sand::Shop::trayX(V.reach,V.push);
            Tray->SetRelativeLocation(FVector(100*X,0,0));
            // Clear the thumb pads vertically before the player draws the
            // purchase towards the lower edge of the frame.
            const float Draw=Sand::Shop::Visit::ease((V.lift-.28f)/.72f);
            if(Active){
                const float Drop=Sand::Shop::Visit::ease((Draw-.69f)/.31f);
                const float Rise=14*FMath::Sin(V.lift*3.141593f);
                Active->SetRelativeLocation(FVector(-86*Draw,0,Rise-52*Drop));
            }
            Gloves.size=0;
            Sand::Shop::hands(Gloves,V.age,V.reach,V.push,0,Sand::Shop::HalfWidth);
            if(!Hands)Hands=ForumPiece(Room->GetRootComponent(),Gloves);
            if(Hands){
                SleeveShade.SetNumUninitialized(Gloves.size);
                Points.SetNumUninitialized(Gloves.size);
                Normals.SetNumUninitialized(Gloves.size);
                for(int I=0;I<Gloves.size;++I){
                    Points[I]=WorldPoint(Gloves.data[I].p);
                    Normals[I]=WorldPoint(Gloves.data[I].n)*.01;
                    // Fade the sleeves into the unlit rear of the stall.
                    const float T=Sand::Shop::Visit::ease((Gloves.data[I].p.x+.062f)/.24f);
                    const auto C=Gloves.data[I].color;
                    auto Tone=FLinearColor::FromSRGBColor(FColor(C>>16,(C>>8)&255,C&255))*(1-.985f*T);
                    Tone.A=C==Sand::Gold||C==Sand::Brass?.79f:.03f;
                    SleeveShade[I]=Tone.ToFColor(false);
                }
                Hands->UpdateMeshSection(0,Points,Normals,TArray<FVector2D>(),SleeveShade,TArray<FProcMeshTangent>());
            }
        }
        if(Hands)Hands->SetVisibility(Visible,false);
        auto* Camera=View->GetCameraComponent();
        auto& Post=Camera->PostProcessSettings;
        Post.AutoExposureBias=.42f;
        Post.VignetteIntensity=.37f;
        Post.ColorSaturation=FVector4(1,1,1,.92f);
        Post.DepthOfFieldFocalDistance=FMath::Lerp(255.f,140.f,V.focus());
        Post.DepthOfFieldFstop=FMath::Lerp(6.f,3.2f,V.focus());
        const float Lens=FMath::Lerp(81.f,69.f,V.focus());
        Camera->SetFieldOfView(2.f*FMath::RadiansToDegrees(FMath::Atan(
            FMath::Tan(FMath::DegreesToRadians(Lens*.5f))*FMath::Clamp(Aspect/1.77778f,1.f,1.48f))));
        View->GateOffset=FVector2D::ZeroVector;
        View->SetActorLocationAndRotation(Origin()+WorldPoint(V.eye()),WorldPoint(V.direction()).Rotation());
    }
};
