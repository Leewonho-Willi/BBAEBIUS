// A course spans a fixed angle, so the inner and outer edges need different
// widths. Adjacent courses meet on a radial plane, including at the 22 sector
// boundaries. Six quads, with the same UV axes as the old rectangular blocks.
namespace ArenaStory::Masonry {
template<class Vector,class Surface>
inline void course(Vector radial,Vector tangent,Vector up,double slope,double distance,
                   double base,double depth,double height,Surface&& face){
    const Vector left=radial-tangent*slope,right=radial+tangent*slope;
    const Vector bottom=up*base,rise=up*height;
    const double inner=distance-depth*.5,outer=distance+depth*.5;
    const Vector a=left*inner+bottom,b=right*inner+bottom;
    const Vector c=right*outer+bottom,d=left*outer+bottom;
    face(b,c,d,a);
    face(a+rise,d+rise,c+rise,b+rise);
    face(a+rise,b+rise,b,a);
    face(d,c,c+rise,d+rise);
    face(d,d+rise,a+rise,a);
    face(b,b+rise,c+rise,c);
}
} // namespace ArenaStory::Masonry

#ifndef BBAEBIUS_COURSE_TEST
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/PackageName.h"
#include "Cavea.h"
#include "SandBed.h"

// The team's Studio pack includes the detailed materials. Legacy StageCast
// checkouts keep their original shaded surface if the optional package is absent.
static UMaterialInterface* ArenaFinish(const TCHAR* Name){
    FString Path=FString(TEXT("/Game/BBAEBIUS/Generated/"))+Name;
    if(!FPackageName::DoesPackageExist(Path))return nullptr;
    return LoadObject<UMaterialInterface>(nullptr,*(Path+TEXT(".")+Name));
}

// Arcades are built in local radial coordinates. Texel density stays constant across spans.
struct FMasonry {
    TArray<FVector> V,N;
    TArray<FProcMeshTangent> Tangents;
    TArray<int32> Index;
    TArray<FVector2D> UV;
    void Face(FVector A,FVector B,FVector C,FVector D,float Tile=245){
        int Base=V.Num();
        FVector X=(B-A).GetSafeNormal(),Normal=(X^(D-A)).GetSafeNormal(),Y=Normal^X;
        for(FVector P:{A,B,C,D}){
            V.Add(P);N.Add(Normal);Tangents.Emplace(X,false);
            UV.Emplace((X|P)/Tile,(Y|P)/Tile);
        }
        for(int J:{0,2,1,0,3,2})Index.Add(Base+J);
    }
    void Block(FVector P,FVector X,FVector Y,FVector Z){
        // Mirrored roof beams and laurel sprigs reverse the handedness of
        // the basis. Keep the solid but point all six faces outwards.
        if(((X^Y)|Z)<0.)Y=Y*(-1.);
        for(int I=0;I<3;I++){
            for(int D:{-1,1}){
                FVector Q=P+Z*D,R=Y*D;
                Face(Q-X-R,Q+X-R,Q+X+R,Q-X+R);
            }
            FVector Temp=X; X=Y; Y=Z; Z=Temp;
        }
    }
    void Build(AActor* Stage,const TCHAR* Path,const TCHAR* Finish=nullptr,unsigned Tint=0,bool Shadow=true){
        if(!V.Num())return;
        auto* Mesh=NewObject<UProceduralMeshComponent>(Stage);
        Mesh->SetMobility(EComponentMobility::Static);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        auto* Surface=Finish?ArenaFinish(Finish):nullptr;
        Mesh->SetMaterial(0,Surface?Surface:Island<UMaterialInterface>(Path));
        if(!Shadow||FCString::Strcmp(Path,TEXT("Surfaces/M_Silt"))==0)Mesh->SetCastShadow(false);
        TArray<FColor> Dye;
        if(Tint)Dye.Init(FLinearColor::FromSRGBColor(FColor(Tint>>16,(Tint>>8)&255,Tint&255,0)).ToFColor(false),V.Num());
        Mesh->CreateMeshSection(0,V,Index,N,UV,Dye,Tangents,false);
        Mesh->RegisterComponent();
        V.Reset();N.Reset();Index.Reset();UV.Reset();Tangents.Reset();
    }
};

#include "Colosseum.inl"

