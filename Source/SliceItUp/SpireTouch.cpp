#include "Spire.h"
#include "SpirePaint.h"

// On-screen controls. They appear with the first touch and feed the same keys the keyboard uses.

namespace
{
    enum { FingerFree, FingerIdle, FingerStick, FingerKey };
}

TArray<FSpireButton> ASpireController::FightButtons(float Extra) const
{
    // Positions hug the thumbs: the right edge of the picture, plus some of the bar beside it on wide screens.
    // The attack sits where the thumb rests; the rest fan out around it, the most used the nearest.
    const float R=960+Extra;
    TArray<FSpireButton> B;
    B.Add({EKeys::J,FVector2f(R-158,462),50,TEXT("")});
    B.Add({EKeys::SpaceBar,FVector2f(R-52,440),44,TEXT("")});
    B.Add({EKeys::LeftShift,FVector2f(R-72,336),39,TEXT("")});
    B.Add({EKeys::E,FVector2f(R-172,350),36,TEXT("")});
    B.Add({EKeys::F,FVector2f(R-262,398),33,TEXT("")});
    B.Add({EKeys::K,FVector2f(R-272,484),34,TEXT("")});
    B.Add({EKeys::Q,FVector2f(R-48,240),35,TEXT("")});
    // Buttons grow out of the corner they sit in, and swap sides for left-handed players.
    for(FSpireButton& K:B)
    {
        K.At=FVector2f(R,540)+(K.At-FVector2f(R,540))*Options.ButtonSize;
        K.Radius*=Options.ButtonSize;
        if(Options.bLefty) K.At.X=960-K.At.X;
    }
    B.Add({EKeys::P,FVector2f(46-Extra,106),25,TEXT("")});
    // Last, so that the others keep their place while it comes and goes.
    if(SawForm==1)
    {
        FVector2f At=FVector2f(R,540)+FVector2f(-150,-270)*Options.ButtonSize;
        if(Options.bLefty) At.X=960-At.X;
        B.Add({EKeys::C,At,28*Options.ButtonSize,TEXT("")});
    }
    return B;
}
TArray<FSpireButton> ASpireController::TouchButtons(float Extra) const
{
    TArray<FSpireButton> B;
    // The settings read the finger themselves.
    if(SetTab>=0) return B;
    if(bPerks)
    {
        for(int32 I=0;I<SpirePerk::Count;I++) B.Add({PerkKeyOf(I),PerkAt(I),0,TEXT(""),FVector2f(68,45)});
        B.Add({EKeys::P,BackTop,0,TEXT(""),BackHalf});
        B.Add({EKeys::G,PerkGo,0,TEXT(""),PerkGoHalf});
        return B;
    }
    if(Phase==ESpirePhase::Run) return FightButtons(Extra);
    // Menus: generous invisible zones over what the menu draws.
    if(Phase==ESpirePhase::Pause)
    {
        const FKey Slots[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
        const FVector2f Half(170,27);
        if(Page==PauseMain) for(int32 I=0;I<PauseRows;I++) B.Add({Slots[I],PauseRow(I),0,TEXT(""),Half});
        if(Page==PauseHelp) B.Add({EKeys::P,FVector2f(480,478),0,TEXT(""),FVector2f(120,25)});
        if(Page==PauseLeave) for(int32 I=0;I<2;I++) B.Add({Slots[I],FVector2f(370.f+I*220,356),0,TEXT(""),FVector2f(102,29)});
        return B;
    }
    if(Phase==ESpirePhase::Choice)
    {
        const FKey Three[]={EKeys::One,EKeys::Two,EKeys::Three};
        for(int32 I=0;I<Cards.Num();I++) B.Add({Three[I],CardAt(I),0,TEXT(""),FVector2f(CardW*.5f,CardH*.5f)});
        B.Add({EKeys::R,FVector2f(300,478),0,TEXT(""),FVector2f(116,25)});
        B.Add({EKeys::G,FVector2f(660,478),0,TEXT(""),FVector2f(116,25)});
        if(bTouch&&Line>=0) B.Add({EKeys::Enter,FVector2f(480,478),0,TEXT(""),FVector2f(58,25)});
        return B;
    }
    const FKey Slots[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight};
    if(Phase==ESpirePhase::Trade)
    {
        for(int32 I=0;I<FMath::Min(7,Wares.Num());I++) B.Add({Slots[I],WareAt(I),0,TEXT(""),I<3?FVector2f(WareW*.5f,WareH*.5f):FVector2f(GoodW*.5f,GoodH*.5f)});
        B.Add({EKeys::F,FVector2f(830,492),0,TEXT(""),FVector2f(100,25)});
        if(bTouch) B.Add({EKeys::Enter,FVector2f(660,492),0,TEXT(""),FVector2f(54,25)});
        return B;
    }
    if(Phase==ESpirePhase::Fallen)
    {
        if(Ending>70) for(int32 I=0;I<3;I++) B.Add({Slots[I],FallenRow(I),0,TEXT(""),FVector2f(210,28)});
        return B;
    }
    if(bShop)
    {
        for(int32 I=0;I<ShopPages;I++) B.Add({ShopKey(I),ShopTab(I),0,TEXT(""),FVector2f(61,24)});
        if(ShopPage==ShopArms) { if(Hero()!=SpireHero::Fashion&&Hero()<SpireHero::Late) for(int32 I=0;I<ShopMany();I++) B.Add({TrailKey(I),ArmAt(I),0,TEXT(""),ArmHalf(I)}); }
        else if(ShopPage) for(int32 I=0;I<SpireTrailCount;I++) B.Add({TrailKey(I),TrailAt(I),0,TEXT(""),FVector2f(77,71)});
        else for(int32 I=0;I<SpireLooks(Hero());I++) B.Add({Slots[I],FVector2f(SkinX(I),262),0,TEXT(""),FVector2f(SkinHalf()+3,116)});
        B.Add({EKeys::E,BackTop,0,TEXT(""),BackHalf});
        if(ShopPage!=ShopBombs) B.Add({EKeys::A,FVector2f(330,466),0,TEXT(""),FVector2f(94,28)});
        if(ShopPage!=ShopBombs) B.Add({EKeys::D,FVector2f(530,466),0,TEXT(""),FVector2f(94,28)});
        B.Add({EKeys::Enter,PlayAt,0,TEXT(""),MenuHalf});
        return B;
    }
    if(Screen==FrontPage)
    {
        for(int32 I=0;I<FrontRows;I++) if(I!=ToResume||Holding()) B.Add({Slots[I],FrontRow(I),0,TEXT(""),FVector2f(148,30)});
        return B;
    }
    B.Add({EKeys::P,BackTop,0,TEXT(""),BackHalf});
    if(Screen==StylePage)
    {
        const FVector2f Half[]={FVector2f(41,24),FVector2f(47,47),FVector2f(33,28)};
        for(int32 Part=0;Part<3;Part++) for(int32 I=0;I<WearMany(Part);I++) B.Add({WearKey(Part,I),WearAt(Part,I),0,TEXT(""),Half[Part]});
        B.Add({EKeys::R,WearRandom,0,TEXT(""),FVector2f(80,30)});
        B.Add({EKeys::Enter,WearSave,0,TEXT(""),FVector2f(80,30)});
        return B;
    }
    if(Screen==GalleryPage)
    {
        for(int32 I=0;I<SpireClassCount;I++) B.Add({ClassKey(I),ClassTab(I),0,TEXT(""),FVector2f(58,24)});
        for(int32 I=0;I<Roster(SpireClassOf(Hero())).Num();I++) B.Add({Slots[I],FVector2f(RosterX(I),484),0,TEXT(""),FVector2f(37,42)});
        B.Add({EKeys::H,FVector2f(176,412),0,TEXT(""),FVector2f(136,24)});
        B.Add({EKeys::E,TalePage,0,TEXT(""),TaleHalf});
        return B;
    }
    for(int32 I=0;I<SpireClassCount;I++) B.Add({ClassKey(I),ClassTab(I),0,TEXT(""),FVector2f(60,26)});
    for(int32 I=0;I<Roster(SpireClassOf(Hero())).Num();I++) B.Add({Slots[I],FVector2f(RosterX(I),414),0,TEXT(""),FVector2f(37,42)});
    B.Add({EKeys::H,FVector2f(425,332),0,TEXT(""),FVector2f(95,20)});
    B.Add({EKeys::G,FVector2f(630,332),0,TEXT(""),FVector2f(95,20)});
    if(Hero()==SpireHero::Fashion) B.Add({EKeys::R,StyleAt,0,TEXT(""),StyleHalf+FVector2f(2,6)});
    B.Add({EKeys::E,FVector2f(835,332),0,TEXT(""),FVector2f(95,20)});
    B.Add({EKeys::Enter,FVector2f(172,466),0,TEXT(""),MenuHalf});
    return B;
}

FVector2f ASpireController::StickHome(float Extra) const
{
    const FVector2f At(-Extra+104*Options.ButtonSize,540-110*Options.ButtonSize);
    return Options.bLefty?FVector2f(960-At.X,At.Y):At;
}

const FSpireButton* ASpireController::ButtonAt(const TArray<FSpireButton>& Buttons,FVector2f At) const
{
    const FSpireButton* Best=nullptr;
    float Near=1;
    for(const FSpireButton& B:Buttons)
    {
        FVector2f D=At-B.At;
        if(B.Half.X>0)
        {
            if(FMath::Abs(D.X)<=B.Half.X&&FMath::Abs(D.Y)<=B.Half.Y) return &B;
            continue;
        }
        if(Phase!=ESpirePhase::Run&&(B.Key==EKeys::Enter||B.Key==EKeys::P)) D.X*=.35f;
        if(Phase!=ESpirePhase::Run&&(B.Key==EKeys::H||B.Key==EKeys::G||B.Key==EKeys::E||B.Key==EKeys::R)) D.X*=.2f;
        const float Gap=D.Size()/(B.Radius*1.2f);
        if(Gap<Near) { Near=Gap; Best=&B; }
    }
    return Best;
}

void ASpireController::UpdateMouse()
{
    // Menus work with the mouse alone. In a fight it goes away and its buttons attack.
    const bool bMenu=Phase!=ESpirePhase::Run;
    bShowMouseCursor=bMenu&&!bPad&&!bTouch;
    Hover=FKey();
    int32 Wide=0, High=0;
    GetViewportSize(Wide,High);
    float SX=0, SY=0;
    if(!bMenu||Wide<=0||High<=0||!GetMousePosition(SX,SY)) return;
    if(FMath::Abs(SX-MouseWas.X)+FMath::Abs(SY-MouseWas.Y)>2) { MouseWas=FVector2f(SX,SY); bPad=false; }
    if(bPad||bTouch) return;
    const float Unit=FMath::Min(Wide/960.f,High/540.f);
    const TArray<FSpireButton> Buttons=TouchButtons(0);
    const FSpireButton* B=ButtonAt(Buttons,FVector2f(480+(SX-Wide*.5f)/Unit,270+(SY-High*.5f)/Unit));
    if(!B) return;
    Hover=B->Key;
    if(WasInputKeyJustPressed(EKeys::LeftMouseButton)) TouchNow.Add(B->Key);
}

void ASpireController::UpdatePad()
{
    // Each button does what makes sense when it goes down, and keeps that meaning until it comes up.
    const FKey Pads[PadButtons]={EKeys::Gamepad_FaceButton_Bottom,EKeys::Gamepad_FaceButton_Right,EKeys::Gamepad_FaceButton_Left,EKeys::Gamepad_FaceButton_Top,
        EKeys::Gamepad_LeftShoulder,EKeys::Gamepad_RightShoulder,EKeys::Gamepad_LeftTrigger,EKeys::Gamepad_RightTrigger,EKeys::Gamepad_Special_Right,
        EKeys::Gamepad_DPad_Left,EKeys::Gamepad_DPad_Right,EKeys::Gamepad_DPad_Down,EKeys::Gamepad_LeftStick_Left,EKeys::Gamepad_LeftStick_Right,
        EKeys::Gamepad_DPad_Up,EKeys::Gamepad_LeftStick_Up,EKeys::Gamepad_LeftStick_Down};
    const FKey None;
    const FKey Fight[PadButtons]={EKeys::SpaceBar,EKeys::LeftShift,EKeys::J,EKeys::K,EKeys::F,EKeys::E,EKeys::LeftShift,EKeys::Q,EKeys::P,EKeys::A,EKeys::D,EKeys::S,EKeys::A,EKeys::D};
    const FKey Heroes[PadButtons]={EKeys::Enter,EKeys::P,EKeys::H,EKeys::E,EKeys::R,EKeys::G,None,None,EKeys::Enter,EKeys::A,EKeys::D,None,EKeys::A,EKeys::D};
    const FKey Shop[PadButtons]={TrailKey(Pick),EKeys::E,None,EKeys::E,EKeys::A,EKeys::D,EKeys::Q,EKeys::Q,EKeys::Enter,None,None,None,None,None};
    const FKey Paused[PadButtons]={EKeys::Enter,EKeys::P,None,None,None,None,None,None,EKeys::P,EKeys::A,EKeys::D,EKeys::S,EKeys::A,EKeys::D,EKeys::W,EKeys::W,EKeys::S};
    const FKey Picks[PadButtons]={EKeys::Enter,None,EKeys::R,EKeys::G,EKeys::A,EKeys::D,None,None,None,EKeys::A,EKeys::D,None,EKeys::A,EKeys::D,None,None,None};
    const FKey Tabs[PadButtons]={EKeys::Enter,EKeys::P,None,None,EKeys::Q,EKeys::E,EKeys::Q,EKeys::E,EKeys::P,EKeys::A,EKeys::D,EKeys::S,EKeys::A,EKeys::D,EKeys::W,EKeys::W,EKeys::S};
    const FKey Dress[PadButtons]={EKeys::Enter,EKeys::P,EKeys::Q,EKeys::R,EKeys::W,EKeys::S,None,None,EKeys::Enter,EKeys::A,EKeys::D,EKeys::S,EKeys::A,EKeys::D,EKeys::W,EKeys::W,EKeys::S};
    const bool bCool=Phase==ESpirePhase::Run&&SawForm==1;
    const FKey* Plan=SetTab>=0?Tabs:bPerks?Paused:Phase==ESpirePhase::Hub&&!bShop&&Screen==StylePage?Dress:Phase==ESpirePhase::Hub&&!bShop&&Screen==FrontPage?Paused:Phase==ESpirePhase::Choice?Picks:Phase==ESpirePhase::Trade||Phase==ESpirePhase::Fallen?Paused:Phase==ESpirePhase::Run?Fight:Phase==ESpirePhase::Pause?Paused:bShop?Shop:Heroes;
    for(int32 I=0;I<PadButtons;I++)
    {
        const bool bDown=IsInputKeyDown(Pads[I]);
        if(bDown&&!PadWas[I])
        {
            bPad=true;
            PadHeld[I]=bCool&&Pads[I]==EKeys::Gamepad_LeftTrigger?EKeys::C:Plan[I];
            if(bShop&&!bPerks&&Phase!=ESpirePhase::Run&&I>=9&&I<14&&I!=11)
            {
                const int32 Many=ShopMany();
                Pick=(Pick+(I==9||I==12?Many-1:1))%Many; if(ShopPage==ShopArms) ShowArm(Pick);
                Sfx(ESpireSound::Select,Cam+480,.7f);
            }
        }
        PadWas[I]=bDown;
        if(bDown&&PadHeld[I].IsValid()) TouchNow.Add(PadHeld[I]);
    }
    if(Phase==ESpirePhase::Run&&(IsInputKeyDown(EKeys::Gamepad_LeftStick_Up)||IsInputKeyDown(EKeys::Gamepad_DPad_Up))) bHigh=true;
    // As with a thumb on the glass, only a straight pull down drops through ledges.
    if(Phase==ESpirePhase::Run&&IsInputKeyDown(EKeys::Gamepad_LeftStick_Down))
    {
        bLow=true;
        if(!IsInputKeyDown(EKeys::Gamepad_LeftStick_Left)&&!IsInputKeyDown(EKeys::Gamepad_LeftStick_Right)) TouchNow.Add(EKeys::S);
    }
}

void ASpireController::UpdateTouch()
{
    TouchBefore=TouchNow;
    TouchNow.Reset();
    int32 Wide=0, High=0;
    GetViewportSize(Wide,High);
    if(Wide<=0||High<=0) return;
    const float Unit=FMath::Min(Wide/960.f,High/540.f);
    const float Extra=FMath::Min(40.f,(Wide/Unit-960)*.5f);
    const TArray<FSpireButton> Buttons=TouchButtons(Extra);
    bStick=bLow=bHigh=false;
    for(int32 I=0;I<8;I++)
    {
        float SX=0, SY=0;
        bool bDown=false;
        GetInputTouchState(ETouchIndex::Type(I),SX,SY,bDown);
        FSpireFinger& F=Fingers[I];
        if(!bDown) { F.State=FingerFree; continue; }
        bTouch=true; bPad=false;
        const FVector2f At(480+(SX-Wide*.5f)/Unit,270+(SY-High*.5f)/Unit);
        if(F.State==FingerFree)
        {
            // A finger keeps the job it landed on until it lifts.
            F.State=FingerIdle;
            if(const FSpireButton* B=ButtonAt(Buttons,At)) { F.State=FingerKey; F.Key=B->Key; }
            if(F.State==FingerIdle&&Phase==ESpirePhase::Run&&(Options.bLefty?At.X>530:At.X<430)) { F.State=FingerStick; F.From=Options.bFixedStick?StickHome(Extra):At; }
        }
        if(F.State==FingerKey) TouchNow.Add(F.Key);
        if(F.State==FingerStick)
        {
            FVector2f D=At-F.From;
            // The stick follows a thumb that wanders, so turning around is always quick.
            const float L=D.Size();
            if(L>52&&!Options.bFixedStick) { F.From+=D*((L-52)/L); D=At-F.From; }
            if(D.X<-13*Options.DeadZone) TouchNow.Add(EKeys::A);
            if(D.X>13*Options.DeadZone) TouchNow.Add(EKeys::D);
            // Dropping through a ledge takes a clear pull down; a thumb resting low while running must not do it.
            bLow=D.Y>27*Options.DeadZone;
            bHigh=D.Y<-26*Options.DeadZone&&-D.Y>FMath::Abs(D.X)*.7f;
            if(D.Y>34*Options.DeadZone&&D.Y>FMath::Abs(D.X)*1.4f) TouchNow.Add(EKeys::S);
            bStick=true; StickAt=F.From; StickTo=At;
        }
    }
}

bool ASpireController::KeyDown(const FKey& Key) const
{
    return IsInputKeyDown(Key)||TouchNow.Contains(Key);
}

bool ASpireController::KeyPressed(const FKey& Key) const
{
    return WasInputKeyJustPressed(Key)||(TouchNow.Contains(Key)&&!TouchBefore.Contains(Key));
}

void ASpireHUD::DrawTouch(FSpirePainter& P,const ASpireController& A)
{
    using FA=FSpireArt;
    const float Unit=FMath::Min(Canvas->SizeX/960.f,Canvas->SizeY/540.f);
    const float Extra=FMath::Min(40.f,(Canvas->SizeX/Unit-960)*.5f);
    const uint32 Pale=0xf2ead2, Mint=0x7dffe0, Gold=0xffc84a;
    const float Big=A.Options.ButtonSize, See=A.Options.ButtonAlpha;
    const int32 Who=A.Hero(), Need=A.Usable()||A.LiftHere()>=0;
    const FSpireHeroInfo& Me=SpireHeroInfo(Who);
    const TArray<FSpireButton> All=A.FightButtons(Extra);
    for(int32 I=0;I<All.Num();I++)
    {
        const FSpireButton& B=All[I];
        const bool bDown=A.KeyDown(B.Key), bSkill=B.Key==EKeys::K, bUlt=B.Key==EKeys::Q;
        const int32 Wait=bSkill?A.Bolt:bUlt?A.Nova:0, Whole=FMath::Max(1,bSkill?Me.SkillWait:Me.UltimateWait);
        // Down at once, back up with a little spring; a ring runs outwards from every press and when a skill returns.
        if(bDown&&Press[I]<.5f) Burst[I]=1;
        if(Cooling[I]&&!Wait) Burst[I]=1.6f;
        Cooling[I]=Wait>0;
        Press[I]+=((bDown?1.f:0.f)-Press[I])*(bDown?.6f:.22f);
        Burst[I]=FMath::Max(0.f,Burst[I]-.055f);
        const float R=B.Radius*(1-.11f*Press[I]);
        const FVector2f At=B.At+FVector2f(0,2*Press[I]);
        // What it does right now decides the picture.
        int32 Sign=FA::PauseSign, Item=-1;
        bool bUseful=false;
        if(B.Key==EKeys::J) Sign=Who==SpireHero::Juno||Who==SpireHero::Tamsin||Who==SpireHero::Jay?int32(FA::Blunt):Who==SpireHero::Sable?int32(FA::Brush):int32(FA::Blade);
        else if(B.Key==EKeys::SpaceBar) Sign=FA::Jump;
        else if(B.Key==EKeys::LeftShift) Sign=FA::Dodge;
        else if(B.Key==EKeys::E) Sign=FA::Parry;
        else if(B.Key==EKeys::C) Sign=FA::Grab;
        else if(bSkill) Sign=A.Shade?int32(FA::ShadowSign):FA::SkillOf+Who;
        else if(bUlt) Sign=FA::UltimateOf+Who;
        else if(B.Key==EKeys::F)
        {
            Sign=A.Held()>=0?int32(FA::Throw):Need?int32(FA::UseSign):int32(FA::Grab);
            bUseful=A.Held()>=0||Need||A.Reachable()>=0;
            if(!bUseful&&A.Belt.Num()) { Item=A.Belt[0]; bUseful=true; }
        }
        const bool bReady=(bSkill||bUlt)&&!Wait;
        const float Fade=(B.Key==EKeys::F&&!bUseful?.55f:1.f)*See;
        if(bReady&&bUlt) P.Soft(Art.Glow,At,FVector2f(R,R)*3.6f,SpireRgb(Me.Tone,(.3f+.12f*FMath::Sin(GetWorld()->GetTimeSeconds()*4))*See));
        const int32 Ring=bDown?FA::RingPressed:Wait?FA::RingEmpty:bReady||(B.Key==EKeys::F&&bUseful)?FA::RingReady:B.Key==EKeys::J?FA::RingMain:FA::RingUp;
        DrawSign(P,FA::UiKit,Ring,At,R*2.16f,0xffffff,Fade);
        if(B.Key==EKeys::C&&DrawSawIcon(P,A,9,At,R*1.32f,false,Fade)) {}
        else if(B.Key==EKeys::J&&DrawSawIcon(P,A,A.SawForm*3,At,R*1.32f,false,Fade)) {}
        else if(B.Key==EKeys::C)
        {
            // A drop of cooling metal.
            P.Soft(Art.Disc,At+FVector2f(0,R*.18f),FVector2f(R,R)*.8f,SpireRgb(0xffb84a,Fade),0,false); P.Line(At-FVector2f(0,R*.62f),At+FVector2f(0,R*.1f),1,R*.62f,SpireRgb(0xffe0a0,Fade),SpireRgb(0xffb84a,Fade));
        }
        else if(Item>=0) DrawItem(P,Item,At,R*1.15f,Fade);
        else if((bSkill&&!A.Shade)||bUlt) DrawPower(P,Who,bUlt,At,R*1.32f,Wait?0x66727e:0xffffff,Fade);
        else DrawSign(P,FA::UiAction,Sign,At,R*(B.Key==EKeys::P?1.25f:1.32f),Wait?0x66727e:0xffffff,Fade);
        if(B.Key==EKeys::F&&A.Belt.Num()>1&&Item>=0) P.Text(FString::FromInt(A.Belt.Num()),At.X+R*.62f,At.Y+R*.35f,SpireRgb(Gold,Fade),1.7f*Big,.5f);
        if(Wait)
        {
            // The rim fills up clockwise until it is ready again.
            const float K=1-float(Wait)/Whole;
            for(int32 J=0;J<32&&J<K*32;J++)
            {
                const float Q0=J*.19635f-1.5708f, Q1=Q0+.19635f;
                P.Line(At+FVector2f(FMath::Cos(Q0),FMath::Sin(Q0))*R*.95f,At+FVector2f(FMath::Cos(Q1),FMath::Sin(Q1))*R*.95f,3.5f,3.5f,SpireRgb(Me.Tone,See),SpireRgb(Me.Tone,See));
            }
            P.Text(FString::FromInt((Wait+59)/60),At.X,At.Y-8*Big,SpireRgb(0xffffff,See),2.3f*Big,.5f);
        }
        if(Burst[I]>0) { const float K=1-FMath::Min(1.f,Burst[I]); P.Soft(Art.Hoop,At,FVector2f(R,R)*(2.1f+K*1.1f),SpireRgb(Burst[I]>1||bReady?Me.Tone:Mint,(1-K)*.8f*See)); }
    }
    const FVector2f Base=A.bStick?A.StickAt:A.StickHome(Extra);
    const float Idle=A.bStick?1.f:.6f;
    P.Soft(Art.Disc,Base,FVector2f(124,124)*Big,SpireRgb(0x0a1420,.34f*See*Idle),0,false);
    P.Soft(Art.Hoop,Base,FVector2f(124,124)*Big,SpireRgb(Pale,.6f*See*Idle),0,false);
    for(int32 I=0;I<4;I++)
    {
        // Four small arrows; the way you lean lights up.
        const FVector2f Way(I==0?-1.f:I==1?1.f:0.f,I==2?-1.f:I==3?1.f:0.f), Side(Way.Y,Way.X);
        const bool bOn=I==0?A.KeyDown(EKeys::A):I==1?A.KeyDown(EKeys::D):I==2?A.bHigh:A.bLow;
        const FVector2f Tip=Base+Way*51*Big;
        for(const float S:{-1.f,1.f}) P.Line(Tip,Tip-Way*7*Big+Side*S*7*Big,2.5f,2.5f,SpireRgb(bOn?Mint:Pale,(bOn?1.f:.5f)*See*Idle),SpireRgb(bOn?Mint:Pale,(bOn?1.f:.5f)*See*Idle));
    }
    FVector2f Knob=A.bStick?A.StickTo:Base;
    const float Far=(Knob-Base).Size();
    if(Far>44*Big) Knob=Base+(Knob-Base)*(44*Big/Far);
    DrawSign(P,FA::UiKit,A.bStick?FA::RingPressed:FA::RingUp,Knob,58*Big,0xffffff,See*Idle);
}
