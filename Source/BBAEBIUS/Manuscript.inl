// The two parchment layouts and heraldic marks share one padded sRGB texture.
namespace Illumination
{
struct Stamp { int32 X,Y,W,H; };
#include "Pigments.inl"

// ArenaMode owns the single HUD pass and the existing cinematic and fight UI.
static void DrawMenu(AArenaHUD& HUD,UCanvas* Canvas,UTexture2D* Pigments,UFont* BookCanvasFont,const FArenaRuntime& R)
{
    const auto& G=R.Duel;
    const float W=Canvas->SizeX,H=Canvas->SizeY,S=FMath::Min(W/1440.f,H/810.f);
    if(S<=0)return;
    const float X0=(W-1440*S)*.5f,Y0=(H-810*S)*.5f;
    using C=FLinearColor;
    using Stage=Sand::Prologue::Stage;
    namespace Art=Illumination;
    using Link=Folio::Link;
    auto RGB=[](int32 Hex,float Alpha=1.f){
        return C::FromSRGBColor(FColor((Hex>>16)&255,(Hex>>8)&255,Hex&255)).CopyWithNewOpacity(Alpha);
    };
    const C Ink=RGB(0x321e14),Brown=RGB(0x573622),Rubric=RGB(0x882318),Azure=RGB(0x223d55);
    const C Ivory=RGB(0xffefd0),Gold=RGB(0xf7d38e),Soft=RGB(0xe0cfaf),Gilt=RGB(0xc08b39);
    const C Dark=RGB(0x110d0a,.85f);
    const bool Painted=Pigments&&Pigments->GetResource();
    const float AW=Painted?float(Pigments->GetSizeX()):1.f,AH=Painted?float(Pigments->GetSizeY()):1.f;
    auto Rect=[&](float X,float Y,float DX,float DY,C Col){
        HUD.DrawRect(Col,X0+X*S,Y0+Y*S,DX*S,DY*S);
    };
    // Negative dimensions mirror heraldry and the opposing gauges.
    auto Paint=[&](const Art::Stamp& A,float X,float Y,float DX,float DY,C Tint=C::White){
        if(!Painted||DX==0||DY==0)return;
        float U=A.X,V=A.Y,DU=A.W,DV=A.H;
        if(DX<0){X+=DX;DX=-DX;U+=DU;DU=-DU;}
        if(DY<0){Y+=DY;DY=-DY;V+=DV;DV=-DV;}
        HUD.DrawTexture(Pigments,X0+X*S,Y0+Y*S,DX*S,DY*S,U/AW,V/AH,DU/AW,DV/AH,Tint,BLEND_Translucent);
    };
    auto Print=[&](const FString& Label,float X,float Y,float Size,C Col,bool Shadow,float Limit=0.f,int Align=0){
        FSlateFontInfo Font=R.BookFace?FSlateFontInfo(R.BookFace,Size*S):UEngine::GetLargeFont()->GetLegacySlateFontInfo();
        Font.Size=FMath::Max(8.f,Size*S);
        float PX=X0+X*S;
        if((Limit>0||Align==1)&&FSlateApplication::IsInitialized()){
            auto Metrics=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
            float Extent=Metrics->Measure(Label,Font).X;
            if(Limit>0&&Extent>Limit*S){
                Font.Size=FMath::Max(8.f,Font.Size*Limit*S/Extent);
                if(Align==1)Extent=Metrics->Measure(Label,Font).X;
            }
            if(Align==1)PX-=Extent;
        }
        FCanvasTextItem Item(FVector2D(roundf(PX),roundf(Y0+Y*S)),FText::FromString(Label),Font,Col);
        // UE 5.9 checks UFont even with an explicit Slate composite font.
        Item.Font=R.BookFace?BookCanvasFont:UEngine::GetLargeFont();
        Item.bCentreX=Align==0;
        Item.bCentreY=true;
        if(Shadow)Item.EnableShadow(C(0,0,0,.94f),FVector2D(1,FMath::Max(1.f,S*1.45f)));
        Canvas->DrawItem(Item);
    };
    auto Inscribe=[&](const FString& T,float X,float Y,float Size,C Col,float Limit=0.f,int Align=0){
        Print(T,X,Y,Size,Col,false,Limit,Align);
    };
    auto Lit=[&](const FString& T,float X,float Y,float Size,C Col,float Limit=0.f,int Align=0){
        Print(T,X,Y,Size,Col,true,Limit,Align);
    };
    auto Wash=[&](bool Top,float Depth,float Strength){
        Paint(Art::Sunset,-X0/S,Top?-Y0/S:(H-Y0)/S,W/S,Top?Depth:-Depth,C(1,1,1,Strength));
    };
    auto Ribbon=[&](const Art::Stamp& A,float X,float Y,float DX,float DY,bool Hot=false){
        if(!Painted){Rect(X-DX/2,Y-DY/2,DX,DY,Dark);return;}
        Paint(A,X-DX/2,Y-DY/2+3,DX,DY,C(0,0,0,.36f));
        Paint(A,X-DX/2,Y-DY/2,DX,DY,Hot?C(1.62f,1.42f,1.12f):C::White);
    };
    auto Button=[&](Folio::Area Area,Link Choice,const FString& Caption){
        const bool Selected=R.Hover==Choice;
        Ribbon(Art::Signal,Area.x,Area.y,Area.w,Area.h,Selected);
        Lit(Caption,Area.x,Area.y-2,15,Selected?C::White:Ivory,Area.w-44);
    };
    auto Sheet=[&](bool Small=false){
        HUD.DrawRect(C(.006f,.003f,.002f,.69f),0,0,W,H);
        const float DX=Small?736.f:988.f,DY=Small?316.f:640.f;
        if(!Painted)Rect(720-DX*.5f,405-DY*.5f,DX,DY,RGB(0xeed7a9));
        Paint(Small?Art::Brief:Art::Charter,720-DX*.5f,405-DY*.5f,DX,DY);
    };
    const TCHAR* WeatherText=G.climate.forced<0?TEXT("자동"):G.climate.sky==2?TEXT("눈"):G.climate.sky==1?TEXT("소나기"):TEXT("맑음");
    const TCHAR* SoundText=R.Muted?TEXT("소리 끔"):TEXT("소리 켬");
    if(R.Title){
        // A gradual shadow keeps the running portrait in frame on every aspect ratio.
        Wash(false,178+Y0/S,.72f);
        const float FadeEnd=FMath::Min(W,X0+964*S);
        for(int I=0;I<160;++I){
            const float L=FMath::FloorToFloat(FadeEnd*I/160.f);
            const float Next=FMath::FloorToFloat(FadeEnd*(I+1)/160.f);
            const float T=FMath::Clamp(((L-X0)/S-105)/858.f,0.f,1.f);
            HUD.DrawRect(C(.004f,.003f,.002f,.935f*(1.f-T*T*(3.f-2.f*T))),L,0,Next-L,H);
        }
        const C GoldLeaf=RGB(0xecca8e),Smoke=RGB(0xd3c7b1);
        const float Mid=340.f;
        auto Rule=[&](float Y,float Span,float CenterGap){
            for(int I=0;I<42;I++){
                const float A=(Span-CenterGap)/42.f;
                const float Opacity=.78f*(1-I/42.f);
                for(float D:{1.f,-1.f})Rect(Mid+(D>0?CenterGap+I*A:-CenterGap-(I+1)*A),Y,A+.1f,1.25f,GoldLeaf.CopyWithNewOpacity(Opacity));
            }
        };
        Rule(131,171,45);
        // Laurel relief, lit from above. No instructional overlays on the front cover.
        for(float D:{1.f,-1.f}){
            for(int I=0;I<12;I++){
                const float U=.06f+I*.163f;
                float X=Mid+D*32*sinf(U),Y=100+33*cosf(U);
                auto Stroke=[&](float DX,float DY,float Width,C Color){
                    HUD.DrawLine(X0+X*S,Y0+Y*S,X0+(X+D*DX)*S,Y0+(Y+DY)*S,Color,Width*S);
                };
                Stroke(6*cosf(U),-6*sinf(U),1.45f,GoldLeaf);
                Stroke(10*cosf(U)+5*sinf(U),-10*sinf(U)+5*cosf(U),3.1f,GoldLeaf);
                Stroke(8*cosf(U)-4*sinf(U),-8*sinf(U)-4*cosf(U),2.6f,Gilt);
            }
        }
        Paint(Art::Pin,329,95,22,22);
        Lit(TEXT("BBAEBIUS"),Mid,210,60,GoldLeaf,484);
        Lit(TEXT("배 민 우 의    콜 로 세 움"),Mid,278,18,Ivory,380);
        Rule(339,241,0);
        const int Selected=G.series==Sand::Series::Story?0:G.series==Sand::Series::Infinite?1:2;
        const TCHAR* Modes[]={TEXT("스토리 시작"),TEXT("무한 도전"),TEXT("고전 결투")};
        for(int I=0;I<3;++I){
            const auto& A=Folio::modes[I];
            const bool Hot=R.Hover==Folio::choices[I]||(R.Hover==Link::NoneHere&&I==Selected);
            if(Hot){
                Rule(A.y,176,103);
                Paint(Art::Pin,A.x-114,A.y-9,18,18);
                Paint(Art::Pin,A.x+96,A.y-9,18,18);
            }
            Lit(Modes[I],A.x,A.y-1,Hot?23:20,Hot?Gold:Smoke,192);
        }
        if(G.veteran)Lit(TEXT("상급"),Mid,378,14,GoldLeaf);
        Lit(TEXT("종료"),Folio::Exit.x,Folio::Exit.y,16,R.Hover==Link::Exit?Gold:Smoke);
        if(R.Story.stage==Stage::LeaveTitle)HUD.DrawRect(C(0,0,0,R.Story.darkness()),0,0,W,H);
    }
    if(R.Confirm){
        Sheet(true);
        Paint(Art::Bloom,701,301,38,38);
        Inscribe(R.Title?TEXT("게임을 종료할까요?"):TEXT("이번 도전을 끝내고 돌아갈까요?"),720,379,23,Ink,565);
        Button(Folio::Yes,Link::Resume,TEXT("Enter   확인"));
        Button(Folio::No,Link::Cancel,TEXT("Esc   취소"));
        return;
    }
    if(R.Paused||R.Help){
        Sheet();
        Inscribe(R.Help?TEXT("결투 조작법"):TEXT("일시정지"),720,171,27,Rubric);
        Paint(Art::Divider,500,199,440,22);
        auto Row=[&](const TCHAR* Key,const TCHAR* Tip,float X,float Y){
            Inscribe(Key,X,Y,14,Rubric,164,-1);
            Inscribe(Tip,X+178,Y,14,Ink,204,-1);
        };
        Rect(720,245,1.3f,207,Gilt);
        Paint(Art::Pin,710,229,21,21);
        Paint(Art::Pin,710,448,21,21);
        Row(TEXT("W A S D"),TEXT("이동  ·  W 로 입장"),319,254);
        Row(TEXT("마우스   /   V"),TEXT("시점 회전 / 전환"),319,300);
        Row(TEXT("휠 클릭   /   Q"),TEXT("상대 보기 / 공격 부위"),319,346);
        Row(TEXT("Shift   /   Ctrl"),TEXT("방향 회피 / 걷기"),319,392);
        Row(TEXT("H   /   G"),TEXT("승하마 / 단체전 상대 변경"),319,438);
        Row(TEXT("좌클릭  ·  J"),G.purse.mace?TEXT("휘두르기"):TEXT("베기"),760,254);
        Row(TEXT("우클릭  ·  K"),G.purse.mace?TEXT("강타"):TEXT("찌르기"),760,300);
        Row(TEXT("길게 누르기"),TEXT("힘 모으기"),760,346);
        Row(TEXT("F   /   Space"),TEXT("방어 · 직전 받아치기"),760,392);
        Row(TEXT("E"),TEXT("방패 밀기"),760,438);
        Inscribe(TEXT("체력"),499,489,14,Rubric);
        Paint(Art::Life,409,484,54,11);
        Inscribe(TEXT("가드"),731,489,14,Brown);
        Paint(Art::Guard,642,485,54,9);
        Inscribe(TEXT("호흡"),966,489,14,Azure);
        Paint(Art::Breath,876,485,54,9);
        Inscribe(FString::Printf(TEXT("M   %s        ‹  감도 %d  ›        F5   %s        F6   날씨 %s"),SoundText,R.Sens,*R.Video.Label,WeatherText),720,539,14,Ink,759);
        Inscribe(TEXT("휠  거리 조절    ·    Alt  둘러보기    ·    Tab  전투 정보    ·    F3  성능 정보    ·    P  일시정지"),720,572,12,Brown,776);
        if(R.Help){
            Button(Folio::Close,Link::Resume,TEXT("Enter   닫기"));
            Lit(TEXT("War Horse   /   vinish.dev   ·   CC BY 4.0   ·   Adapted coat, mane and riding"),720,756,12,Soft);
        }else{
            Button(Folio::Resume,Link::Resume,TEXT("Enter   계속하기"));
            Button(Folio::Home,Link::Home,TEXT("T   첫 화면"));
        }
        return;
    }
    if(!R.Title&&(G.phase==Sand::Champion||G.phase==Sand::Defeat)){
        const bool Champion=G.phase==Sand::Champion;
        const auto Ending=(Champion?G.b:G.a).trauma.ending;
        Sheet();
        Paint(Champion?Art::Eagle:Art::Sheaf,667,142,106,113);
        Paint(Art::Twig,454,191,180,49);
        Paint(Art::Twig,986,191,-180,49);
        Inscribe(Champion?TEXT("콜로세움의 챔피언"):TEXT("패배"),720,293,32,Rubric,702);
        Inscribe(Ending==Sand::Condition::Immediate?TEXT("치명타"):Ending==Sand::Condition::Delayed?
            TEXT("출혈로 쓰러짐"):TEXT("전투 불능"),720,338,17,Brown);
        Paint(Art::Divider,401,359,638,33);
        const auto Stat=[&](float X,const TCHAR* Label,const FString& Value){
            Inscribe(Label,X,415,15,Brown,158);
            Inscribe(Value,X,452,19,Ink,164);
        };
        Stat(449,TEXT("연승"),FString::FromInt(G.wins()));
        Stat(629,TEXT("전투 시간"),FString::Printf(TEXT("%02d분 %02d초"),int(G.elapsed)/60,int(G.elapsed)%60));
        Stat(811,TEXT("명중"),FString::FromInt(G.hits));
        Stat(991,TEXT("받아치기"),FString::FromInt(G.parries));
        for(float X : {539.f,720.f,901.f})Paint(Art::Pin,X-8,424,16,16);
        if(Champion){
            Inscribe(FString::Printf(TEXT("우승 상금  +%d 금화    ·    무한 도전으로 잔액과 장비를 이어갑니다"),G.purse.earned),
                     720,508,16,Rubric,720);
            Button(Folio::Endless,Link::Resume,TEXT("Enter    상점과 무한 도전"));
            Button(Folio::Restart,Link::Again,TEXT("R    새 도전"));
        }else{
            const TCHAR* Tip=G.a.breath<28&&!G.a.lung?
                TEXT("기력이 떨어지면 공격이 느려집니다. 거리를 벌리고 잠시 숨을 고르세요."):
                G.a.broken?TEXT("방어가 무너졌습니다. 큰 공격은 옆으로 피하고 반격하세요."):
                TEXT("상대가 무기를 휘두르기 직전에 F를 눌러 받아치세요.");
            Inscribe(Tip,720,508,16,Rubric,730);
            Button(Folio::NewGame,Link::Again,TEXT("R    처음부터 다시 도전"));
        }
        Inscribe(TEXT("새 도전을 시작하면 금화와 장비가 초기화됩니다"),720,633,14,Brown,677);
    }
}
} // namespace Illumination