static void BuildForum(AActor* Stage,Sand::Footing::Terrain& Terrain){
    auto* Ground=NewObject<UBoxComponent>(Stage);
    Stage->SetRootComponent(Ground);
    Ground->SetMobility(EComponentMobility::Static);
    Ground->InitBoxExtent({16200,16200,40});
    Ground->SetCollisionProfileName(TEXT("BlockAll"));
    Ground->SetWorldLocation({0,0,-40});
    Ground->RegisterComponent();
    FRandomStream Random(6059);
    auto R=[&](){return Random.FRand();};
    const FVector Z=FVector::UpVector;
    auto Radial=[](double A){return FVector(cos(A),sin(A),0);};
    TMap<FString,UInstancedStaticMeshComponent*> Sets;
    auto Plant=[&](FString Name,FVector Foot,float Width,float Height,float Angle){
        auto*& Batch=Sets.FindOrAdd(Name);
        if(!Batch){
            Batch=NewObject<UInstancedStaticMeshComponent>(Stage);
            Batch->SetMobility(EComponentMobility::Static);
            Batch->SetStaticMesh(Island<UStaticMesh>(TEXT("Sculptures/SM_")+Name));
            Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Batch->SetCastShadow(false);
        }
        FBox B=Batch->GetStaticMesh()->GetBoundingBox();
        FVector Size=B.GetSize();
        double Scale=Width/FMath::Max(Size.X,Size.Y);
        FVector S(Scale,Scale,Height/Size.Z);
        FVector Anchor=B.GetCenter();Anchor.Z=B.Min.Z;
        FQuat Q(Z,Angle);
        Batch->AddInstance(FTransform(Q,Foot-Q.RotateVector(Anchor*S),S));
        if(Name==TEXT("Fieldstone1")||Name==TEXT("Fieldstone2")){
            Terrain.add({float(Foot.X),float(Foot.Y),cosf(Angle),sinf(Angle),
                float(Size.X*Scale*.5),float(Size.Y*Scale*.5),float(Foot.Z)+Height});
        }
    };
    FMasonry Track;
    if(ArenaFinish(TEXT("M_Harena"))){
        Sand::SandBed::mesh([&](int X,int Y){
            Track.N.Add(Z);Track.Tangents.Emplace(FVector::ForwardVector,false);
            Track.UV.Emplace(X/385.,Y/385.);
            return Track.V.Emplace(X,Y,0);
        },[&](int A,int B,int C){Track.Index.Append({A,C,B});});
        auto* Bed=NewObject<UProceduralMeshComponent>(Stage);
        Bed->SetMobility(EComponentMobility::Movable);
        Bed->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Bed->SetCanEverAffectNavigation(false);
        Bed->SetMaterial(0,Island<UMaterialInterface>(TEXT("Surfaces/M_Silt")));
        Bed->SetCastShadow(false);
        Bed->CreateMeshSection(0,Track.V,Track.Index,Track.N,Track.UV,TArray<FColor>(),Track.Tangents,false);
        Bed->RegisterComponent();
        UE_LOG(LogTemp,Display,TEXT("ARENA_BED vertices=%d triangles=%d"),Track.V.Num(),Track.Index.Num()/3);
    }else{
        Track.Face({-18200,-18200,0},{18200,-18200,0},{18200,18200,0},{-18200,18200,0},385);
        Track.Build(Stage,TEXT("Surfaces/M_Silt"));
    }
    BuildColosseum(Stage);
    constexpr double Turn=2*UE_DOUBLE_PI;
    // Keep the skyline above the Roman galleries clear. Nothing should pierce
    // the arcade openings, or place woodland vegetation on the fighting floor.
    for(int I=0;I<3200;I++){
        float A=R()*Turn,L=2+R()*R()*13;
        FVector P=Radial(A)*(300+sqrtf(R())*11700);
        Plant(I%2?TEXT("Fieldstone1"):TEXT("Fieldstone2"),P-Z*(L*.2),L,L*.36,R()*Turn);
    }
    for(auto& Pair:Sets)Pair.Value->RegisterComponent();
    NewObject<USkyAtmosphereComponent>(Stage)->RegisterComponent();
    auto* Sun=NewObject<UDirectionalLightComponent>(Stage);
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetWorldRotation(FRotator(-31,133,0));
    Sun->SetLightColor(FLinearColor(1,.824f,.662f));
    Sun->SetIntensity(10.2f);
    Sun->SetAtmosphereSunLight(true);
    Sun->SetLightSourceAngle(1.45f);
    Sun->SetVolumetricScatteringIntensity(1.5f);
    Sun->RegisterComponent();
    auto* Sky=NewObject<USkyLightComponent>(Stage);
    Sky->SetMobility(EComponentMobility::Movable);
    Sky->SetRealTimeCapture(true);
    Sky->SetIntensity(1.8f);
    Sky->RegisterComponent();
    auto* Bounce=NewObject<UDirectionalLightComponent>(Stage);
    Bounce->SetMobility(EComponentMobility::Movable);
    Bounce->SetWorldRotation(FRotator(-22,-26,0));
    Bounce->SetLightColor(FLinearColor(.66f,.81f,1));
    Bounce->SetCastShadows(false);
    Bounce->SetIntensity(3.06f);
    Bounce->SetVolumetricScatteringIntensity(.07f);
    Bounce->RegisterComponent();
    auto* Mist=NewObject<UExponentialHeightFogComponent>(Stage);
    Mist->SetFogDensity(.012f);
    Mist->SetFogHeightFalloff(.25f);
    Mist->SetStartDistance(1100);
    Mist->SetVolumetricFog(true);
    Mist->SetVolumetricFogDistance(19000);
    Mist->SetFogInscatteringColor(FLinearColor(.18f,.245f,.315f));
    Mist->RegisterComponent();
}
#endif // BBAEBIUS_COURSE_TEST
