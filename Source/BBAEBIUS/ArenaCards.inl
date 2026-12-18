// Development-only in-engine presentation check. Schedule the encounter and
// player input, then observe the actual rendering slots, damage and projectiles.
bool Cards=FParse::Param(FCommandLine::Get(),TEXT("ArenaStoryCheck"));
struct FStoryCheck {
    int Failures=0,Slot=-1;
    TWeakObjectPtr<USkeletalMeshComponent> Skin;
    bool Net=false,Sling=false,Bound=false,Thrown=false;
    void Require(bool Ok,const TCHAR* Name){
        if(!Ok)++Failures;
        UE_LOG(LogTemp,Display,TEXT("CARD_CHECK %s pass=%d"),Name,int(Ok));
    }
} Check;

int CardKeys(){
    using namespace Sand;
    auto& G=Duel;
    const int N=++CheckFrame;
    auto Bout=[&](int Index,float Gap){
        G.climate.forced=Climate::Clear;
        G.level=Index;G.round();
        G.a.p.x=-Gap*.5f;G.b.p.x=Gap*.5f;
        Entrance=Intro=0;G.yaw=0;
    };
    if(N==1){
        G.selectSeries(Series::Story);
        Title=true;
    }
    if(N==64){Title=false;Bout(1,4.9f);}
    if(N==151){
        Bout(7,30);
        for(auto& L:G.lanes){
            L.ally.p.x=-4.6f;L.rival.p.x=4.6f;
            L.ally.p.y*=.81f;L.rival.p.y*=.81f;
        }
    }
    if(N==261)return CycleRival;
    if(N==328){
        Bout(8,11.f);G.think=50;
        G.b.root=25;
    }
    if(N==399){
        G.a.p.x=-2.55f;G.b.p.x=2.55f;
        // Freeze the windup timing, not the result of the throw.
        G.b.target=Chest;G.b.start(Net,.41f,true);G.b.throwing=Throw::CastNet;
        G.b.wind=.45f;G.b.swing=.83f;
    }
    if(N==530){Bout(9,3.7f);G.think=42;}
    if(N==622){
        G.selectSeries(Series::Infinite);
        Bout(11,11.8f);
        G.b.root=20;G.think=.37f;
    }
    if(N>=78&&N<=109)return Sand::Forward|Creep;
    if(N>=202&&N<=248)return Sand::Forward;
    if(N>563&&N<605)return Guard;
    return 0;
}

void CardView(const FPerformer& Opponent,FVector& Eye,FVector& Aim,float& Lens,FPostProcessSettings& Post){
    using namespace Sand;
    const int N=CheckFrame;
    auto& G=Duel;
    const FVector P=WorldPoint(G.a.p),Q=WorldPoint(G.b.p);
    if(N==39)Check.Require(Title&&G.series==Series::Story,TEXT("story_menu"));
    if(N>=101&&N<=150){
        Aim=Q+FVector(-61,0,112);Eye=Q+FVector(-315,225,79);Lens=57;
    }
    if(N==132)Check.Require(!Title&&G.card.stage==1&&G.b.rank==1&&
        Opponent.Kit==School::Murmillo&&Opponent.Helm&&Opponent.Shield,TEXT("novicius"));
    if(N>=151&&N<328){
        if(N<205){
            Eye=FVector(-2877,1068,1074);Aim=FVector(-413,0,98);Lens=64;
        }else if(N<261){
            Eye=P+FVector(373,507,111);Aim=P+FVector(75,0,152);Lens=55;
        }else if(N>295){
            Eye=FVector(-122,76,279);Aim=FVector(-75,-539,114);Lens=63;
        }
        if(N==185){
            bool Assigned=Team.Visible&&G.a.mounted&&Steed.Horse&&Steed.Horse->IsVisible()&&
                G.standing(true)==5&&G.standing(false)==5;
            for(auto& L:G.lanes)Assigned&=L.ally.rank==2&&L.rival.rank==3;
            for(int I=0;I<9;++I)Assigned&=Team.Member[I].Skin&&Team.Member[I].Skin->IsRegistered();
            Check.Require(Assigned,TEXT("mounted_five"));
            Check.Skin=Opponent.Skin;Check.Slot=G.b.slot;
        }
        if(N==285){
            Check.Require(Check.Slot!=G.b.slot&&G.focusChanges==1&&Check.Skin.IsValid()&&
                Check.Skin.Get()==Team.Member[Check.Slot].Skin,TEXT("target_swap"));
        }
    }
    if(N>=328&&N<530){
        if(N<399){
            Eye=FVector(1637,2264,1108);Aim=FVector(23,0,335);Lens=57;
        }else if(N<=473){
            Eye=FVector(-121,554,533);Aim=FVector(48,0,492);Lens=68;
        }else{
            Eye=P+FVector(283,228,115);Aim=P+FVector(5,0,95);Lens=55;
        }
        if(N==371)Check.Require(Bridge.Owner&&G.a.p.z==DeckZ&&G.b.p.z==DeckZ&&
            !Team.Visible&&G.b.rank==4&&Opponent.Kit==School::Retiarius&&!G.a.mounted,TEXT("retiarius_bridge"));
        Check.Net|=G.missile.type==Throw::CastNet&&Flight.size>0;
        Check.Bound|=G.a.root>0&&Flight.size>0&&Snare.age>.2f&&
            (Snare.nodes[3][4]-Snare.nodes[3][14]).len()>.35f;
        if(N==526)Check.Require(Check.Net&&Check.Bound,TEXT("net"));
    }
    if(N>=530&&N<622){
        Eye=Q+FVector(-362,-282,133);Aim=Q+FVector(-68,0,116);Lens=53;
        if(N==580)Check.Require(!Bridge.Owner&&G.b.rank==5&&Opponent.Kit==School::Hoplomachus&&G.a.block,TEXT("primus_palus"));
    }
    if(N>=622){
        if(N<662){Eye=Q+FVector(-263,192,116);Aim=Q+FVector(-8,0,131);Lens=54;}
        else if(N<750){
            Eye=FVector(163,1117,251);Aim=FVector(0,0,145);Lens=68;
        }
        Check.Thrown|=G.b.throwing==Throw::Stone;
        Check.Sling|=G.missile.type==Throw::Stone&&Flight.size>0;
        if(N==794){
            Check.Require(G.endless&&G.card.rank==5&&Opponent.Kit==School::Slinger&&
                Check.Thrown&&Check.Sling,TEXT("endless_sling"));
            UE_LOG(LogTemp,Display,TEXT("ARENA_CARDS_END failures=%d tracks=%d hooves=%d"),Check.Failures,Tracks.Steps,Tracks.Hooves);
            FPlatformMisc::RequestExitWithStatus(false,Check.Failures?1:0);
        }
    }
    if(!Title){Post.DepthOfFieldFocalDistance=(Eye-Aim).Length();Post.DepthOfFieldFstop=9;}
    for(int Frame:{46,90,144,192,236,280,316,379,416,439,451,501,586,657,689,711,734,780})
        if(N==Frame)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Card%04d.png"),N),false,false);
}
bool CardHUD()const{
    return CheckFrame<101||(CheckFrame>=261&&CheckFrame<296)||CheckFrame>=750;
}
