#include "ForumArt.inl"

// Keep the cast pack's wood grain on the chamfered planks. The fittings
// inherit the plank transform, including the animated pivot and world scale.
static UProceduralMeshComponent* OakPortal(USceneComponent* Parent,const Sand::Mesh& Oak,const Sand::Mesh& Fittings){
    auto* Boards=ForumPiece(Parent,Oak);
    Boards->SetMaterial(0,Island<UMaterialInterface>(TEXT("Surfaces/M_OldOak")));
    ForumPiece(Boards,Fittings);
    return Boards;
}

// Radial wedges maintain an uninterrupted soffit. Stagger the relief
// between the front faces and extend only the key beyond the neighbouring stones.
static void LayStoneArch(FMasonry& Surface,FMasonry& Trim,FVector Centre,FVector Axis,FVector Lateral,
    double Radius,double Thickness,double Depth,int Count,double Projection){
    const auto Radial=[&](double T){return Lateral*cos(T)+FVector::UpVector*sin(T);};
    const double Step=UE_DOUBLE_PI/Count;
    for(int I=0;I<Count;++I){
        const bool Key=(I==Count/2);
        auto& M=Key?Trim:Surface;
        const double Outer=Radius+Thickness+(Key?Projection:0);
        const FVector Left=Radial(Step*I),Right=Radial(Step*(I+1));
        const FVector D=Axis*(Depth+(Key?Projection:(I%3)*.55));
        const FVector A=Centre+Left*Radius,B=Centre+Left*Outer;
        const FVector C=Centre+Right*Outer,E=Centre+Right*Radius;
        M.Face(A+D,B+D,C+D,E+D);
        M.Face(E-D,C-D,B-D,A-D);
        M.Face(A-D,B-D,B+D,A+D);
        M.Face(B-D,C-D,C+D,B+D);
        M.Face(C-D,E-D,E+D,C+D);
        M.Face(E-D,A-D,A+D,E+D);
    }
}

