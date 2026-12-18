// Development-only repeatable shots in the actual playing field. The fixture
// fixes initial positions and the wind-up, never the outcome or crowd response.
bool Survey=FParse::Param(FCommandLine::Get(),TEXT("ArenaSurvey"));
bool Pebbles=FParse::Param(FCommandLine::Get(),TEXT("ArenaPebbles"));
bool Technical=Survey||Pebbles||FParse::Param(FCommandLine::Get(),TEXT("ArenaTechnicalTest"));
bool Film=FParse::Param(FCommandLine::Get(),TEXT("ArenaTechFilm"));
struct FTrial {
    float Bend=0,Other=0,Lean=0,Recovered=0,Speed=0,Drop=1000;
    int Poses=0,Failed=0,Loose=-1,Miss=-1;
    FVector Origin=FVector::ZeroVector;
    int KickFrame=0;
    FVector Rock=FVector::ZeroVector;
    // The fixture uses the same two completed right toe samples as Sweep.
    // Pick a low, advancing step over the clear centre strip. Plant once,
    // outside the previous toe, with the outer edge in the next toe path.
    static constexpr float TestRadius=.055f;
    static bool KickSite(Sand::V From,Sand::V To,Sand::V& Site){
        const auto Delta=To-From;
        if(To.x<-.8f||To.x>.8f||To.y<.04f||To.y>.29f||To.z<TestRadius||To.z>.122f)return false;
        if(Delta.x<.08f||Delta.len()>.35f||Delta.z>.003f||fabsf(Delta.y)>.03f)return false;
        Site={To.x+.035f,To.y+.04f,0};
        return true;
    }
    void Expect(bool Ok,const TCHAR* Name){
        if(!Ok)++Failed;
        UE_LOG(LogTemp,Display,TEXT("TECH_CHECK %s pass=%d"),Name,int(Ok));
    }
} Trial;
static constexpr int LastTrial=1950;

int TrialKeys(){
    using namespace Sand;
    if(Pebbles&&!CheckFrame)CheckFrame=1650;
    const int N=++CheckFrame;
    // Consume one completed pose per fixed physics tick. Sampling a pending
    // evaluation twice turns the next two-frame sweep into a one-frame kick.
    if(N>=1651&&Hero.Skin&&Hero.Skin->IsRunningParallelEvaluation())
        Hero.Skin->HandleExistingParallelEvaluationTask(true,true);
    Title=false;Entrance=Intro=0;
    auto& G=Duel;
    auto& A=G.a;
    auto& B=G.b;
    const auto StagePair=[&](float Gap){
        G.level=1;G.climate.forced=Climate::Clear;G.round();
        G.yaw=Tau*.25f;G.think=95;G.climate.thunder=90;
        A.p={0,-.5f*Gap,0};B.p=A.p+V{0,Gap,0};
        A.face={0,1,0};B.face={0,-1,0};B.root=95;B.skill=.93f;
    };
    if(N==1)StagePair(3.12f);
    if(!Survey&&(N==101||N==201)){
        G.climate.forced=N==101?Climate::Storm:Climate::Winter;
        G.climate.season(1);G.climate.thunder=90;
    }
    if(Survey)return 0;
    if(N==301||N==601||N==836||N==1160||N==1391||N==1491)StagePair(1.79f);
    if(N==318){B.target=Chest;B.start(Slash,.88f,true);}
    if(N==414){A.target=Chest;A.start(Thrust,.55f,false);}
    if(N==495){B.target=Leg;B.start(Slash,.8f,true);}
    if(N==614||N==692){B.target=Arm;B.start(Slash,.96f,true);}
    if(N==845||N==901){A.target=Leg;A.start(Slash,.84f,false);}
    if(N==1160)B.breath=16;
    if(N==1172){A.target=Chest;A.start(Thrust,1,false);}
    if(N==1391){
        A.p={};A.face={1,0,0};G.yaw=0;B.p={30,20,0};
    }
    if(N==1425){
        const auto& Pose=Hero.Pose->GroundResult;
        Trial.Rock=Pose.Forefoot[1];Trial.Rock.Z=0;
        auto* Model=Island<UStaticMesh>(TEXT("Sculptures/SM_Fieldstone1"));
        auto* Pebble=NewObject<UStaticMeshComponent>(Hero.Skin->GetOwner());
        Pebble->SetStaticMesh(Model);
        Pebble->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        const FBox Bounds=Model->GetBoundingBox();
        const FVector Scale=FVector(13.2,10,3.1)/Bounds.GetSize();
        Pebble->SetWorldScale3D(Scale);
        Pebble->SetWorldLocation(Trial.Rock+FVector(0,0,.62)-Bounds.GetCenter()*Scale);
        Pebble->RegisterComponent();
        Terrain.add({float(Trial.Rock.X),float(Trial.Rock.Y),1,0,6.6f,5,2.17f});
    }
    if(N==1491){
        A.p={Standards[0].x+.32f,Standards[0].y-5.1f,0};B.p={102,38,0};
        G.yaw=Tau*.25f;A.face={0,1,0};
    }
    const auto PlantLoose=[&](V Site,float Radius){
        Trial.Loose=Gravel.Place(Site,Radius,0,.62f);
        Trial.Miss=Gravel.Place({Site.x,-.67f,0},Radius,1,.94f);
        Trial.Origin=WorldPoint(Gravel.Field.stones[Trial.Loose].p);
    };
    if(N==1651){
        StagePair(20);
        A.p={-1.7f,0,0};B.p={18,0,0};A.face={1,0,0};G.yaw=0;
        // Match the isolated and full runs. Reset only the initial gait phase.
        Hero.Cycle=0;
        if(Pebbles){
            // Keep explicit placement overrides for manual near-miss checks.
            float Along=.232f,Cross=.145f,Radius=.049f;
            const bool XSet=FParse::Value(FCommandLine::Get(),TEXT("GravelX="),Along);
            const bool YSet=FParse::Value(FCommandLine::Get(),TEXT("GravelY="),Cross);
            const bool SizeSet=FParse::Value(FCommandLine::Get(),TEXT("GravelRadius="),Radius);
            if(XSet||YSet||SizeSet)PlantLoose({cap(Along,-.9f,.9f),cap(Cross,-.28f,.28f),0},
                cap(Radius,.035f,.084f));
        }
    }
    if(N>=1690&&N<1727){
        const auto& Prior=Gravel.Track[2];
        if(Trial.Loose<0&&Prior.Valid&&Hero.Pose&&Hero.Pose->GroundResult.Evaluated){
            const auto Toe=Gravel.Metric(Hero.Pose->GroundResult.ToeBox[1]);
            V Site;
            if(FTrial::KickSite(Prior.P,Toe,Site)){
                PlantLoose(Site,FTrial::TestRadius);
                UE_LOG(LogTemp,Display,TEXT("TECH_KICK_SITE frame=%d from=%s to=%s centre=%s"),
                    N,*WorldPoint(Prior.P).ToCompactString(),*WorldPoint(Toe).ToCompactString(),
                    *Trial.Origin.ToCompactString());
            }
        }
        return Sand::Forward;
    }
    if(N>=318&&N<368&&B.swing>0&&B.swing<.5f)return Guard;
    if(N>=545&&N<598)return Right;
    if(N>=742&&N<=825)return Guard;
    if(N>=1495&&N<1562)return Sand::Forward;
    return 0;
}

