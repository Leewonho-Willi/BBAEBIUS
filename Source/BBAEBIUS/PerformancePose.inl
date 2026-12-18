#include "Misc/FileHelper.h"

// File access and clip selection happen on the game thread. Worker evaluation
// receives only the sampled transforms and envelope. No animation owns a file.
struct FMeasuredPose {
    FQuat Q[Sand::Performance::Joints];
    FVector Hips=FVector::ZeroVector;
    Sand::PerformanceCue Active;
    float Alpha=0;
    static const Sand::Performance& Library(){
        static const Sand::Performance Bank=[](){
            TArray<uint8> Stream;
            Sand::Performance Result;
            if(FFileHelper::LoadFileToArray(Stream,*(FPaths::ProjectContentDir()/TEXT("Field/Movement.bin"))))
                Result.load(Stream.GetData(),Stream.Num());
            UE_LOG(LogTemp,Display,TEXT("ARENA_MOCAP clips=%d poses=%d"),
                Result.ready()?Sand::Performance::Clips:0,int(Result.data.size()/Sand::Performance::Stride));
            return Result;
        }();
        return Bank;
    }
    void Update(Sand::PerformanceCue Cue,float Dt){
        if(Cue.clip<0){
            Alpha=FMath::Max(0.f,Alpha-9.f*Dt);
            return;
        }
        const auto& Bank=Library();
        if(!Bank.ready()){Alpha=0;return;}
        if(Cue.gesture()){
            Cue.phase=FMath::Fmod(Cue.phase/Bank.seconds(Cue.clip),1.f);
            Cue.weight*=Sand::cap(FMath::Min(Cue.phase,1-Cue.phase)*23);
        }
        Sand::Performance::Pose Raw,Run;
        if(!Bank.sample(Cue.clip,Cue.phase,Raw)){Alpha=0;return;}
        const bool BlendRun=Cue.upperBlend()&&Bank.sample(9,Cue.phase,Run);
        const bool Carry=Active.move()&&Cue.move()&&Alpha>.02f;
        const bool Switch=Active.clip!=Cue.clip;
        const double Mix=Switch&&Alpha>.02f?.31:1.;
        FVector Position(Raw.translation[0],Raw.translation[1],Raw.translation[2]);
        Hips=FMath::Lerp(Hips,Position,Mix);
        for(int I=0;I<Sand::Performance::Joints;++I){
            const auto& R=Raw.rotation[I];
            FQuat Target(R[0],R[1],R[2],R[3]);
            if(BlendRun&&Sand::PerformanceCue::upperJoint(I+1)){
                const auto& S=Run.rotation[I];
                Target=FQuat::Slerp(Target,FQuat(S[0],S[1],S[2],S[3]),double(Cue.running));
            }
            const double Follow=Carry?FMath::Min(Mix,double(Cue.follow(I+1,Dt))):Mix;
            Q[I]=Follow>=1?Target:FQuat::Slerp(Q[I],Target,Follow);
        }
        Active=Cue;
        Alpha=FMath::FInterpConstantTo(Alpha,Cue.weight,Dt,Cue.move()?6.5f:11.f);
    }
    float Recovery()const{return Active.recovery()?Alpha:0;}
    void Apply(FCompactPose& Pose)const{
        if(Alpha<=.0001f||Pose.GetNumBones()!=65)return;
        for(int Id=1;Id<=Sand::Performance::Joints;++Id){
            const float Amount=Active.influence(Id,Alpha);
            auto& Joint=Pose[FCompactPoseBoneIndex(Id)];
            Joint.SetRotation(FQuat::Slerp(Joint.GetRotation(),Q[Id-1],double(Amount)));
            if(Id==1)Joint.SetTranslation(FMath::Lerp(Joint.GetTranslation(),Hips,double(Amount)));
        }
    }
};
