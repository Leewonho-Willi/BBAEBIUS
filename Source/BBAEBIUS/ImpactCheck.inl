// Native development fixture. Playback runs the real Game::tick/strike,
// hit sockets, skinned rigs, item release, renderer, and drop emitter.
// This file schedules attacks and observations only. It never sets damage.
bool ImpactCheck=FParse::Param(FCommandLine::Get(),TEXT("ArenaImpactCheck"));
bool ImpactFilm=FParse::Param(FCommandLine::Get(),TEXT("ArenaImpactFilm"));
static constexpr int ImpactFrames=198;
struct FImpactMetrics {
    int Hits=0,Peak=0,Stains=0,Parts=0;
    float Low=0,Depth=0,Smallest=1,Pitch=0;
} Sample;
int ImpactFaults=0;
int ImpactKeys(){
    using namespace Sand;
    Title=false;Entrance=Intro=0;
    const int Frame=CheckFrame++%ImpactFrames;
    const int Test=(CheckFrame-1)/ImpactFrames;
    auto& G=Duel;
    if(Frame==0){
        G.level=Test==2?2:1;
        G.climate.forced=Climate::Clear;
        G.round();G.yaw=Tau*.25f;G.think=95;G.climate.thunder=90;
        G.a.p={0,-.83f,0};G.b.p={0,.83f,0};
        G.a.face={0,1,0};G.b.face={0,-1,0};G.b.root=95;G.b.skill=.93f;
        Sample={};
        if(ImpactFilm&&Test==0)IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("ImpactFilm")),true);
    }
    if(Frame==11||(Test==0&&Frame==88)){
        G.b.target=Test==0?Arm:Chest;
        G.b.start(Test==2?Smash:Slash,1.f,true);
    }
    if(Test==3&&Frame>6&&Frame<76)return Guard;
    return Test==0&&Frame>145&&Frame<164?Guard:0;
}
void ImpactView(FVector& Eye,FVector& Aim,float& Lens,FPostProcessSettings& Post){
    using namespace Sand;
    const int Frame=(CheckFrame-1)%ImpactFrames,Test=(CheckFrame-1)/ImpactFrames;
    auto& G=Duel;
    const auto& F=G.a;
    const auto Point=Hero.ImpactLocation(Test==0?Arm:Chest,F);
    const auto Spine=Hero.Skin->GetSocketTransform("spine_01");
    const auto Root=WorldPoint(F.p);
    int Live=0,Stains=0;
    for(auto& D:G.dust)if(D.type==1&&D.life>0)++Live;
    for(auto& D:Drops.marks)if(D.life>0&&D.age>=0)++Stains;
    if(G.contacts&1){
        ++Sample.Hits;
        Sample.Depth=FMath::Max(Sample.Depth,G.lastContact.depth);
        UE_LOG(LogTemp,Display,TEXT("IMPACT_CONTACT case=%d frame=%d zone=%d move=%d kind=%d depth=%.3f drops=%d source=%s"),
            Test,Frame,G.lastContact.zone,G.b.move,int(F.trauma.kind),G.lastContact.depth,G.lastContact.drops,*Point.ToCompactString());
    }
    Sample.Peak=FMath::Max(Sample.Peak,Live);
    Sample.Parts=FMath::Max(Sample.Parts,Hero.Pieces);
    Sample.Stains=FMath::Max(Sample.Stains,Stains);
    Sample.Low=FMath::Max(Sample.Low,F.trauma.low);
    Sample.Smallest=FMath::Min(Sample.Smallest,float(Spine.GetScale3D().GetMin()));
    Sample.Pitch=FMath::Max(Sample.Pitch,float(FMath::Abs(Spine.Rotator().Pitch)));
    const float Close=StoryEntrance::pulse(float(Frame),Test==0?76.f:10.f,Test==0?117.f:41.f,154.f,194.f);
    Aim=FMath::Lerp(Root+FVector(0,52,114),Test==0?Spine.GetLocation()+FVector(22,4,26):
        Spine.GetLocation()+FVector(0,10,10),double(Close));
    Eye=Aim+FVector(287-138*Close,108+19*Close,28-12*Close);
    Lens=57-18*Close;
    Post.DepthOfFieldFstop=9;
    Post.DepthOfFieldFocalDistance=(Aim-Eye).Length();
    const bool Still=Frame==35||Frame==52||Frame==65||Frame==91||Frame==127||Frame==133||Frame==164||Frame==185;
    if(ImpactFilm&&Test<3&&Frame%2==0){
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("ImpactFilm/%04d.png"),(CheckFrame-1)/2),false,false);
    }else if(!ImpactFilm&&Still){
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Impact%d_%03d.png"),Test,Frame),false,false);
    }
    if(Frame!=ImpactFrames-1)return;
    const bool ok=Test==0?Sample.Hits==2&&F.severed&&Sample.Parts==1&&G.debris[3].active&&
         Sample.Peak>=25&&Sample.Stains>0&&F.bleed>0&&F.warmth<100&&!F.canBlock():
        Test==1?Sample.Hits==1&&F.trauma.kind==InjuryKind::Cut&&Sample.Peak>0&&F.bleed>0&&!F.severed:
        Test==2?Sample.Hits==1&&F.trauma.kind==InjuryKind::Internal&&Sample.Depth>.8f&&Sample.Peak==0&&F.bleed==0:
        Sample.Hits==1&&Sample.Depth==0&&Sample.Peak==0&&F.hp==F.maxHp&&F.bleed==0;
    if(!ok)++ImpactFaults;
    UE_LOG(LogTemp,Display,TEXT("IMPACT_CASE case=%d gameplay=%d hits=%d parts=%d hp=%.2f bleed=%.2f warmth=%.2f peak=%d stains=%d maxFall=%.3f minSpineScale=%.3f maxPitch=%.2f guard=%d"),
        Test,int(ok),Sample.Hits,Sample.Parts,F.hp,F.bleed,F.warmth,Sample.Peak,Sample.Stains,Sample.Low,Sample.Smallest,Sample.Pitch,int(F.canBlock()));
    if(Test==3){
        UE_LOG(LogTemp,Display,TEXT("ARENA_IMPACT_END gameplay_failures=%d"),ImpactFaults);
        FPlatformMisc::RequestExit(false);
    }
}