// The walking surfaces and the lower and upper galleries follow Cavea.h.
// Screened corridors keep the fighting floor free of traversable background props.
static void BuildColosseum(AActor* Stage){
    using Sand::Sectors;using Sand::Cavea;using Sand::Attic;using Sand::BackWall;
    FMasonry Block,Wall,Stone,Trim,Metal,Timber,Purple,Gilding,Clay;
    Sand::Mesh DoorOak,Hardware,Imperial,Guest,Sail;
    {
        Sand::ParadeDoor Portal;
        Sand::paradeDoor(Portal);
        ArenaStory::ForumArt::closed(DoorOak,Hardware,Portal.left);
        ArenaStory::ForumArt::closed(DoorOak,Hardware,Portal.right);
    }
    Sand::honorBox(Imperial,true,true);
    Sand::honorBox(Guest,false,true);
    constexpr int Spans=Sectors*6;
    constexpr double Span=2*UE_DOUBLE_PI/Spans;
    const double EdgeSlope=tan(.5*Span);
    const FVector Z=FVector::UpVector;
    auto Dir=[](double A){return FVector(cos(A),sin(A),0);};
    for(int I=0;I<Spans;++I){
        const double A=I*Span;
        const FVector X=Dir(A),Y=Z^X;
        auto Box=[&](FMasonry& M,double D,double H,double Offset,double Depth,double Width,double Height){
            M.Block(X*D+Z*(H+.5*Height)+Y*Offset,X*(Depth*.5),Y*(Width*.5),Z*(Height*.5));
        };
        auto Belt=[&](FMasonry& M,double D,double H,double Depth,double Height){
            ArenaStory::Masonry::course(X,Y,Z,EdgeSlope,D,H,Depth,Height,
                [&](FVector P,FVector Q,FVector R,FVector S){M.Face(P,Q,R,S);});
        };
        auto Arch=[&](double D,double Bottom,double Half,double Spring,double Depth){
            const FVector Center=X*D+Z*(Bottom+Spring);
            LayStoneArch(Stone,Trim,Center,X,Y,Half,57.,Depth,21,13.);
        };
        auto Shaft=[&](FMasonry& Surface,double D,double L,double H,double Low,double High,double Height,int Sides=20){
            const FVector Origin=X*D+Y*L+Z*H;
            for(int K=0;K<Sides;++K){
                const FVector A0=Dir(2*UE_DOUBLE_PI*K/Sides),A1=Dir(2*UE_DOUBLE_PI*(K+1)/Sides);
                const double R0=K%2?.945:1.,R1=K%2?1.:.945;
                Surface.Face(Origin+A0*(Low*R0),Origin+A1*(Low*R1),Origin+A1*(High*R1)+Z*Height,Origin+A0*(High*R0)+Z*Height);
            }
        };
        auto Column=[&](double D,double L,double Base,double Height,double R){
            Box(Trim,D,Base,L,2.78*R,2.78*R,19);
            Shaft(Stone,D,L,Base+19,1.34*R,1.26*R,15);
            Shaft(Trim,D,L,Base+34,1.16*R,1.12*R,11);
            Shaft(Stone,D,L,Base+45,R,.83*R,Height-102,32);
            Shaft(Metal,D,L,Base+Height-57,.89*R,.94*R,8);
            Shaft(Trim,D,L,Base+Height-49,.96*R,1.24*R,27);
            Box(Trim,D,Base+Height-22,L,R*2.86,R*2.86,22);
        };
        auto Roundel=[&](double D,double H,double L,double Radius){
            FVector Hub=X*D+Z*H+Y*L;
            for(int K=0;K<22;++K){
                auto Rim=[&](double T){return (Z*cos(T)+Y*sin(T))*Radius;};
                FVector U=Rim(K*2*UE_DOUBLE_PI/22),V=Rim((K+1)*2*UE_DOUBLE_PI/22);
                Metal.Face(Hub+U,Hub+V,Hub+V*.78-X*6,Hub+U*.78-X*6,89);
                Stone.Face(Hub+U*.78-X*6,Hub+V*.78-X*6,Hub+V*.04-X*14,Hub+U*.04-X*14,98);
            }
        };
        // Podium wall and continuous service corridor. The fighters can reach the
        // foot of the wall without intersecting the nearest spectators.
        const int Along=I%(Spans/4);
        const bool AxisGate=Along==0, Flank=Along==1||Along==Spans/4-1;
        if(!AxisGate){
            const double Recess=Flank?165.:85.;
            Belt(Wall,12185+Recess,-60,315,359);
            Belt(Block,12058+Recess,-9,101,49);
            Belt(Trim,12049+Recess,35,107,15);
            Belt(Trim,12062+Recess,247,97,21);
            Belt(Stone,12049+Recess,268,111,35);
            Belt(Trim,12053+Recess,303,111,11);
            for(double Edge:{-.5,.5})Box(Stone,12031+Recess,50,Edge*(12058+Recess)*Span,62,31,196);
            // The first flank sits behind the portal pilasters. A medal
            // here is half embedded in the jamb when viewed from the sand.
            if(!Flank&&I%3==1)Roundel(12025+Recess,155,0,53);
        }
        for(int Band=0;Band<3;++Band){
            const auto& Tier=Cavea[Band];
            const double Path=Tier.radius-203+(!Band&&Flank?115.:0.);
            const double Height=Tier.base;
            if(Band){
                const auto& Lower=Cavea[Band-1];
                double End=Lower.distance(Lower.rows-1);
                double Landing=Lower.height(Lower.rows-1);
                Belt(Block,(End+Path)*.5,Landing-182,Path-End+45,181);
                Belt(Wall,Path,Landing-98,350,Height-Landing+78);
            }
            // Do not seal the four oak portals behind a continuous apron.
            if(Band||!AxisGate){
                Belt(Wall,Path,Height-304,342,294);
                Belt(Trim,Path-170,Height-247,55,26);
                Belt(Stone,Path-163,Height-221,57,43);
                if(Band){
                    for(double Side:{-.456,.456}){
                        Box(Trim,Path-188,Height-225,Side*Path*Span,83,53,207);
                        Box(Stone,Path-192,Height-242,Side*Path*Span,89,67,29);
                    }
                    if(I%6!=0)Roundel(Path-180,Height-115,0,43);
                }
                Belt(Trim,Path,Height-12,348,12);
                Belt(Stone,Path-161,Height-31,30,62);
                Belt(Trim,Path-161,Height+31,42,6);
            }
            for(int Row=0;Row<Tier.rows;++Row){
                const double D=Tier.distance(Row),H=Tier.height(Row),W=D*Span;
                const double H0=Height-119;
                Box(Block,D,H0,0,Tier.tread+1,W+4,H-H0-7);
                Box(Stone,D,H-8,0,Tier.tread+4,W+3,8);
                if(I%6==0||(Band&&I%6==3)){
                    const double Width=I%6==0?144.:128.;
                    Box(Trim,D-Tier.tread*.65,H-Tier.rise*.53,0,Tier.tread*.5,Width,Tier.rise*.53);
                }
            }
            // Spectator entrances at the ends of marked aisles.
            if(I%6==0){
                const double D=Tier.radius+127;
                const double Spring=165;
                for(double Side:{-1.,1.}){
                    Box(Stone,D,Height,Side*174,335,72,Spring+14);
                    Box(Trim,D-11,Height+Spring-17,Side*174,365,86,23);
                }
                Box(Timber,D+100,Height,0,35,280,Spring+147);
                for(int P=-5;P<=5;++P)Box(Metal,D+72,Height,23*P,11,9,Spring+109);
                Arch(D-76,Height,140,Spring,102);
            }
        }
        // Processional entrances on the four axes. The imperial loggia
        // overlooks the two long approaches, with the smaller side gates below.
        if(AxisGate){
            constexpr double DoorPlane=100.*ArenaStory::ForumArt::GatePlane;
            const bool Royal=I%(Spans/2)==0;
            const double Width=Royal?1167.:674.;
            Box(Wall,12462,-18,0,457,Width*2,733);
            Box(Block,12218,-16,0,178,Width*2+19,18);
            Box(Trim,12102,657,0,480,Width*2+81,51);
            // The side portals share the two-leaf V2 model with the animated
            // west gate. The handles and studs stand proud of the recessed oak.
            auto* Leaves=OakPortal(Stage->GetRootComponent(),DoorOak,Hardware);
            Leaves->SetWorldLocationAndRotation(X*DoorPlane,(-X).Rotation());
            for(int K=-6;K<=6;++K){
                const double Offset=K*21;
                const double Top=332+sqrt(283*283-Offset*Offset);
                if(Top>580.)Box(Metal,DoorPlane-26,580,Offset,11,6,Top-580.);
            }
            for(int J=0;J<20;++J){
                const double T=J*UE_DOUBLE_PI/20.,U=(J+1)*UE_DOUBLE_PI/20.;
                const FVector P=X*(DoorPlane-40)+Y*(cos(T)*283.)+Z*(332.+sin(T)*283.);
                const FVector Q=X*(DoorPlane-40)+Y*(cos(U)*283.)+Z*(332.+sin(U)*283.);
                const FVector R=Q+Z*(657.-Q.Z),S=P+Z*(657.-P.Z);
                Wall.Face(P,Q,R,S);
            }
            for(double Side:{-1.,1.}){
                Box(Stone,DoorPlane-23,0,Side*287,49,57,332);
                Box(Trim,DoorPlane-30,302,Side*288,72,75,30);
                Column(100.*ArenaStory::ForumArt::PillarRadius,Side*388,0,657,61);
                for(int Outer=0;Outer<(Royal?3:1);++Outer){
                    const double Lateral=Side*(Width-91-Outer*267);
                    Box(Stone,12204,50,Lateral,83,94,601);
                    Box(Trim,12195,84,Lateral,135,115,76);
                    Roundel(12164,402,Lateral,49);
                }
            }
            Arch(DoorPlane-77,0,283,332,23);
            Box(Trim,12179,708,0,608,Width*2+99,36);
            if(Royal){
                // A recessed balcony. Warm limestone, deep porphyry folds and
                // two rows of columns make the thickness readable in silhouette.
                Box(Timber,12770,737,0,103,Width*2,607);
                for(int Step=0;Step<3;++Step)
                    Box(Stone,12529+Step*86,800,0,91,2018,39+Step*34);
                Box(Block,12341,729,0,798,Width*2,97);
                Box(Trim,11948,824,0,67,Width*2,18);
                for(int Seat=-2;Seat<=2;++Seat){
                    using namespace ArenaStory::ForumArt;
                    auto* Chair=ForumPiece(Stage->GetRootComponent(),Seat?Guest:Imperial);
                    Chair->SetWorldLocationAndRotation(X*(100.*SeatRadius)+Y*(Seat*84.)+Z*(100.*SeatFloor),(-X).Rotation());
                }
                for(double Side:{-1.,1.}){
                    Box(Wall,12300,744,Side*(Width-32),781,55,648);
                    for(int K=0;K<3;++K){
                        const double Lateral=Side*(358+K*351);
                        Column(12061,Lateral,744,599,47);
                        Column(12657,Lateral,744,599,44);
                    }
                    for(int J=0;J<40;++J)for(int K=0;K<12;K++){
                        auto Fold=[&](double U,double T){
                            const double S=sin(UE_DOUBLE_PI*T);
                            const double Pleat=cos(U*42+T*1.3)+.32*sin(U*89-T*6.);
                            const double Gather=U*(.79-S*.38)+S*.34;
                            const double L=Side*(1022-Gather*784+133*S);
                            return X*(12092-27*Pleat+11*S)+Y*L+Z*(1333-T*496-36*U*U);
                        };
                        double U=J*.025,V=U+.025,T=K/12.,B=(K+1)/12.;
                        auto& Surface=J==38||J==1||K==11?Gilding:Purple;
                        // Both gathered panels must face into the arena.
                        if(Side>0)Surface.Face(Fold(V,T),Fold(U,T),Fold(U,B),Fold(V,B));
                        else Surface.Face(Fold(U,T),Fold(V,T),Fold(V,B),Fold(U,B));
                    }
                }
                Box(Trim,12347,1336,0,929,Width*2+64,59);
                Box(Wall,12356,1395,0,856,Width*2+9,69);
                Box(Trim,12347,1464,0,970,Width*2+94,36);
                // A gabled pediment and a gilt sun disk with two laurel branches.
                for(double Side:{-1.,1.}){
                    FVector Corner=X*11872+Y*Side*(Width+85)+Z*1497;
                    FVector Peak=X*11872+Z*1781;
                    FVector Mid=X*11872+Z*1497;
                    Stone.Face(Corner,Mid,Peak,Peak+(Corner-Peak)*.006);
                    Stone.Face(Peak,Mid,Corner,Corner+(Peak-Corner)*.006);
                    Trim.Block((Peak+Corner)*.5,(Corner-Peak)*.5,X*87,Z*22);
                    Clay.Face(Peak,Corner,Corner+X*1018,Peak+X*1018,133);
                    Clay.Face(Peak+X*1018,Corner+X*1018,Corner,Peak,133);
                    for(int J=0;J<=38;++J){
                        const FVector P=FMath::Lerp(Peak,Corner,J/38.);
                        Clay.Block(P+X*510+Z*5,X*514,Y*9,Z*7);
                    }
                    for(int J=0;J<14;++J){
                        const FVector P=Peak+X*(J*73.)+Z*4;
                        const FVector Q=Corner+X*(J*73.)+Z*4;
                        Clay.Block((P+Q)*.5,(P-Q)*.5,X*3,Z*3);
                    }
                    for(int J=0;J<12;++J){
                        const double W=J/11.;
                        FVector Leaf=X*11835+Y*(Side*(115+W*418))+Z*(1543+99*W*W);
                        FVector Stem=Y*(Side*24)+Z*(16+W*13);
                        Gilding.Block(Leaf,Stem,X*7,(X^Stem).GetSafeNormal()*8);
                        Gilding.Block(Leaf-Z*11,Y*(Side*23)-Z*6,X*5,Z*5);
                    }
                }
                Roundel(11829,1615,0,94);
                for(int J=-13;J<=13;++J)
                    Box(Metal,11875,1408,76*J,30,19,42);
                for(int J=-18;J<=18;++J)for(int K=0;K<18;++K){
                    auto Cloth=[&](double U,double V){
                        const double Wave=cos(U*1.7+V*1.7)+sin(U*.61-V*1.74);
                        return X*(11835+Wave*12)+Y*(U*13.)+Z*(986-317*V+U*U*.22*V);
                    };
                    auto& Finish=K==16||J==-17||J==17?Gilding:Purple;
                    Finish.Face(Cloth(J,K/18.),Cloth(J+1,K/18.),Cloth(J+1,(K+1)/18.),Cloth(J,(K+1)/18.));
                }
                Roundel(11799,862,0,69);
                Purple.Build(Stage,TEXT("Surfaces/M_Canvas"),TEXT("M_ArenaVertex"),0x782139);
                Gilding.Build(Stage,TEXT("Surfaces/M_Bronze"),TEXT("M_ArenaVertex"),0xe2a350);
                Clay.Build(Stage,TEXT("Surfaces/M_Brick"),TEXT("M_ArenaVertex"),0x923b24);
            }
        }
        // Recessed vaulted openings. The inset spandrels close every gap
        // between the radial voussoirs and the projecting cornice above them.
        Belt(Block,16600,2840,482,151);
        Belt(Wall,BackWall,Attic-508,668,503);
        Belt(Trim,BackWall-42,Attic-26,659,49);
        for(int Level=0;Level<2;++Level){
            const double Base=Attic+Level*728;
            const double D=BackWall+Level*53;
            const double Half=.5*D*Span-151;
            const double Spring=284,Depth=Level?171:233;
            const double Top=Base+653;
            for(double Sign:{-1.,1.}){
                const double Lateral=Sign*(Half+79);
                Box(Block,D,Base,Lateral,Depth*2,162,Spring+121);
                Box(Trim,D-24,Base+Spring-20,Lateral,Depth*2.29,175,31);
                Box(Wall,D,Base+Spring+80,Lateral,Depth*1.87,164,289);
            }
            const double Lateral=D*Span*.5;
            Column(D-Depth-16,Lateral,Base,637,Level?43:49);
            Arch(D,Base,Half,Spring,Depth+11);
            constexpr int Pieces=19;
            for(int K=0;K<Pieces;++K){
                auto Edge=[&](int J){
                    double T=UE_DOUBLE_PI*J/Pieces;
                    return X*(D-Depth+6)+Y*(cos(T)*(Half+27.))+Z*(Base+Spring+sin(T)*(Half+27.));
                };
                FVector P=Edge(K),Q=Edge(K+1);
                FVector R=Q+Z*(Top-Q.Z),S=P+Z*(Top-P.Z);
                Wall.Face(P,Q,R,S,256);
                Wall.Face(S+X*(Depth*2),R+X*(Depth*2),Q+X*(Depth*2),P+X*(Depth*2),256);
            }
            if(I%2==0)Roundel(D-Depth-2,Base+529,Half*.92,42);
            Belt(Stone,D-18,Base+624,2*Depth+89,32);
            Belt(Trim,D-54,Base+656,2*Depth+68,17);
            Belt(Wall,D-33,Base+673,2*Depth+53,37);
            Belt(Trim,D-50,Base+710,2*Depth+100,31);
            for(int J=0;J<10;++J)
                Box(Stone,D-Depth-91,Base+676,((J+.5)/10.-.5)*D*Span,38,39,29);
            if(!Level){
                // The covered concourse is open to the arena but in shade at the back.
                Belt(Wall,D+369,Base,105,679);
                Belt(Trim,D+206,Base+103,148,21);
            }
        }
        const double Roof=Attic+1471;
        Belt(Wall,BackWall+66,Roof,393,116);
        Belt(Trim,BackWall+21,Roof+116,461,27);
        for(double U:{-.36,0.,.36})Box(Stone,BackWall-61,Roof,U*BackWall*Span,217,45,123);
        // The workshop cloth already includes both skins, edge ropes,
        // embroidered borders and fringe. One batch per 1/22 of the roof.
        if(I%6==0){
            Sand::VelariumPanel Panel;
            Sail.size=0;
            Sand::velarium(Sail,Panel,I/6,0.f,.35f,0.f);
            FVector Offset=Z*(100.*ArenaStory::ForumArt::SailLift);
            auto* Cloth=ForumPiece(Stage->GetRootComponent(),Sail);
            Cloth->SetWorldLocation(Offset);
            if(auto* Linen=ArenaFinish(TEXT("M_ArenaVertex")))Cloth->SetMaterial(0,Linen);
            for(int Bay=0;Bay<Sand::VelariumPanel::Bays;++Bay){
                const FVector Hoist=WorldPoint(Panel.anchor(true,Bay))+Offset;
                const FVector Clew=WorldPoint(Panel.anchor(false,Bay))+Offset;
                const FVector Axis=Hoist.GetSafeNormal2D(),Side=Z^Axis;
                const FVector Foot=Axis*16895.+Z*(Roof+65.);
                const FVector Mast=Foot+Z*695.;
                Timber.Block((Foot+Mast)*.5,Axis*14.,Side*14.,(Mast-Foot)*.5);
                Stone.Block(Foot+Z*73.,Axis*30.,Side*30.,Z*55.);
                Metal.Block(Mast,Axis*19.,Side*19.,Z*17.);
                Timber.Block((Hoist+Mast)*.5,(Mast-Hoist)*.5,Side*7.,Z*7.);
                Timber.Block((Clew+Mast)*.5,(Mast-Clew)*.5,Side*4.,Z*4.);
            }
        }
        // Flush an entire sector per component for view and shadow culling.
        if(I%6!=5)continue;
        Wall.Build(Stage,TEXT("Surfaces/M_Brick"),TEXT("M_ForumWall"));
        Block.Build(Stage,TEXT("Surfaces/M_Brick"),TEXT("M_ForumBlock"));
        Stone.Build(Stage,TEXT("Surfaces/M_Stone"),TEXT("M_ForumBlock"));
        Trim.Build(Stage,TEXT("Surfaces/M_Stone"),TEXT("M_ForumMarble"),0,false);
        // Small trim shares the shadow of its supporting masonry.
        Metal.Build(Stage,TEXT("Surfaces/M_Bronze"),nullptr,0,false);
        Timber.Build(Stage,TEXT("Surfaces/M_OldOak"),nullptr,0,false);
    }
}
