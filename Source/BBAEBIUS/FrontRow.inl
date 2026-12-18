#include "SpectatorFocus.h"
#include <optional>

// Recycle the nearest seats as the player moves around the rail.
struct FFrontRow {
    static constexpr int Count=28;
    FPerformer People[Count];
    std::optional<Sand::SpectatorFocus> Focus[Count];
    int SeatIds[Count]{};
    unsigned Bout=0;

    struct FCostume {
        UProceduralMeshComponent *Tunic=nullptr,*Shawl=nullptr;
        int Belt=0,Trim=0,Folds=0,Seat=INDEX_NONE;
    } Costumes[Count];
    TArray<FVector> Positions;
    TArray<FColor> Colors;
    void Dress(FCostume& Clothes,USkeletalMeshComponent* Skin,int Id){
        using Wardrobe=Sand::AudienceWardrobe;
        if(Clothes.Seat==Id)return;
        Clothes.Seat=Id;
        const auto Outfit=Sand::AudienceSeats::outfit(Id);
        const float Shade=.77f+Outfit.shade*.021f;
        const auto Dye=[](unsigned RGB,float Brightness){
            auto C=FLinearColor::FromSRGBColor(FColor(RGB>>16,(RGB>>8)&255,RGB&255))*Brightness;
            C.A=.03f;
            return C.ToFColor(false);
        };
        const auto Main=Wardrobe::rgb(Outfit.dye),Edge=Wardrobe::rgb(Outfit.trim);
        const int Slot=Skin->GetMaterialIndex(TEXT("Weave"));
        if(Slot!=INDEX_NONE)if(auto* Top=Cast<UMaterialInstanceDynamic>(Skin->GetMaterial(Slot))){
            Top->SetVectorParameterValue(TEXT("Variation"),FLinearColor(
                float(Main>>16),float((Main>>8)&255),float(Main&255),255.f)*(Shade/255.f));
        }
        // Recolour the existing sections only when this slot gets a different
        // rail seat. Reference the original vertices, preserving UVs and normals.
        const FColor Dyes[]={Dye(Main,Shade),Dye(Sand::Leather,1),Dye(Edge,Shade),Dye(Main,.64f*Shade)};
        const auto Recolour=[&](UProceduralMeshComponent* Item,bool Collar){
            const auto& Verts=Item->GetProcMeshSection(0)->ProcVertexBuffer;
            Positions.Reset(Verts.Num());Colors.Reset(Verts.Num());
            for(int K=0;K<Verts.Num();++K){
                const int Band=Collar?(K<Verts.Num()/4?3:2):
                    K<Clothes.Belt?0:K<Clothes.Trim?1:K<Clothes.Folds?2:3;
                Positions.Add(Verts[K].Position);Colors.Add(Dyes[Band]);
            }
            Item->UpdateMeshSection(0,Positions,TArray<FVector>(),TArray<FVector2D>(),Colors,TArray<FProcMeshTangent>());
        };
        Clothes.Tunic->SetRelativeScale3D(FVector(1,1,.81+.055*Outfit.tunic));
        Recolour(Clothes.Tunic,false);
        Clothes.Shawl->SetVisibility(Outfit.shawl!=0);
        if(Outfit.shawl){
            Clothes.Shawl->SetRelativeScale3D(FVector(1,1,.76+.118*Outfit.shawl));
            Recolour(Clothes.Shawl,true);
        }
    }
    void Update(UWorld* World,const Sand::Game& G,const Sand::Spectacle& S,float Clock,bool Title){
        using namespace Sand;
        const bool Active=!Title&&G.field&&G.a.p.len()>90;
        using Seats=AudienceSeats;
        static_assert(Seats::Front%Count==0);
        if(Bout!=G.boutId){
            Bout=G.boutId;
            for(auto& SeatFocus:Focus)SeatFocus.reset();
        }
        const auto Runner=[](const Fighter& F){
            const float Height=F.prone()?.44f:F.mounted?2.27f:1.32f;
            return SpectatorFocus::Runner{F.p+Up*Height,F.stride*F.speed};
        };
        const auto A=Runner(G.a),B=Runner(G.b);
        float Angle=atan2f(G.a.p.y,G.a.p.x);
        int Center=FMath::RoundToInt(Angle*Seats::Front/Tau);
        for(int Seat=Center-Count/2;Seat<Center+Count/2;++Seat){
            const int Id=(Seat+Seats::Front)%Seats::Front;
            const int I=Id%Count;
            auto& Cast=People[I];
            if(!Active||!Seats::open(Id)){
                Focus[I].reset();
                if(Cast.Skin){
                    Cast.Skin->GetOwner()->SetActorHiddenInGame(true);
                    Cast.Skin->SetComponentTickEnabled(false);
                }
                continue;
            }
            auto& Clothes=Costumes[I];
            if(!Cast.Skin){
                Cast.Extra=true;
                Cast.Init(World,10+I);
                Cast.Skin->SetWorldScale3D(FVector(.91+.026*(I%7)));
                Cast.Skin->HideBoneByName("head",PBO_None);
                Cast.CastHead=FPortrait::For((5*I+3)%6).Spawn(Cast.Skin);
                Mesh Drapes;
                const Tint Cloth=0xbc9566;
                V Across={0,1,0};
                const float Hem=-.46f;
                Drapes.rod(Up*Hem,Up*.038f,.324f,.251f,Cloth,32,Across,.84f);
                Clothes.Belt=Drapes.size;
                Drapes.rod(Up*.016f,Up*.075f,.26f,.254f,Leather,32,Across,.88f);
                Clothes.Trim=Drapes.size;
                Drapes.rod(Up*(Hem+.018f),Up*(Hem+.042f),.326f,.322f,0xc6a266,32,Across,.84f);
                Clothes.Folds=Drapes.size;
                for(int K=0;K<24;K++){
                    float Phi=Tau*K/24;
                    V Fold={.843f*cosf(Phi),sinf(Phi),0};
                    Drapes.rod(Fold*.244f+Up*.03f,Fold*.32f+Up*Hem,.008f,.016f,shade(Cloth,.81f),6);
                }
                Clothes.Tunic=ForgePiece(Cast.Skin,"pelvis",Drapes);
                auto* Fabric=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/BBAEBIUS/Generated/M_ArenaVertex.M_ArenaVertex"));
                Clothes.Tunic->SetMaterial(0,Fabric);
                Drapes.size=0;
                for(int K=0;K<4;K++){
                    float W=.196f-.024f*K;
                    V Base=Up*(-.09f+.025f*K);
                    Drapes.rod(Base,Base+Up*.032f,W,W-.018f,shade(Cloth,.79f+.06f*K),24,Across,.84f);
                }
                Clothes.Shawl=ForgePiece(Cast.Skin,"neck_01",Drapes);
                Clothes.Shawl->SetMaterial(0,Fabric);
            }
            auto* Figure=Cast.Skin;
            Dress(Clothes,Figure,Id);
            Figure->GetOwner()->SetActorHiddenInGame(false);
            Figure->SetComponentTickEnabled(true);
            const float Theta=Seats::angle(Id);
            const V Radial=dir(Theta),Place=Radial*Seats::Rail+Up*Seats::Floor;
            if(!Focus[I]||SeatIds[I]!=Id){
                const float Height=1.62f*(.91f+.026f*(I%7));
                Focus[I].emplace(SpectatorFocus::Seat{Place+Up*Height,Radial*(-1)},unsigned(Id));
                SeatIds[I]=Id;
            }
            const auto& Look=Focus[I]->step(S.frameDt,A,B);
            const auto Level=S.wave.at(Seats::sector(Theta),0).level;
            const float Joy=cap(Level[CrowdWave::Cheer]*1.5f);
            const float Toss=Level[CrowdWave::Flowers],Rise=Level[CrowdWave::Rise];
            const float Anger=cap(Level[CrowdWave::Boo]*1.24f);
            float T=Clock*(.83f+.047f*(I%8))+I*3.17f;
            FRotator Body=WorldPoint(Radial*(-1)).Rotation();
            Body.Yaw+=FMath::RadiansToDegrees(Look.torsoYaw);
            // Keep both feet on the tread. The pose supplies the lift and toss.
            Figure->SetWorldLocationAndRotation(WorldPoint(Place),Body);
            // The projected portrait is attached to the head. The eyes are
            // baked into its texture, so only the neck angles are applied.
            if(Cast.CastHead)Cast.CastHead->SetRelativeRotation(FRotator(
                FMath::RadiansToDegrees(Look.headPitch),FMath::RadiansToDegrees(Look.headYaw),0));
            auto* P=Cast.Pose;
            P->At=fmodf(T,P->Takes[0]->GetPlayLength());
            P->Crowd=1;
            P->Drag=sinf(T*6.7f);
            P->Lean=fmaxf(Joy*(.46f+.54f*cap(.5f+.5f*sinf(T*4.1f))),fmaxf(Toss,.72f*Rise));
            P->Labor=Anger*(.69f+.31f*cosf(T*4.3f));
            P->Flinch=cap(.3f+.27f*sinf(T)+.6f*Rise);
            P->Beat=T;
            P->Cue=Sand::PerformanceCue::spectator(I,T,Joy,Anger);
        }
    }
};
