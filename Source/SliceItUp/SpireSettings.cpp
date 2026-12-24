#include "Spire.h"
#include "SpirePaint.h"

// The settings screen: six tabs, one table of settings, and the same rows for finger, mouse, keys and controller.

namespace
{
    constexpr uint32 Pale=0xf2ead2, Gold=0xf4b73c, Mint=0x7dffe0, Dull=0x9fb4b4, Warm=0xff8a7a;
    constexpr int32 Tabs=6;
    bool Inside(FVector2f P,FVector2f At,FVector2f Half) { return FMath::Abs(P.X-At.X)<=Half.X&&FMath::Abs(P.Y-At.Y)<=Half.Y; }
    const FVector2f RowHalf(222,25), TabHalf(102,29), AskHalf(110,28);
    FVector2f AskAt(int32 I) { return FVector2f(I?610.f:350.f,362); }
}

const FSpireSettingInfo& SpireSettingInfo(int32 Id)
{
    using namespace SpireSetting;
    static const FSpireSettingInfo Table[Count]=
    {
        {TEXT("BUTTON SIZE"),TEXT("How big the buttons are on the glass. The picture below shows where they sit."),Slider,1,.7f,1.4f,.1f,{}},
        {TEXT("BUTTON VISIBILITY"),TEXT("Lower it to see more of the fight behind your thumbs."),Slider,1,.2f,1,.1f,{}},
        {TEXT("STICK DISTANCE"),TEXT("How far your thumb must move before your hero does."),Pick,1,0,2,1,{TEXT("SHORT"),TEXT("NORMAL"),TEXT("LONG")}},
        {TEXT("LEFT-HANDED"),TEXT("Swaps the stick and the buttons."),Toggle,0,0,1,1,{}},
        {TEXT("FIXED STICK"),TEXT("On: the stick stays in its corner. Off: it appears under your thumb."),Toggle,0,0,1,1,{}},
        {TEXT("HOLD TO ATTACK"),TEXT("Keep the attack button down to keep swinging."),Toggle,0,0,1,1,{}},
        {TEXT("MUSIC"),TEXT("How loud the score is."),Slider,1,0,1,.1f,{}},
        {TEXT("SOUND EFFECTS"),TEXT("How loud hits, steps and voices are."),Slider,1,0,1,.1f,{}},
        {TEXT("EXTRA SPARKS"),TEXT("More embers, leaves and debris. Turn it off if the game stutters."),Toggle,1,0,1,1,{}},
        {TEXT("SCREEN SHAKE"),TEXT("How hard the picture jolts on heavy hits. Zero keeps it still."),Slider,1,0,1.5f,.25f,{}},
        {TEXT("BRIGHT FLASHES"),TEXT("How strong flashes of light are. Lower it if they bother your eyes."),Slider,1,0,1,.25f,{}},
        {TEXT("DAMAGE NUMBERS"),TEXT("Shows what every hit does."),Toggle,1,0,1,1,{}},
        {TEXT("BLOOD"),TEXT("Red splashes on hits. Off leaves the sparks."),Toggle,1,0,1,1,{}},
        {TEXT("SMALL MAP"),TEXT("The map in the top right corner."),Toggle,1,0,1,1,{}},
        {TEXT("TIPS"),TEXT("Short hints while you play."),Toggle,1,0,1,1,{}},
        {TEXT("DIFFICULTY"),TEXT("Story: softer hits, weaker foes. Hard: foes hit harder and last longer."),Pick,1,0,2,1,{TEXT("STORY"),TEXT("NORMAL"),TEXT("HARD")}},
        {TEXT("GAME SPEED"),TEXT("Slows everything down a little, so there is more time to react."),Slider,1,.7f,1,.1f,{}},
        {TEXT("PICTURE QUALITY"),TEXT("Lower is easier on the battery and older devices."),Pick,2,0,2,1,{TEXT("LOW"),TEXT("MEDIUM"),TEXT("HIGH")}},
        {TEXT("FRAME RATE"),TEXT("30 saves battery. Smooth is as fast as your screen allows."),Pick,1,0,1,1,{TEXT("30"),TEXT("SMOOTH"),nullptr}},
        {TEXT("BRIGHTNESS"),TEXT("Raise it if the dark places are hard to read."),Slider,1,.7f,1.5f,.1f,{}},
        {TEXT("SHOW FRAME RATE"),TEXT("A small counter at the top of the screen."),Toggle,0,0,1,1,{}},
        {TEXT("LARGE WARNINGS"),TEXT("A bigger sign and a ring around every foe about to strike."),Toggle,0,0,1,1,{}},
        {TEXT("DIM BACKDROP"),TEXT("Darkens the scenery so that fighters stand out."),Toggle,0,0,1,1,{}},
        {TEXT("RUMBLE"),TEXT("The controller shakes with heavy hits."),Toggle,1,0,1,1,{}},
        {TEXT("FULL SCREEN"),TEXT("Fills the whole screen. Esc goes back."),Toggle,0,0,1,1,{}},
    };
    return Table[Id];
}

