// Development-only keys, observations and captures for the ordinary visit.
// Seed a defeated opponent; settlement, walking, payment, return and gear
// all run on the live client path. -ArenaShopFilm records the first 13 s.
bool ShopTest=FParse::Param(FCommandLine::Get(),TEXT("ArenaShopTest"));
bool ShopFilm=FParse::Param(FCommandLine::Get(),TEXT("ArenaShopFilm"));
int ShopFrame=0,ShopFailures=0,ShopShots=0,ShopMovieFrames=0,ShopFights=0,ShopSaved=0;
bool ShopDone=false;
float ShopTurn=0;
FString ShopPending;
FDateTime ShopStamp;
void ShopRequire(bool Pass,const TCHAR* What){
    if(!Pass)++ShopFailures;
    UE_LOG(LogTemp,Display,TEXT("SHOP_CHECK %s pass=%d level=%d frame=%d gold=%d"),
        What,int(Pass),Duel.level,ShopFrame,Duel.purse.gold);
}
void ShopShot(const TCHAR* Name){
    if(ShopFilm)return;
    FString Folder=FPaths::ProjectSavedDir()/TEXT("Armory");
    auto& IO=IFileManager::Get();
    IO.MakeDirectory(*Folder,true);
    if(!ShopPending.IsEmpty())ShopRequire(false,TEXT("capture_overlap"));
    ShopPending=Folder/FString::Printf(TEXT("%02d_%s.png"),++ShopShots,Name);
    ShopStamp=IO.GetTimeStamp(*ShopPending);
    FScreenshotRequest::RequestScreenshot(ShopPending,false,false);
}
int ShopKeys(){
    using namespace Sand;
    ++CheckFrame;
    ShopTurn=0;
    if(ShopDone)return 0;
    if(CheckFrame==1){
        Duel.series=Series::Story;Duel.field=Duel.playerView=true;
        Duel.requestEntry=false;Duel.restart();
        Duel.climate.forced=Climate::Clear;
    }
    if(CheckFrame<46)return 0;
    Title=false;Entrance=0;Intro=0;
    auto& G=Duel;
    G.think=5;
    if(G.phase==Fight){
        ++ShopFights;ShopFrame=0;
        if(ShopFights==32&&G.level<3)G.b.hp=0;
        return 0;
    }
    ShopFights=0;
    if(!InArmory())return 0;
    const int N=++ShopFrame;
    if(N==15)return ContinueRun|Light|One;
    if(N>=54&&N<112)return Sand::Forward;
    if(N>=117&&N<=173)return Shove; // A held interaction must not purchase.
    if(G.level==1){
        if(N==198)return Right;
        if(N==256)return Light;
        if(N==310)return Left;
        if(N>=375&&N<434)return Shove;
    }else{
        if(N==198)return Three;
        if(N==273)return Heavy;
    }
    const int T=N-(G.level==1?536:341);
    if(T>=0&&T<30)return Back;
    if(T>=30&&T<62)ShopTurn=Tau/(4*32);
    if(T>=64&&T<123)return Sand::Forward;
    if(T==148)return Shove;
    return 0;
}
void ShopObserve(){
    using V=Sand::Shop::Visit;
    if(ShopDone)return;
    if(!ShopPending.IsEmpty()){
        auto& IO=IFileManager::Get();
        if(IO.FileSize(*ShopPending)>1024&&IO.GetTimeStamp(*ShopPending)!=ShopStamp){
            ++ShopSaved;ShopPending.Empty();
        }
    }
    if(ShopFilm&&CheckFrame%2==0&&CheckFrame<=840){
        FString Folder=FPaths::ProjectSavedDir()/TEXT("ShopFilm");
        if(!ShopMovieFrames)IFileManager::Get().MakeDirectory(*Folder,true);
        FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("%04d.png"),ShopMovieFrames++),false,false);
    }
    auto Finish=[&](){
        ShopDone=true;
        if(!ShopFilm)ShopRequire(ShopShots==13&&ShopSaved==ShopShots,TEXT("fresh_screenshots"));
        UE_LOG(LogTemp,Display,TEXT("ARENA_SHOP_END failures=%d shots=%d files=%d movie=%d frames=%d"),
            ShopFailures,ShopShots,ShopSaved,ShopMovieFrames,CheckFrame);
        FPlatformMisc::RequestExitWithStatus(false,ShopFailures?1:0);
    };
    if(CheckFrame>1750){ShopRequire(false,TEXT("timeout"));Finish();return;}
    if(CheckFrame==37)ShopShot(TEXT("Title"));
    const auto& G=Duel;
    const auto& P=G.purse;
    if(G.phase==Sand::Fight){
        if(ShopFights==21&&G.level==2){
            ShopRequire(!Store.Room&&P.gold==15&&G.upgrades[0]==1&&G.a.power>1.18f&&
                !G.a.weapon&&Hero.Sword&&Hero.Sword->IsVisible(),TEXT("second_bout"));
            ShopShot(TEXT("Equipped"));
        }else if(ShopFights==26&&G.level==3){
            ShopRequire(!Store.Room&&P.gold==123&&G.upgrades[0]==1&&!G.upgrades[1],TEXT("no_purchase"));
            Finish();
        }
        return;
    }
    if(!InArmory())return;
    const int N=ShopFrame;
    if(N==49){
        ShopRequire(P.gold==(G.level==1?100:123)&&!Visit.seen&&Store.Room&&Store.Tray&&
            !Store.Tray->IsVisible(),TEXT("distance_guard"));
        if(G.level==1)ShopShot(TEXT("Room"));
    }
    if(N==114&&G.level==1)ShopShot(TEXT("Counter"));
    if(N==183){
        ShopRequire(Visit.stage==V::Inspect&&Visit.display==0&&!Visit.sold&&Store.Hands&&
            Store.Hands->IsVisible()&&Store.Goods[0]->IsVisible(),TEXT("interact"));
        if(G.level==1)ShopShot(TEXT("Gladius"));
    }
    if(N==248){
        const int Item=G.level==1?1:2;
        ShopRequire(Visit.stage==V::Inspect&&Visit.display==Item&&Store.Goods[Item]->IsVisible()&&
            !Store.Goods[0]->IsVisible(),TEXT("browse"));
        ShopShot(G.level==1?TEXT("Mace"):TEXT("Cuirass"));
    }
    if(G.level==1){
        if(N==284){
            ShopRequire(P.gold==100&&Visit.denial>0&&!P.boughtBout&&!P.mace,TEXT("insufficient"));
            ShopShot(TEXT("Declined"));
        }
        if(N==427){
            ShopRequire(Visit.sold&&P.gold==15&&G.upgrades[0]==1&&Visit.push>.97f&&Visit.stage==V::Handover,TEXT("paid"));
            ShopShot(TEXT("Take"));
        }
        if(N==531){
            ShopRequire(Visit.stage==V::Explore&&!Store.Hands->IsVisible()&&P.gold==15,TEXT("withdraw"));
            ShopShot(TEXT("Withdraw"));
        }
        if(N==615)ShopShot(TEXT("Turn"));
        if(N==674){
            ShopRequire(Visit.atDoor(),TEXT("door"));
            ShopShot(TEXT("Door"));
        }
    }else if(N==333){
        ShopRequire(Visit.stage==V::Explore&&!Visit.sold&&P.gold==123,TEXT("cancel"));
        ShopShot(TEXT("Leave"));
    }
}
