#include "StoryEpilogue.h"
#include "FacePerformance.h"

// Include next to ArmoryScene.inl. The host owns the existing Upload buffers,
// which are reused after the ordinary arena update on the game thread.
struct FStoryEpilogueScene {
    AActor* Set=nullptr;
    UProceduralMeshComponent* Figures=nullptr;
    Sand::Mesh Moving;
    unsigned Bout=0;
    static FVector Origin(){return FVector(0,0,-15200);}
    // A vacant, dedicated FPerformer supplied by the host. The gameplay
    // hero (including his physics, wounds and gear) never changes owner.
    FPerformer* Lead=nullptr;
    Sand::FacePerformance Expression;
    double LastTime=0;
    void Close(){
        if(Lead){
            if(Lead->Skin)Lead->Skin->GetOwner()->Destroy();
            *Lead=FPerformer{};
            Lead=nullptr;LastTime=0;Expression.reset(0);
        }
        if(Set)Set->Destroy();
        Set=nullptr;Figures=nullptr;Bout=0;Moving.size=0;
    }
    bool Build(UWorld* World){
        Set=World->SpawnActor<AActor>();
        if(!Set){Close();return false;}
        auto* Root=NewObject<USceneComponent>(Set);
        Set->SetRootComponent(Root);
        Root->RegisterComponent();
        Root->SetWorldLocation(Origin());
        Sand::Mesh StaticSet;
        Sand::StoryEpilogue::buildSet(StaticSet);
        if(!ForumPiece(Root,StaticSet)){Close();return false;}
        Figures=ForumPiece(Root,Moving);
        if(!Figures){Close();return false;}
        auto Lamp=[&](FVector Position,FLinearColor Tint,float Lumens,float Radius,float Size,bool Shadow){
            auto* L=NewObject<UPointLightComponent>(Set);
            L->SetupAttachment(Root);
            L->SetRelativeLocation(Position);
            L->SetIntensityUnits(ELightUnits::Lumens);
            L->SetLightColor(Tint);
            L->SetIntensity(Lumens);
            L->SetAttenuationRadius(Radius);
            L->SetSourceRadius(Size);
            L->SetCastShadows(Shadow);
            L->RegisterComponent();
        };
        Lamp(FVector(-490,-164,803),FLinearColor(1,.71f,.43f),1950,810,65,true);
        Lamp(FVector(-128,-148,257),FLinearColor(1,.79f,.56f),1260,590,39,true);
        Lamp(FVector(-295,247,593),FLinearColor(.58f,.71f,1),3840,1460,143,false);
        return true;
    }
    void PoseLead(UWorld* World,const Sand::StoryEpilogue& Film){
        using Story=Sand::StoryEpilogue;
        const float Delta=float(Film.time-LastTime);
        LastTime=Film.time;
        const float Tilt=Film.phase(.53f,1.54f)-Film.phase(3.74f,1.40f);
        const float Follow=Film.phase(1.93f,1.74f);
        Sand::Fighter Stand;
        Stand.p=Story::Top-Sand::Up*152.f;
        Stand.face=Sand::dir(-.07f+.13f*Follow);
        Lead->Update(World,Stand,-1,float(Film.time),Delta,true,0);
        if(Lead->Sword)Lead->Sword->SetVisibility(false,true);
        if(Lead->Shield)Lead->Shield->SetVisibility(false,true);
        // CastMotion's signet constraint places the right grasp at
        // (42.3, 9.1, 103.69+SealLift) cm. Pivot the urn about that palm.
        Lead->Pose->Oath=.55f-.30f*Follow;
        Lead->Pose->SealHand=1;
        Lead->Pose->SealLift=15.31f+21*Tilt;
        Sand::FaceInput Look;
        Look.lookUp=-.63f+.52f*Follow;
        Look.lookRight=.16f*Follow;
        Look.effort=.22f;
        const auto Face=Expression.update(Delta,Look);
        Lead->Skin->SetMorphTarget(TEXT("BlinkL"),Face.blinkL);
        Lead->Skin->SetMorphTarget(TEXT("BlinkR"),Face.blinkR);
        Lead->Skin->SetMorphTarget(TEXT("ActCrease"),Face.crease);
        Lead->Skin->SetMorphTarget(TEXT("ClaspR"),1);
        Lead->Skin->SetMorphTarget(TEXT("ClaspL"),0);

        // E08 emits the summit stand-in and vessel first, then the diner
        // at street height, then all flying particles. Retain the latter
        // two groups intact, including particles still inside the vessel.
        int First=0;
        while(First<Moving.size&&Moving.data[First].p.x< -5)First+=3;
        for(int I=First;I<Moving.size;I++)Moving.data[I-First]=Moving.data[I];
        Moving.size-=First;
        using Sand::V;
        const V Side=Stand.face.right();
        const V Jar=Story::Top+Stand.face*.423f-Side*.044f+Sand::Up*(1.19f+.21f*Tilt);
        const V Axis=Stand.face*sinf(1.82f*Tilt)+Sand::Up*cosf(1.82f*Tilt);
        const V Lip=Jar+Axis*.225f;
        Story::oval(Moving,Jar,{.143f,.135f,.159f},0x855339);
        Sand::Gatework::post(Moving,Jar+Axis*.08f,Lip,.12f,.073f,0xbd8343,16);
        Sand::Gatework::hoop(Moving,Lip,Side,Sand::cross(Axis,Side),.077f,.016f,Sand::Gold,18,6);
        Sand::Gatework::post(Moving,Lip,Lip+Axis*.002f,.062f,.062f,Sand::Black,16);
    }
    template<class Runtime>
    bool Frame(UWorld* World,AArenaView* View,Runtime& Host,const Sand::Game& G,
               const Sand::StoryEpilogue& Film,float Aspect=16.f/9,FPerformer* Vacant=nullptr){
        if(!Film.active()||!World||!View||G.boutId!=Film.bout){Close();return false;}
        if(Set&&(!Film.won||Bout!=Film.bout))Close();
        if(Film.won){
            if(!Set&&Vacant&&!Vacant->Skin&&!Vacant->Extra)Lead=Vacant;
            Film.draw(Moving);
            if(Lead)PoseLead(World,Film);
            if(!Set){
                if(!Build(World))return false;
                Bout=Film.bout;
            }else Host.Upload(Figures,0,Moving);
        }
        const auto Shot=Film.camera(G);
        FVector Eye=WorldPoint(Shot.eye);
        if(Film.won)Eye=Origin()+Eye;
        auto* Camera=View->GetCameraComponent();
        const float Scale=Sand::cap(Aspect*9/16,1,2);
        Camera->SetFieldOfView(720.f/Sand::Tau*atanf(tanf(Shot.lens*Sand::Tau/720.f)*Scale));
        auto& Post=Camera->PostProcessSettings;
        Post.AutoExposureBias=Film.won?.40f:.19f;
        Post.VignetteIntensity=Film.won?.30f:.60f;
        View->GateOffset=FVector2D::ZeroVector;
        View->SetActorLocationAndRotation(Eye,WorldPoint(Shot.aim-Shot.eye).Rotation());
        return true;
    }
    // Bind the existing DrawHUD rectangle and Korean typeface callbacks.
    template<class Shade,class Text>
    void Caption(const Sand::StoryEpilogue& Film,Shade darken,Text line)const{
        if(!Film.active())return;
        if(Film.fade()>0)darken(Film.fade());
        if(const auto* Words=Film.subtitle())line(Words);
    }
};