TArray<int32> ASpireController::SetRows(int32 Tab) const
{
    using namespace SpireSetting;
    TArray<int32> Rows;
    auto Add=[&](int32 Id)
    {
        const bool bGlass=Id==Size||Id==See||Id==Dead||Id==Lefty||Id==Fixed, bDesk=Id==Rumble||Id==Full;
        if(Missing>>Id&1u||(bGlass&&!bTouch)||(bDesk&&bTouch&&!bPad)) return;
        Rows.Add(Id);
    };
    if(Tab==0) for(const int32 I:{Level,Numbers,Blood,Map,Tips}) Add(I);
    if(Tab==1) for(const int32 I:{Size,See,Dead,Lefty,Fixed,Hold,Rumble}) Add(I);
    if(Tab==2) for(const int32 I:{Quality,Rate,Bright,Fine,Full}) Add(I);
    if(Tab==3) for(const int32 I:{Music,Sound}) Add(I);
    if(Tab==4) for(const int32 I:{int32(SpireSetting::Shake),int32(Glare),int32(Warn),int32(Calm),int32(Speed)}) Add(I);
    if(Tab==5) { Add(ShowRate); Rows.Add(RestoreControls); Rows.Add(RestoreAll); }
    return Rows;
}

void ASpireController::Choose(int32 Id,float Value,bool bKeep)
{
    using namespace SpireSetting;
    if(Id<0||Id>=Count) return;
    const FSpireSettingInfo& Info=SpireSettingInfo(Id);
    Value=FMath::Clamp(Value,Info.Min,Info.Max);
    Set[Id]=Value;
    const bool bOn=Value>.5f;
    switch(Id)
    {
    case Size: Options.ButtonSize=Value; break;
    case See: Options.ButtonAlpha=Value; break;
    case Dead: Options.DeadZone=Value<.5f?.6f:Value>1.5f?1.6f:1.f; break;
    case Lefty: Options.bLefty=bOn; break;
    case Fixed: Options.bFixedStick=bOn; break;
    case Hold: Options.bHoldAttack=bOn; break;
    case Music: case Sound: if(Id==Sound||bKeep) SetVolume(Set[Music],Set[Sound]); break;
    case Fine: Options.bFine=bOn; break;
    case SpireSetting::Shake: Options.Shake=Value; break;
    case Glare: Options.Glare=Value; break;
    case Numbers: Options.bNumbers=bOn; break;
    case Blood: Options.bBlood=bOn; break;
    case Map: Options.bMap=bOn; break;
    case Tips: Options.bTips=bOn; break;
    case Level: Options.Challenge=FMath::RoundToInt(Value); break;
    case Speed: Options.Speed=Value; break;
    case Rate: ConsoleCommand(bOn?TEXT("t.MaxFPS 0"):TEXT("t.MaxFPS 30")); break;
    case Bright: ConsoleCommand(FString::Printf(TEXT("gamma %.2f"),2.2f*Value)); break;
    case ShowRate: Options.bRate=bOn; break;
    case Warn: Options.bWarn=bOn; break;
    case Calm: Options.bCalm=bOn; break;
    case Rumble: Options.bRumble=bOn; break;
    default: break;
    }
    if(!bKeep) return;
    Profile->Settings.SetNum(Count);
    for(int32 I=0;I<Count;I++) Profile->Settings[I]=Set[I];
    Save();
}
void ASpireController::Nudge(int32 Id,int32 By)
{
    using namespace SpireSetting;
    if(Id>=Count) return;
    const FSpireSettingInfo& Info=SpireSettingInfo(Id);
    float To=Set[Id]+By*Info.Step;
    if(Info.Kind==Toggle) To=Set[Id]>.5f?0.f:1.f;
    if(Info.Kind==Pick) To=To>Info.Max+.01f?Info.Min:To<Info.Min-.01f?Info.Max:To;
    if(Info.Kind==Slider) To=FMath::Clamp(FMath::RoundToInt(To/Info.Step)*Info.Step,Info.Min,Info.Max);
    if(To==Set[Id]) return;
    Choose(Id,To);
    Sfx(ESpireSound::Select,Cam+480,.6f,Info.Kind==Slider?.9f+.6f*(To-Info.Min)/(Info.Max-Info.Min):To>.5f?1.3f:.9f);
}

