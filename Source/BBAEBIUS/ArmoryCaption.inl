// Included in DrawHUD. Trade choices live on the real, moving tray.
if(R.InArmory()){
    const auto& Visit=R.Visit;
    using State=Sand::Shop::Visit;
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
        if(Visit.atDoor())Text(TEXT("E    경기장으로"),720,713,20,Paper);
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
            Item==1?TEXT("손잡이는 꽉 쥐어.  꽤 묵직할 거야."):TEXT("자네 몸에 맞춰 끈을 조여 뒀어."),720,699,22,Paper);
    }else if(Visit.stage==State::Approach){
        Text(TEXT("뭘 찾나?"),720,700,22,Paper);
    }else if(Visit.stage==State::Inspect||Visit.stage==State::Exchange){
        const TCHAR* Goods[]={TEXT("글라디우스"),TEXT("군용 철퇴"),TEXT("흉갑")};
        if(Visit.denial>0){
            Text(FString::Printf(TEXT("그 돈으론 안 돼.  금화 %d개가 더 있어야 해."),Wallet.price(Item)-Wallet.gold),720,681,21,Paper);
        }else{
            const TCHAR* Pitch=Item==0?TEXT("베고 찌르기엔 이게 제격이지."):Item==1?
                TEXT("방패 너머까지 충격이 전해질 걸세."):TEXT("가슴을 지키려면 이걸 걸치게.");
            Text(Pitch,720,681,21,Paper);
        }
        Text(FString::Printf(TEXT("%s     ·     %d 금화"),Goods[Item],Wallet.price(Item)),720,630,18,Gold);
        if(Visit.stage==State::Inspect)
            Text(TEXT("A  ‹     다른 물건     ›  D            E   구매            S   물러서기"),720,749,15,Ash);
    }
    if(Visit.fade()>0)DrawRect(C(0,0,0,Visit.fade()),0,0,W,H);
    return;
}
