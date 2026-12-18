// The two parchment layouts and heraldic marks share one padded sRGB texture.
namespace Illumination
{
struct Stamp { int32 X,Y,W,H; };
#include "Pigments.inl"

// ArenaMode owns the single HUD pass and the existing cinematic and fight UI.
static void DrawMenu(AArenaHUD& HUD,UCanvas* Canvas,UTexture2D* Pigments,UFont* BookCanvasFont,FArenaRuntime& R)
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
    const C Ink=RGB(0x321e14),Brown=RGB(0x573622),Rubric=RGB(0x882318);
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
    if(R.Title&&!R.Help&&!R.Confirm){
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
#if ARENA_DLSS
        if(R.Clock<3.f)Lit(TEXT("NVIDIA RTX™    ·    NVIDIA DLSS Super Resolution"),1382,760,12,
            Smoke.CopyWithNewOpacity(FMath::Clamp((3.f-R.Clock)*1.5f,0.f,1.f)),500,1);
#endif
        if(R.Story.stage==Stage::LeaveTitle)HUD.DrawRect(C(0,0,0,R.Story.darkness()),0,0,W,H);
    }
    if(R.Paused||R.Help||R.Confirm){
        using View=FArenaPanel::View;
        using Task=FArenaPanel::Task;
        auto& Panel=R.Panel;
        const auto Page=Panel.Current(R.Paused,R.Help,R.Confirm);
        Panel.Begin(Page);
        const C Brass=RGB(0xd5ad6d),Milk=RGB(0xfff3dc),Dim=RGB(0xc9bcaa);
        // Hold the shot on the right. Fade in physical pixels so a wide or
        // narrow viewport never exposes the end of the menu background.
        const bool Full=Page==View::Guide;
        HUD.DrawRect(RGB(0x090709,Full?.82f:.27f),0,0,W,H);
        const float ShadedWidth=Page==View::Options?674.f:Page==View::Leaving?520.f:353.f;
        const float Reach=FMath::Min(W,X0+(ShadedWidth+508.f)*S);
        for(int I=0;I<152;++I){
            const float L=floorf(Reach*I/152.f),End=floorf(Reach*(I+1)/152.f);
            const float U=FMath::Clamp(((L-X0)/S-ShadedWidth+150.f)/658.f,0.f,1.f);
            const float A=(Full?.36f:.94f)*(1.f-U*U*(3.f-2.f*U));
            HUD.DrawRect(RGB(0x100e0d,A),L,0,End-L,H);
        }
        Wash(true,138+Y0/S,.55f);Wash(false,165+Y0/S,.71f);
        auto Rule=[&](float X,float Y,float Width,float Alpha=.48f){
            Rect(X,Y,Width,FMath::Max(.9f,1.f/S),Brass.CopyWithNewOpacity(Alpha));
        };
        auto Arrow=[&](float X,float Y,float D,C Col){
            for(float K:{-1.f,1.f})
                HUD.DrawLine(X0+(X-D*5.f)*S,Y0+(Y+K*6.f)*S,X0+(X+D*1.f)*S,Y0+Y*S,Col,1.4f*S);
        };
        auto ChoiceMark=[&](float X,float Y){
            if(Painted)Paint(Art::Pin,X-10,Y-10,20,20);
            else {Arrow(X-5,Y,-1,Gold);Arrow(X+5,Y,1,Gold);}
        };
        auto Head=[&](const FString& Small,const FString& Big,float X,float Y,float Width){
            Rule(X,Y,32,.88f);
            Lit(Small,X+48,Y,14,Brass,Width-48,-1);
            Lit(Big,X-2,Y+61,38,Milk,Width,-1);
            Rule(X,Y+114,Width);
        };
        auto Choice=[&](Task Id,const TCHAR* Label,float X,float Y,float Width,float Font=20.f){
            const bool Focus=Panel.Add(Id,{X+Width*.5f,Y,Width,54.f});
            if(Focus){
                for(int I=0;I<96;++I){
                    const float A=1.f-I/96.f;
                    const float L=roundf(X0+(X+I*Width/96.f)*S);
                    const float End=roundf(X0+(X+(I+1)*Width/96.f)*S);
                    HUD.DrawRect(RGB(0x843624,.52f*A*A),L,Y0+(Y-24)*S,End-L,48*S);
                }
                Rect(X,Y-24,2,48,Brass);
                ChoiceMark(X+27,Y);
            }
            Lit(Label,X+51,Y,Font,Focus?Gold:Dim,Width-56,-1);
        };
        if(Page==View::Root){
            const FString Context=R.Arrival.active()?(R.Arrival.court()?TEXT("서 막    ·    왕과의 계약"):TEXT("서 막    ·    콜로세움")):
                R.InArmory()?TEXT("대 장 간"):
                G.series==Sand::Series::Story?FString::Printf(TEXT("스 토 리    ·    %d – %d"),G.card.stage,G.card.bout):
                FString::Printf(TEXT("%s    ·    %d전"),G.series==Sand::Series::Infinite?TEXT("무 한"):TEXT("고 전"),G.level);
            Head(Context,TEXT("일시 정지"),115,155,354);
            Choice(Task::Resume,TEXT("계속하기"),115,332,350);
            Choice(Task::Options,TEXT("환경 설정"),115,402,350);
            Choice(Task::Guide,TEXT("조작법"),115,472,350);
            Rule(115,530,304,.29f);
            Choice(Task::Leave,TEXT("첫 화면으로"),115,586,350,18);
            Lit(TEXT("Esc    계속하기"),116,722,13,Dim,290,-1);
        }else if(Page==View::Options){
            Head(TEXT("일 시 정 지"),TEXT("환경 설정"),110,88,548);
            auto Option=[&](Task Id,const TCHAR* Label,const FString& Value,float Y){
                const bool Hot=Panel.Add(Id,{384.f,Y,548.f,49.f},432.f);
                if(Hot){
                    Rect(110,Y-23,548,46,RGB(0x643523,.47f));
                    Rect(110,Y-23,2,46,Brass);
                }
                Lit(Label,132,Y,16,Hot?Gold:Dim,194,-1);
                const C Col=Hot?Gold:Milk;
                Arrow(403,Y,-1,Hot?Gold:Brass);
                Lit(Value,520,Y,16,Col,199);
                Arrow(637,Y,1,Hot?Gold:Brass);
            };
            const int Cap=FArenaGraphics::Caps[R.Graphics.CapIndex];
            const TCHAR* Methods[]={TEXT("TSR"),TEXT("DLAA"),TEXT("DLSS 품질"),TEXT("DLSS 균형"),TEXT("TSR 원본")};
            const TCHAR* Method=Methods[R.Graphics.Requested];
            Option(Task::Quality,TEXT("그래픽 품질"),FArenaGraphics::Name(R.Graphics.Preset),241);
            Option(Task::Scale,TEXT("업스케일링"),Method,295);
            Option(Task::Cap,TEXT("프레임 제한"),Cap?FString::Printf(TEXT("%d FPS"),Cap):FString(TEXT("제한 없음")),349);
            Option(Task::Metrics,TEXT("성능 정보"),R.ShowDebug?TEXT("표시"):TEXT("숨김"),403);
            Rule(110,440,548,.28f);
            Option(Task::Audio,TEXT("게임 소리"),R.Muted?TEXT("끔"):TEXT("켬"),477);
            Option(Task::Aim,TEXT("마우스 감도"),FString::Printf(TEXT("%d   /   6"),R.Sens),531);
            Option(Task::Sky,TEXT("날씨"),WeatherText,585);
            Rule(110,623,548);
            Lit(FString::Printf(TEXT("%d × %d     ·     %s   %.1f%%"),R.Graphics.Size.X,R.Graphics.Size.Y,*R.Video.Label,R.Video.Percent),
                113,655,14,Brass,545,-1);
            Choice(Task::Return,TEXT("돌아가기"),110,721,232,16);
            Lit(TEXT("Esc    뒤로"),658,721,13,Dim,214,1);
        }else if(Page==View::Leaving){
            Head(R.Title?TEXT("B B A E B I U S"):TEXT("일 시 정 지"),R.Title?TEXT("게임을 종료할까요?"):TEXT("첫 화면으로 돌아갈까요?"),116,203,538);
            if(!R.Title)Lit(TEXT("이번 도전의 금화와 장비를 잃습니다."),116,362,17,Dim,535,-1);
            Choice(Task::Return,TEXT("취소"),116,432,350);
            Choice(Task::Accept,R.Title?TEXT("게임 종료"):TEXT("도전 종료"),116,503,350);
        }else{
            Head(TEXT("콜 로 세 움"),TEXT("조작법"),126,87,1170);
            auto Row=[&](float X,int I,const TCHAR* Key,const TCHAR* Label){
                const float Y=252+I*51;
                Lit(Key,X,Y,15,Gold,192,-1);
                Lit(Label,X+212,Y,16,Milk,305,-1);
            };
            const float A=128,B=753;
            Row(A,0,TEXT("W A S D"),TEXT("이동"));
            Row(A,1,TEXT("마우스  /  휠"),TEXT("시점 회전  /  거리 조절"));
            Row(A,2,TEXT("V  /  Alt"),TEXT("시점 전환  /  둘러보기"));
            Row(A,3,TEXT("휠 클릭  /  Q"),TEXT("상대 주시  /  공격 부위"));
            Row(A,4,TEXT("Shift  /  Ctrl"),TEXT("회피  /  걷기"));
            Row(A,5,TEXT("H  /  G"),TEXT("승하마  /  단체전 상대 전환"));
            Row(A,6,TEXT("Tab"),TEXT("전투 정보"));
            Row(B,0,TEXT("좌클릭  /  J"),G.purse.mace?TEXT("휘두르기"):TEXT("베기"));
            Row(B,1,TEXT("우클릭  /  K"),G.purse.mace?TEXT("강타"):TEXT("찌르기"));
            Row(B,2,TEXT("공격 길게 누르기"),TEXT("힘 모으기"));
            Row(B,3,TEXT("F  /  Space"),TEXT("방어  ·  타격 직전 받아치기"));
            Row(B,4,TEXT("E"),TEXT("방패 밀기  /  상점 상호작용"));
            Row(B,5,TEXT("F3  /  F5"),TEXT("성능 정보  /  업스케일링"));
            Row(B,6,TEXT("Esc  /  P"),TEXT("일시 정지"));
            Rule(126,605,1170);
            Choice(Task::Return,TEXT("돌아가기"),126,666,285,17);
            Lit(TEXT("War Horse  /  vinish.dev  ·  CC BY 4.0  ·  Adapted coat, mane and riding"),1295,705,12,Dim,805,1);
#if ARENA_DLSS
            Lit(TEXT("NVIDIA RTX™    ·    NVIDIA DLSS Super Resolution"),1295,735,12,Dim,805,1);
#endif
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