void ASpireController::UpdatePointer()
{
    bPointerWas=bPointer; bPointer=false;
    int32 Wide=0, High=0;
    GetViewportSize(Wide,High);
    if(Wide<=0||High<=0) return;
    const float Unit=FMath::Min(Wide/960.f,High/540.f);
    float SX=0, SY=0;
    bool bDown=false;
    for(int32 I=0;I<8&&!bDown;I++) GetInputTouchState(ETouchIndex::Type(I),SX,SY,bDown);
    if(!bDown&&(bTouch||bPad||!GetMousePosition(SX,SY))) { if(!bPointerWas) Pointer=FVector2f(-1,-1); return; }
    Pointer=FVector2f(480+(SX-Wide*.5f)/Unit,270+(SY-High*.5f)/Unit);
    bPointer=bDown||(!bTouch&&IsInputKeyDown(EKeys::LeftMouseButton));
}

void ASpireController::UpdateSettings()
{
    using namespace SpireSetting;
    const bool bTap=bPointer&&!bPointerWas;
    auto Step=[this](FKey A,FKey B){ return int32(KeyPressed(A)||KeyPressed(B)); };
    const int32 Down=Step(EKeys::S,EKeys::Down)-Step(EKeys::W,EKeys::Up), Side=Step(EKeys::D,EKeys::Right)-Step(EKeys::A,EKeys::Left);
    const bool bYes=KeyPressed(EKeys::Enter)||KeyPressed(EKeys::SpaceBar), bBack=KeyPressed(EKeys::P);
    Hover=FKey();
    if(Asking)
    {
        // A reset always waits for a second, separate answer. "Keep" is the one already lit.
        int32 Answer=-1;
        if(Side||Down) SetLine=1-SetLine;
        for(int32 I=0;I<2;I++) if(Inside(Pointer,AskAt(I),AskHalf)) { Hover=EKeys::Enter; if(!bTouch) SetLine=I; if(bTap) Answer=I; }
        if(bYes) Answer=SetLine;
        if(bBack) Answer=0;
        if(Answer<0) return;
        if(Answer==1)
            for(int32 I=0;I<Count;I++)
                if(Asking==RestoreAll||I<=Hold||I==Rumble) Choose(I,SpireSettingInfo(I).First);
        Sfx(ESpireSound::Select,Cam+480,1,Answer?.7f:1);
        SetLine=0; Asking=0;
        return;
    }
    const int32 Before=SetTab;
    if(KeyPressed(EKeys::Q)) SetTab=(SetTab+Tabs-1)%Tabs;
    if(KeyPressed(EKeys::E)) SetTab=(SetTab+1)%Tabs;
    for(int32 I=0;I<Tabs;I++) if(Inside(Pointer,SetTabAt(I),TabHalf)) { Hover=EKeys::E; if(bTap) SetTab=I; }
    if(SetTab!=Before) { SetLine=0; Drag=-1; Sfx(ESpireSound::Select,Cam+480,.7f,1.2f); return; }
    const bool bOverBack=Inside(Pointer,BackTop,BackHalf);
    if(bOverBack) Hover=EKeys::P;
    if(bBack||(bTap&&bOverBack))
    {
        SetTab=-1; Drag=-1;
        Sfx(ESpireSound::Select,Cam+480);
        return;
    }
    const TArray<int32> Rows=SetRows(SetTab);
    if(!Rows.Num()) return;
    SetLine=FMath::Clamp(SetLine,0,Rows.Num()-1);
    if(Down) { SetLine=(SetLine+Down+Rows.Num())%Rows.Num(); Sfx(ESpireSound::Select,Cam+480,.4f,1.3f); }
    if(Side) Nudge(Rows[SetLine],Side);
    int32 Used=bYes?SetLine:-1;
    for(int32 I=0;I<Rows.Num();I++)
    {
        if(!Inside(Pointer,SetRowAt(I),RowHalf)) continue;
        Hover=EKeys::Enter;
        if(!bTouch||bTap) SetLine=I;
        if(!bTap) continue;
        const int32 Kind=Rows[I]<Count?SpireSettingInfo(Rows[I]).Kind:int32(Action);
        if(Kind==Slider) { if(Pointer.X>TrackFrom-30) Drag=I; }
        else if(Kind==Pick) Nudge(Rows[I],Pointer.X<570?-1:1);
        else Used=I;
    }
    if(!bPointer) Drag=-1;
    if(Drag>=0&&Drag<Rows.Num())
    {
        const FSpireSettingInfo& Info=SpireSettingInfo(Rows[Drag]);
        const float K=FMath::Clamp((Pointer.X-TrackFrom)/TrackWide,0.f,1.f);
        const float To=FMath::RoundToInt((Info.Min+K*(Info.Max-Info.Min))/Info.Step)*Info.Step;
        if(FMath::Abs(To-Set[Rows[Drag]])>.01f) { Choose(Rows[Drag],To); Sfx(ESpireSound::Select,Cam+480,.5f,.9f+.6f*K); }
    }
    if(Used<0) return;
    if(Rows[Used]>=Count) { Asking=Rows[Used]; SetLine=0; Sfx(ESpireSound::Select,Cam+480,1,.8f); }
    else if(SpireSettingInfo(Rows[Used]).Kind!=Slider) Nudge(Rows[Used],1);
}

