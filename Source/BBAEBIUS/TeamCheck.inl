// Development-only acceptance run. Enters through the title and decodes the
// staged video. The quick path skips the remainder only after playback starts.
bool TeamTest=FParse::Param(FCommandLine::Get(),TEXT("ArenaTeamTest"));
bool FullBook=FParse::Param(FCommandLine::Get(),TEXT("ArenaFullBook"));
int LobbyFrames=0,ControlFrames=0,TeamShots=0,TeamFaults=0,TeamSamples=0;
bool SawStory=false,TeamPassed=false,TeamGuard=false,TeamSeenCourt=false;
float TeamLift=0,TeamThrough=-120;
double Decoded=0;
int StereoPeak=0;
bool EntryFilm=FParse::Param(FCommandLine::Get(),TEXT("ArenaEntryFilm"));
int MovieFrames=0,GripFrames=0;
double GripError=0,StampError=10000;
TArray<uint8> ProofAudio;
void SaveProofAudio(const TCHAR* Folder){
    const FString File=FPaths::ProjectSavedDir()/Folder/TEXT("Mix48.pcm");
    const bool Saved=FFileHelper::SaveArrayToFile(ProofAudio,*File);
    UE_LOG(LogTemp,Display,TEXT("ARENA_MIX saved=%d samples=%d rate=48000 channels=2"),int(Saved),ProofAudio.Num()/4);
}
void ExpectTeam(bool Passed,const TCHAR* Topic){
    UE_LOG(LogTemp,Display,TEXT("TEAM_CHECK %s pass=%d"),Topic,int(Passed));
    if(!Passed)++TeamFaults;
}
void TeamInput(APlayerController* PC){
    if(!TeamTest||!SawStory||Arrival.active()||Story.active()||Title)return;
    ++ControlFrames;
    auto Key=[&](FKey Button,int Begin,int Length){
        const bool Down=ControlFrames==Begin;
        if(Down||ControlFrames==Begin+Length)
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Button,
                Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    Key(EKeys::W,2,30);Key(EKeys::F,22,14);
}
void TeamCheck(){
    if(!TeamTest||TeamPassed||Title)return;
    const bool RecordEntry=EntryFilm&&SawStory&&!Story.active();
    if(RecordEntry&&(Arrival.active()||(!(ControlFrames%2)&&ControlFrames<46))){
        const FString Folder=FPaths::ProjectSavedDir()/TEXT("EntryFilm");
        if(!MovieFrames)IFileManager::Get().MakeDirectory(*Folder,true);
        FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("%04d.png"),MovieFrames++),false,false);
    }
    auto CaptureFrame=[&](int Id){
        if(EntryFilm)return;
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Entry%02d.png"),Id),false,false);
    };
    if(Arrival.active()){
        using Shot=Sand::StoryEntrance::Shot;
        if(Duel.roundTime!=0||Duel.elapsed!=0||Duel.a.hp!=Duel.a.maxHp||Duel.b.hp!=Duel.b.maxHp||
           Duel.swishes||Duel.contacts)++TeamFaults;
        const int Id=int(Arrival.shot);
        const float At[]={0,2.15f,5.04f,8.1f,10.94f,13.42f,16.93f,20.f,22.94f,26.02f};
        if(!(TeamShots&(1<<Id))&&Arrival.age()>=At[Id]){
            TeamShots|=1<<Id;
            CaptureFrame(Id);
            UE_LOG(LogTemp,Display,TEXT("TEAM_SHOT %d t=%.3f hero=%.2f other=%.2f lift=%.2f"),
                Id,Arrival.age(),Duel.a.p.x,Duel.b.p.x,Duel.entry.lift);
        }
        if(Arrival.court()&&Chamber.Room&&Chamber.Crown&&Chamber.Seal){
            TeamSeenCourt=true;
            if(Arrival.shot==Shot::Seal&&Arrival.age()>=7.2f){
                if(!EntryFilm&&Arrival.age()>=8.85f&&Arrival.age()<8.883f)CaptureFrame(12);
                auto Hand=Rival.Skin->GetSocketTransform(TEXT("hand_r"));
                FVector Offset=Hand.TransformPosition(FVector(1.3,-4.4,-7.3))-
                    (Chamber.Seal->GetComponentLocation()+FVector(0,0,7.2));
                ++GripFrames;
                GripError=FMath::Max(GripError,Offset.Length());
                if(Arrival.stamps&&Arrival.age()<8.24f){
                    const FVector Wax=FContractSet::Origin()+FVector(12.7,-9.1,96.49);
                    StampError=FMath::Min(StampError,FVector::Dist(Chamber.Seal->GetComponentLocation(),Wax));
                }
            }
        }
        if(Arrival.corridor()){
            TeamLift=FMath::Max(TeamLift,Duel.entry.lift);
            TeamThrough=FMath::Max(TeamThrough,Duel.a.p.x);
        }
        if(Arrival.shot==Shot::Prepare&&Duel.entry.lift>0)++TeamFaults;
        return;
    }
    if(!SawStory)return;
    if(!ControlFrames){
        ExpectTeam(!Story.failed&&Decoded>=(FullBook?79.:1.),TEXT("staged_movie"));
        UE_LOG(LogTemp,Display,TEXT("TEAM_HAND samples=%d max_cm=%.3f wax_cm=%.3f"),GripFrames,GripError,StampError);
        ExpectTeam(GripFrames>=58&&GripError<.3&&StampError<.35,TEXT("seal_grip"));
        ExpectTeam(TeamSeenCourt&&Arrival.stamps==1,TEXT("royal_seal"));
        ExpectTeam(Arrival.calls==1&&Arrival.stops==1&&TeamLift>4.5f&&TeamThrough>-104.45f,TEXT("horn_gate"));
        ExpectTeam(TeamShots==1022&&!Arrival.skipped,TEXT("nine_shots"));
        ExpectTeam(Mixer.ready&&Mixer.issued>0&&StereoPeak>450,TEXT("stereo_bank"));
        ExpectTeam(Mixer.bed.hornSamples>36000&&Mixer.bed.hornPeak>.10f,TEXT("horn_voice"));
        ExpectTeam((Duel.a.p+Duel.b.p).len()<.005f&&Duel.roundTime==0&&!Duel.entry.enabled&&
            Duel.a.p.x<0&&Duel.b.p.x>0&&Duel.a.p.len()<13,TEXT("central_start"));
        CaptureFrame(10);
    }
    TeamGuard|=Duel.a.block;
    if(ControlFrames==26)CaptureFrame(11);
    if(ControlFrames>=47){
        ExpectTeam(TeamGuard&&!Duel.a.block&&Duel.a.p.x>Arrival.homeA.x+.20f&&Duel.roundTime>.50f&&
           Duel.playerView&&!Paused&&!Title,TEXT("movement_guard"));
        UE_LOG(LogTemp,Display,TEXT("ARENA_TEAM_END failures=%d book=%.3f horn=%d gate=%d frames=%d pcm=%d peak=%d"),
           TeamFaults,Decoded,Arrival.calls,Arrival.stops,ControlFrames,TeamSamples,StereoPeak);
        TeamPassed=true;
        FPlatformMisc::RequestExit(false);
    }
}
