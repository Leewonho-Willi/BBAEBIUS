// Included in FArenaRuntime. The field director takes the next frame after Centre.
void StoryView(FVector& Eye,FVector& Aim,float& Lens,FPostProcessSettings& Post){
    using Scene=Sand::StoryEntrance;
    using Shot=Scene::Shot;
    const float T=Arrival.age();
    const FVector O=FContractSet::Origin(),A=WorldPoint(Duel.a.p),B=WorldPoint(Duel.b.p);
    Lens=42;
    switch(Arrival.shot){
    case Shot::King:{
        const float U=Scene::ease(T/Scene::Answer);
        Eye=O+FVector(-127+42*U,-65+29*U,157+2*U);
        Aim=O+FVector(30+20*U,0,144+8*U);
        Lens=46-6*U;
        break;
    }
    case Shot::Oath:{
        const float U=Scene::ease((T-Scene::Answer)/(Scene::Sign-Scene::Answer));
        Eye=O+FVector(66-11*U,-63+16*U,159+3*U);
        Aim=A+FVector(7,-3,157-3*U);
        Lens=46;
        break;
    }
    case Shot::Seal:{
        const float U=Scene::ease((T-Scene::Sign)/(Scene::Chamber-Scene::Sign));
        Eye=O+FVector(-19+11*U,-54,151-7*U);
        Aim=O+FVector(1,-2,98);
        Lens=43;
        break;
    }
    case Shot::Prepare:{
        float U=Scene::ease((T-Scene::Chamber)/(Scene::Call-Scene::Chamber));
        Eye=A+FVector(193+39*U,73-106*U,137+19*U);
        Aim=A+FVector(11,1,147+5*U);
        Lens=46+3*U;
        break;
    }
    case Shot::Horn:case Shot::Through:{
        const float U=Scene::ease((T-Scene::Call)/(Scene::Opponent-Scene::Call));
        Eye=A+FVector(-218+66*U,-71+32*U,130+40*U);
        Aim=A+FVector(279,14,151-26*U);
        Lens=71-9*U;
        break;
    }
    case Shot::Rival:case Shot::Minwoo:{
        bool RivalShot=Arrival.shot==Shot::Rival;
        const float U=Scene::ease((T-(RivalShot?Scene::Opponent:Scene::Hero))/2.84f);
        const float D=RivalShot?-1.f:1.f;
        FVector P=RivalShot?B:A;
        Eye=P+FVector(D*(316-60*U),-136+63*U,109+34*U);
        Aim=P+FVector(7,43,124+9*U);
        Lens=53-3*U;
        break;
    }
    case Shot::Centre:{
        const double U=Scene::ease(float(Arrival.walkIn.state().cameraPhase));
        Eye=A+FVector(-444+196*U,-520+567*U,326-157*U);
        Aim=A+FVector(801-334*U,0,118+10*U);
        Lens=65+6*U;
        break;
    }
    default:return;
    }
    if(Arrival.court())Post.AutoExposureBias=Arrival.shot==Shot::Seal?-1.06f:-.68f;
    Director.Fresh=true;
    Post.DepthOfFieldFocalDistance=(Aim-Eye).Length();
    Post.DepthOfFieldFstop=Arrival.court()?5.f:Arrival.corridor()?5.f:6.f;
    Post.VignetteIntensity=Arrival.court()?.47f:.31f;
}