void ASpireHUD::DrawSettings(FSpirePainter& P,const ASpireController& A,float Time)
{
    using namespace SpireSetting;
    P.Rect(-130,0,1220,540,SpireRgb(0x070b16,A.Phase==ESpirePhase::Hub?.82f:.93f));
    P.Soft(Art.Streak,FVector2f(560,76),FVector2f(1100,60),SpireRgb(Gold,.16f));
    DrawBack(P,A,TEXT("SETTINGS"),A.Hover==EKeys::P);
    const TCHAR* Names[]={TEXT("GAMEPLAY"),TEXT("CONTROLS"),TEXT("GRAPHICS"),TEXT("AUDIO"),TEXT("ACCESS"),TEXT("ADVANCED")};
    TabSlide+=(A.SetTab-TabSlide)*.3f;
    P.Soft(Art.Glow,A.SetTabAt(0)+FVector2f(0,TabSlide*66),FVector2f(300,130),SpireRgb(Mint,.2f));
    for(int32 I=0;I<Tabs;I++)
    {
        const FVector2f At=A.SetTabAt(I);
        const bool bOn=I==A.SetTab, bOver=!A.bTouch&&Inside(A.Pointer,At,TabHalf);
        DrawKit(P,bOn?FSpireArt::TabOn:FSpireArt::Tab,At.X-TabHalf.X,At.Y-TabHalf.Y,TabHalf.X*2,TabHalf.Y*2,bOn||bOver?0xffffff:0xa8b4bc);
        DrawSign(P,FSpireArt::UiMenu,I,At+FVector2f(-76,0),34,bOn||bOver?0xffffff:0x9aa6ae);
        P.Text(Names[I],At.X-50,At.Y-7,SpireRgb(bOn?0xffffff:Dull),1.8f);
    }
    const TArray<int32> Rows=A.SetRows(A.SetTab);
    const int32 Lit=A.Asking?-1:FMath::Clamp(A.SetLine,0,Rows.Num()-1);
    for(int32 I=0;I<Rows.Num();I++)
    {
        const FVector2f At=A.SetRowAt(I);
        const int32 Id=Rows[I];
        const bool bOn=I==Lit;
        DrawKit(P,bOn?FSpireArt::SlotOn:FSpireArt::Slot,At.X-RowHalf.X,At.Y-RowHalf.Y,RowHalf.X*2,RowHalf.Y*2);
        if(Id>=Count)
        {
            P.Text(Id==A.RestoreAll?TEXT("RESTORE ALL SETTINGS"):TEXT("RESTORE CONTROLS"),At.X-RowHalf.X+20,At.Y-7,SpireRgb(Warm),1.8f);
            P.Text(TEXT("..."),At.X+RowHalf.X-20,At.Y-9,SpireRgb(Warm),2,1);
            continue;
        }
        const FSpireSettingInfo& Info=SpireSettingInfo(Id);
        const float V=A.Set[Id];
        P.Text(Info.Name,At.X-RowHalf.X+18,At.Y-6,SpireRgb(bOn?0xffffff:Pale),1.6f);
        if(Info.Kind==Slider)
        {
            const float K=(V-Info.Min)/(Info.Max-Info.Min), X=A.TrackFrom;
            DrawKit(P,FSpireArt::Track,X,At.Y-6,A.TrackWide,12);
            P.Rect(X+3,At.Y-3,(A.TrackWide-6)*K,6,SpireRgb(bOn?Mint:0x4fb0a0));
            DrawSign(P,FSpireArt::UiKit,bOn?FSpireArt::KnobOn:FSpireArt::Knob,FVector2f(X+A.TrackWide*K,At.Y),A.Drag==I?34:28);
            P.Text(FString::Printf(TEXT("%d%%"),FMath::RoundToInt(V*100)),At.X+RowHalf.X-16,At.Y-6,SpireRgb(Mint),1.6f,1);
        }
        else if(Info.Kind==Toggle)
        {
            const bool bYes=V>.5f;
            DrawSign(P,FSpireArt::UiKit,bYes?FSpireArt::ToggleOn:FSpireArt::ToggleOff,FVector2f(650,At.Y),52); DrawSign(P,FSpireArt::UiKit,bYes?FSpireArt::KnobOn:FSpireArt::Knob,FVector2f(bYes?662.f:638.f,At.Y),20);
            P.Text(bYes?TEXT("ON"):TEXT("OFF"),612,At.Y-6,SpireRgb(bYes?Mint:Dull),1.6f,1);
        }
        else
        {
            P.Text(TEXT("<"),488,At.Y-9,SpireRgb(bOn?Mint:Dull),2.2f,.5f); P.Text(TEXT(">"),662,At.Y-9,SpireRgb(bOn?Mint:Dull),2.2f,.5f);
            P.Text(Info.Names[FMath::RoundToInt(V)],575,At.Y-6,SpireRgb(Mint),1.7f,.5f);
        }
    }
    // What the lit setting does, with a picture where one helps.
    DrawKit(P,FSpireArt::Panel,702,91,232,386);
    if(Lit>=0)
    {
        const int32 Id=Rows[Lit];
        const TCHAR* Name=Id==A.RestoreAll?TEXT("RESTORE ALL"):Id==A.RestoreControls?TEXT("RESTORE CONTROLS"):SpireSettingInfo(Id).Name;
        const TCHAR* Help=Id==A.RestoreAll?TEXT("Puts every setting back to how it came. You are asked first. Your gold, heroes and skins are not touched."):Id==A.RestoreControls?TEXT("Puts only the controls back. You are asked first."):SpireSettingInfo(Id).Help;
        P.Text(Name,720,110,SpireRgb(Gold),1.6f);
        DrawWrapped(P,Help,720,136,200,1.5f,Pale,17);
    }
    if(A.SetTab==1&&A.bTouch)
    {
        // The real button places, small.
        const float K=196/960.f, OX=720, OY=330;
        P.Rect(OX-2,OY-2,200,114,SpireRgb(0x35506a)); P.Rect(OX,OY,196,110,SpireRgb(0x0c1826));
        auto Dot=[&](FVector2f At,float R,uint32 Tone){ P.Soft(Art.Hoop,FVector2f(OX,OY)+At*K,FVector2f(R,R)*2.4f*K,SpireRgb(Tone,A.Options.ButtonAlpha),0,false); };
        for(const FSpireButton& B:A.FightButtons(0)) Dot(B.At,B.Radius,Pale);
        Dot(A.StickHome(0),56*A.Options.ButtonSize,Mint);
    }
    else if(A.SetTab==1)
    {
        const TCHAR* Keys[]={TEXT("A D"),TEXT("SPACE"),TEXT("SHIFT"),TEXT("J"),TEXT("E"),TEXT("K"),TEXT("Q"),TEXT("F"),TEXT("R")};
        const TCHAR* Pads[]={TEXT("STICK"),TEXT("CROSS"),TEXT("CIRCLE"),TEXT("SQUARE"),TEXT("R1"),TEXT("TRIANGLE"),TEXT("R2"),TEXT("L1"),TEXT("L1")};
        const TCHAR* Does[]={TEXT("MOVE"),TEXT("JUMP"),TEXT("ROLL"),TEXT("ATTACK"),TEXT("PARRY"),TEXT("SKILL"),TEXT("ULTIMATE"),TEXT("USE"),TEXT("BOMB")};
        for(int32 I=0;I<9;I++) { P.Text(A.bPad?Pads[I]:Keys[I],802,226.f+I*26,SpireRgb(Mint),1.6f,1); P.Text(Does[I],818,226.f+I*26,SpireRgb(Pale),1.6f); }
    }
    else DrawSign(P,FSpireArt::UiMenu,A.SetTab,FVector2f(818,390),110,0xffffff,.28f);
    if(!A.bTouch||A.bPad) P.Text(A.bPad?TEXT("L1 / R1  TAB     LEFT / RIGHT  CHANGE     CIRCLE  BACK"):TEXT("Q / E  TAB     W / S  ROW     A / D  CHANGE     ESC  BACK"),480,508,SpireRgb(Dull),1.5f,.5f);
    if(!A.Asking) return;
    P.Rect(-130,0,1220,540,SpireRgb(0x05080f,.8f));
    DrawKit(P,FSpireArt::PanelGold,190,130,580,280);
    const bool bAll=A.Asking==A.RestoreAll;
    P.Text(bAll?TEXT("RESTORE ALL SETTINGS?"):TEXT("RESTORE CONTROLS?"),480,160,SpireRgb(Warm),3.2f,.5f);
    P.Text(bAll?TEXT("GAMEPLAY, CONTROLS, GRAPHICS, AUDIO AND ACCESS"):TEXT("BUTTON SIZE, PLACES, STICK, HOLD AND RUMBLE"),480,214,SpireRgb(Pale),1.7f,.5f);
    P.Text(TEXT("GO BACK TO HOW THE GAME CAME."),480,238,SpireRgb(Pale),1.7f,.5f);
    P.Text(TEXT("YOUR GOLD, HEROES, SKINS AND UPGRADES STAY."),480,274,SpireRgb(Mint),1.7f,.5f);
    DrawChoice(P,AskAt(0),AskHalf,TEXT("KEEP MINE"),TEXT(""),A.SetLine==0,Mint,Time);
    DrawChoice(P,AskAt(1),AskHalf,TEXT("RESTORE"),TEXT(""),A.SetLine==1,Warm,Time);
}