void TrialView(const FPerformer& Opponent,FVector& Eye,FVector& Aim,float& Lens,FPostProcessSettings& Post){
    const int N=CheckFrame;
    auto& G=Duel;
    const FVector P=WorldPoint(G.a.p),Q=WorldPoint(G.b.p);
    const auto& Pose=Hero.Pose->GroundResult;
    if(Pose.Evaluated)++Trial.Poses;
    if(Survey){
        if(N<64){
            Eye=P+FVector(6920,1640,1630);Aim=P+FVector(-1700,0,790);Lens=76;
        }else if(N<123){
            Eye=P+FVector(482,-187,83);Aim=P+FVector(0,126,102);Lens=63;
        }else if(N<171){
            Eye=P+FVector(302,-35,22);Aim=P+FVector(-122,111,88);Lens=63;
        }else if(N<217){
            Eye=P+FVector(5301,-823,630);Aim=P+FVector(-100,214,1531);Lens=82;
        }else if(N<270){
            Eye=FVector(-4975,-2689,5678);Aim=FVector(-8790,803,1910);Lens=82;
        }else if(N<321){
            const FVector Out(.92718,.37461,0);
            Eye=Out*11990+FVector(0,0,497);Aim=Out*12724+FVector(0,0,593);Lens=68;
        }else if(N<371){
            Eye=FVector(-9980,425,273);Aim=FVector(-12240,0,495);Lens=65;
        }else if(N<421){
            Eye=P+FVector(283,-173,139);Aim=P+FVector(0,142,109);Lens=74;
        }else{
            Eye=P+FVector(103,162,156);Aim=P+FVector(0,4,143);Lens=39;
        }
        Post.DepthOfFieldFocalDistance=(Eye-Aim).Length();
        Post.DepthOfFieldFstop=11;
        for(int Frame:{42,61,102,154,203,255,311,361,411,461}){
            if(N==Frame)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Forum%04d.png"),N),false,false);
        }
        if(N>=468){
            UE_LOG(LogTemp,Display,TEXT("ARENA_SURVEY_END tracks=%d sky=%d stamps=%d"),int(Weather.HasTracks),int(Weather.Sky!=nullptr),Tracks.Steps);
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(N<55){
        Eye=P+FVector(6920,1640,1630);
        Aim=P+FVector(-1700,0,790);Lens=76;
    }else if(N<=300){
        Eye=P+FVector(482,-187,83);Aim=P+FVector(0,126,102);Lens=63;
    }else if(N<403){
        Eye=P+FVector(418,43,134);Aim=P+FVector(0,78,131);Lens=53;
    }else if(N<495){
        Eye=Q+FVector(284,-164,124);Aim=Q+FVector(0,-47,125);Lens=46;
    }else if(N<601){
        Aim=(P+Q)*.5+FVector(0,0,67);Eye=Aim+FVector(373,-44,-22);Lens=61;
        if(N>=558&&N<=590)Trial.Speed=FMath::Max(Trial.Speed,G.a.speed);
    }else if(N<836){
        Aim=P+FVector(0,15,N<684?126.:103.);
        Eye=Aim+FVector(-263,111,7);Lens=55;
    }else if(N<1160){
        Aim=Q+FVector(0,-13,N<=1040?84.:58.);
        Eye=Aim+FVector(304,-155,-16);Lens=57;
    }else if(N<1391){
        Aim=Q+FVector(0,-26,86);Eye=Aim+FVector(310,-212,17);Lens=53;
        if(Opponent.Fallen)Trial.Drop=FMath::Min(Trial.Drop,float(Opponent.Skin->GetSocketLocation("pelvis").Z));
    }else if(N<1491){
        Aim=(N<1425?Pose.Forefoot[1]:Trial.Rock)+FVector(-4,0,4.2);
        Eye=Aim+FVector(18,53,5);Lens=41;
        if(N>=1425){
            Trial.Bend=FMath::Max(Trial.Bend,Pose.Dent[1]);
            Trial.Other=FMath::Max(Trial.Other,Pose.Dent[0]);
        }
    }else if(N<=1650){
        Aim=P+FVector(0,20,114);Eye=Aim+FVector(-324,208,6);Lens=52;
        Trial.Lean=FMath::Min(Trial.Lean,Pose.Side);
        if(N>=1635)Trial.Recovered=FMath::Max(Trial.Recovered,FMath::Abs(Pose.Side));
        if(N==1650)Trial.Expect(Trial.Lean<-.015f&&Trial.Recovered<.012f,TEXT("shoulder"));
    }else if(Trial.Loose<0){
        // A missing or stale foot pose is itself a failed setup. Never
        // manufacture a kick or index a stone that was not placed.
        Aim=FVector(-7,14,16);Eye=Aim+FVector(41,159,22);Lens=52;
        if(N==LastTrial)Trial.Expect(false,TEXT("loose_setup"));
    }else{
        auto& R=Gravel.Field.stones[Trial.Loose];
        const FVector Stone=WorldPoint(R.p);
        if(!Trial.KickFrame&&R.kicks)Trial.KickFrame=N;
        const float At=Trial.KickFrame?Sand::cap((N-Trial.KickFrame)/35.f):0;
        Aim=Stone+FVector(-20+20*At,0,11-7*At);
        Eye=Aim+FVector(41+25*At,159-41*At,22+15*At);
        Lens=52;
        if((N>=1699&&N<=1735&&N%3==0)||N==1850||N==LastTrial){
            UE_LOG(LogTemp,Display,TEXT("TECH_GRAVEL frame=%d root=%s feet=%s %s rock=%s speed=%.3f turn=%.2f strikes=%d foot=%d"),
                N,*P.ToCompactString(),*Pose.Forefoot[0].ToCompactString(),*Pose.Forefoot[1].ToCompactString(),
                *Stone.ToCompactString(),R.v.len(),R.angle,R.kicks,R.lastFoot);
        }
        if(N==LastTrial){
            const auto& NearMiss=Gravel.Field.stones[Trial.Miss];
            Trial.Expect(!NearMiss.kicks&&NearMiss.run==0,TEXT("loose_miss"));
            Trial.Expect(R.kicks==1&&R.lastFoot==1,TEXT("loose_kick"));
            Trial.Expect((Stone-Trial.Origin).Size2D()>16&&R.angle>2&&R.run>.2f,TEXT("loose_roll"));
            if(Weather.HasTracks){
                Trial.Expect(Tracks.Steps>=3&&Tracks.Scuffs>5,TEXT("sand_traces"));
                UE_LOG(LogTemp,Display,TEXT("TECH_TRACKS steps=%d scuffs=%d"),Tracks.Steps,Tracks.Scuffs);
            }
            Trial.Expect(!R.awake&&R.grounded&&R.v.len()<.02f,TEXT("loose_stop"));
        }
    }
    Post.DepthOfFieldFocalDistance=(Eye-Aim).Length();
    Post.DepthOfFieldFstop=N>=1391&&N<1491?12:6.3;
    if(N==89)Trial.Expect(Weather.Ground&&G.climate.water==0&&G.climate.ice==0,TEXT("sand"));
    if(N==195)Trial.Expect(G.climate.water>.6f&&G.climate.rain>.95f,TEXT("rain"));
    if(N==295)Trial.Expect(G.climate.snow>.95f&&G.climate.ice>.56f,TEXT("snow"));
    if(N==363)Trial.Expect(G.parries==1&&Spectators.thrown==23&&Spectators.cheer>.8f,TEXT("parry"));
    if(N==431)Trial.Expect(G.hurtRival==1&&Spectators.cheer>.6f,TEXT("rival_hit"));
    if(N==540)Trial.Expect(G.hurtHero==1&&Spectators.boo>.6f,TEXT("hero_hit"));
    if(N==597)Trial.Expect(G.a.slow>0&&Trial.Speed>.1f&&Trial.Speed<1.5f,TEXT("limp"));
    if(N==818)Trial.Expect(G.a.severed&&!G.a.block&&G.a.warmth<96&&G.debris[3].active&&
        Drops.cursor>0&&Hero.Arm,TEXT("lost_guard"));
    if(N==995)Trial.Expect(G.b.legLost&&G.b.hop>0&&Opponent.Leg,TEXT("balance"));
    if(N==1150)Trial.Expect(G.b.crawling(),TEXT("crawl"));
    if(N==1230)Trial.Expect(G.b.lung>0&&G.b.breath<21,TEXT("breath"));
    if(N==1389)Trial.Expect(!G.b.hp&&Opponent.Fallen&&Trial.Drop<60,TEXT("chaos"));
    if(N==1485)Trial.Expect(Trial.Bend>.035f&&Trial.Other<.03f,TEXT("sole"));
    for(int Frame:{42,89,195,295,355,374,429,440,534,577,652,732,776,827,919,960,1040,1152,1230,1378,
                   1423,1460,1546,1555,1564,1577,1642,1686,1701,1706,1709,1712,1715,1718,1721,1725,1732,1744,1772,1810,1901}){
        if(Frame!=N)continue;
        UE_LOG(LogTemp,Display,TEXT("TECH frame=%d rain=%.2f wet=%.2f snow=%.2f ice=%.2f cheer=%.2f boo=%.2f petals=%d zone=%d drops=%d speed=%.2f temp=%.1f breath=%.1f foot=%.3f/%.3f side=%.3f"),
            N,G.climate.rain,G.climate.water,G.climate.snow,G.climate.ice,Spectators.cheer,Spectators.boo,
            Spectators.thrown,G.lastContact.zone,G.lastContact.drops,G.a.speed,G.a.warmth,G.b.breath,Pose.Dent[0],Pose.Dent[1],Pose.Side);
        if(!Film)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Trial%04d.png"),N),false,false);
    }
    if(Film){
        const FString Dir=FPaths::ProjectSavedDir()/TEXT("Technical");
        if(N==1)IFileManager::Get().MakeDirectory(*Dir,true);
        if(N%2==1)FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("%05d.png"),N/2),false,false);
        Recorded.atmosphere(Spectators.waveBoo,Spectators.waveCheer,G.climate.rain,G.climate.thunder,0);
        Recorded.gravel(Gravel.Loud,Gravel.Rumble);
        Recorded.trigger(G.sounds,G.impact,Transition);
        int16 Samples[400];
        Recorded.render(Samples,400,G.cheer,false,G.phase,false,false);
        Soundtrack.Append(reinterpret_cast<uint8*>(Samples),sizeof(Samples));
        if(N==LastTrial)FFileHelper::SaveArrayToFile(Soundtrack,*(Dir/TEXT("Soundtrack.pcm")));
    }
    if(N==LastTrial){
        UE_LOG(LogTemp,Display,TEXT("ARENA_TRIAL_END failures=%d poses=%d speed=%.3f hip=%.1f dent=%.3f opposite=%.3f side=%.3f recovery=%.4f"),
            Trial.Failed,Trial.Poses,Trial.Speed,Trial.Drop,Trial.Bend,Trial.Other,Trial.Lean,Trial.Recovered);
        FPlatformMisc::RequestExitWithStatus(false,Trial.Failed?1:0);
    }
}
