// Included in DrawHUD. Trade choices live on the real, moving tray.
if(R.InArmory()){
    auto& Visit=R.Visit;
    Visit.openCatalog(G);
    Visit.enterRoom(G);
    using State=Sand::Shop::Visit;
    if(Visit.resting()){
        // Keep the controls legible over the eyelid fade, not behind it.
        DrawRect(C(0,0,0,Visit.fade()),0,0,W,H);
        if(Visit.stage==State::Recline)
            Text(TEXT("S   일어나기 (취소)       ENTER   아침으로 건너뛰기"),720,743,16,Paper);
        else if(Visit.stage==State::Night||Visit.stage==State::Dawn)
            Text(TEXT("ENTER   아침으로 건너뛰기"),720,743,16,Paper);
        return;
    }
    const auto& Wallet=G.purse;
    const int Item=Visit.display;
    auto Shade=[&](float Top,float Height,float Alpha){
        for(int I=0;I<32;++I){
            float T=(I+.5f)/32;
            DrawRect(C(.002f,.001f,.001f,T*T*Alpha),0,Top+I*Height/32.f,W,Height/32.f+1.f);
        }
    };
    Shade(H*.68f,H*.32f,.92f);
    const float CoinX=1440.f-50;
    FString Cash=FString::Printf(TEXT("%d 금화"),Wallet.gold);
    Text(Cash,CoinX-68,60,20,Gold);
    if(Visit.age<3.8f&&!Visit.seen){
        const float T=1-Sand::Shop::Visit::ease((Visit.age-2.8f)/1.f);
        Text(FString::Printf(TEXT("승리 보상   +%d"),Wallet.earned),CoinX-68,96,14,C(.97f,.84f,.59f,T));
    }
    if(Visit.stage==State::Explore||Visit.stage==State::Depart){
        if(Visit.needsBed()){
            if(Visit.atBed())Text(TEXT("E    침대에 눕기"),720,713,20,Paper);
            else{
                const Sand::V ToBed=Sand::V{-3.05f,1.06f,0}-Visit.position;
                const auto Facing=Sand::dir(Visit.yaw);
                const float Across=Sand::dot(ToBed,Facing.right());
                if(Visit.atDoor()&&Visit.denial>0)
                    Text(TEXT("출정 전에 침대에서 쉬어야 합니다."),720,675,17,Paper);
                Text(Sand::dot(ToBed.unit(),Facing)>.9f?TEXT("침대에서 휴식"):
                    Across>0?TEXT("침대에서 휴식    ›"):TEXT("‹    침대에서 휴식"),720,718,18,Gold);
            }
        }else if(Visit.atDoor())Text(Visit.rested?TEXT("E    출정"):TEXT("E    경기장으로"),720,713,20,Paper);
        else if(Visit.atCounter()&&!Visit.sold)Text(TEXT("E    말 걸기"),720,713,20,Paper);
        else if(!Visit.seen&&Visit.age<5.75f)
            Text(TEXT("검투사, 이리 와 봐.  쓸 만한 게 좀 있어."),720,710,21,Paper);
        else if(Visit.sold||Visit.seen||Visit.age>7){
            const Sand::V ToDoor=Sand::V{-2.6f,2.55f,0}-Visit.position;
            const auto Ahead=Sand::dir(Visit.yaw);
            const float Side=Sand::dot(ToDoor,Ahead.right());
            const bool Centered=Sand::dot(ToDoor.unit(),Ahead)>.90f;
            Text(Centered?TEXT("경기장으로 가는 문"):Side>0?TEXT("경기장으로 가는 문    ›"):TEXT("‹    경기장으로 가는 문"),720,718,17,Gold);
        }
    }else if(Visit.stage==State::Handover||(Visit.stage==State::Withdraw&&Visit.sold)){
        Text(Item==0?TEXT("자, 받아.  날은 방금 갈아 뒀어."):
            Item==1?TEXT("손잡이는 꽉 쥐어.  꽤 묵직할 거야."):
            Item==4?TEXT("테두리 쪽으로 받아내게."):
            Item==5?TEXT("창끝이 땅에 닿지 않게 조심해."):TEXT("자네 몸에 맞춰 끈을 조여 뒀어."),720,699,22,Paper);
    }else if(Visit.stage==State::Approach){
        Text(TEXT("뭘 찾나?"),720,700,22,Paper);
    }else if(Visit.stage==State::Inspect||Visit.stage==State::Exchange){
        using Stock=Sand::Armorer;
        if(!Stock::item(Item))return;
        const TCHAR* Goods[Stock::Count]={TEXT("글라디우스"),TEXT("군용 철퇴"),TEXT("흉갑"),
            TEXT(""),TEXT("장방패"),TEXT("장창")};
        const TCHAR* Pitch[Stock::Count]={TEXT("베고 찌르기엔 이게 제격이지."),TEXT("방패 너머까지 충격이 전해질 걸세."),
            TEXT("가슴을 지키려면 이걸 걸치게."),TEXT(""),TEXT("검을 들면 막기가 편해지고, 어느 무기든 방어력이 오르지."),
            TEXT("한 걸음 밖에서 먼저 찌르게. 실물은 견본보다 길어.")};
        const int Tier=Wallet.tier(Item);
        const bool Worn=Tier&&(!Stock::primary(Item)||Wallet.weapon==Item);
        const bool Limit=State::atLimit(Wallet,Item);
        const TCHAR* Action=!Tier?TEXT("E   구매"):Worn?TEXT("장착 중"):TEXT("E   무료 장착");
        if(Visit.denial>0&&!Limit&&Wallet.gold<Wallet.price(Item))
            Text(FString::Printf(TEXT("그 돈으론 안 돼.  금화 %d개가 더 있어야 해."),Wallet.price(Item)-Wallet.gold),720,681,21,Paper);
        else Text(Pitch[Item],720,681,19,Paper);
        const TCHAR* Page=Item>=Stock::Shield?TEXT("2 / 2"):TEXT("1 / 2");
        if(Limit)Text(FString::Printf(TEXT("%s     ·     %s     %d단계 (최대)"),Page,Goods[Item],Tier),720,630,18,Gold);
        else Text(FString::Printf(TEXT("%s     ·     %s     ·     %d단계     ·     %s %d 금화"),
            Page,Goods[Item],Tier?Tier:1,Tier?TEXT("강화"):TEXT("구매"),Wallet.price(Item)),720,630,18,Gold);
        if(Visit.stage==State::Inspect)
            Text(FString::Printf(TEXT("Q   진열대 전환      A  ‹  물건  ›  D      %s%s      S   물러서기"),
                Action,Tier&&!Limit?TEXT("      왼쪽 Shift + E   강화"):TEXT("")),720,749,15,Ash);
    }
    if(Visit.fade()>0)DrawRect(C(0,0,0,Visit.fade()),0,0,W,H);
    return;
}
