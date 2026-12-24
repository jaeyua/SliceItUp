#include "Spire.h"
#include "SpirePaint.h"

// The screens laid over a run: pausing, the controls, and leaving. One look for all of them.

namespace
{
    constexpr uint32 Ink=0x070d18, Pale=0xf2ead2, Gold=0xf4b73c, Mint=0x7dffe0, Dull=0x9fb4b4, Warm=0xff8a7a;
}

void ASpireController::UpdatePause()
{
    const int32 Count=Page==PauseMain?int32(PauseRows):Page==PauseLeave?2:1;
    const int32 Before=Line;
    auto Step=[this](FKey A,FKey B){ return int32(KeyPressed(A)||KeyPressed(B)); };
    const int32 Turn=Step(EKeys::S,EKeys::Down)+Step(EKeys::D,EKeys::Right)-Step(EKeys::W,EKeys::Up)-Step(EKeys::A,EKeys::Left);
    if(Turn) Line=(Line+Turn+Count*2)%Count;
    const FKey Slots[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
    int32 Chosen=-1;
    for(int32 I=0;I<Count;I++)
    {
        if(Hover==Slots[I]&&Hover!=HoverWas) Line=I;
        if(KeyPressed(Slots[I])) { Line=I; Chosen=I; }
    }
    HoverWas=Hover;
    if(KeyPressed(EKeys::Enter)||KeyPressed(EKeys::SpaceBar)) Chosen=Line;
    if(Line!=Before&&Chosen<0) Sfx(ESpireSound::Select,Cam+480,.5f,1.3f);
    if(Chosen<0) return;
    Sfx(ESpireSound::Select,Cam+480);
    if(Page==PauseHelp) { Page=PauseMain; Line=DoHelp; }
    else if(Page==PauseLeave) { if(Chosen==0) { Page=PauseMain; Line=DoLeave; } else Leave(); }
    else if(Chosen==DoResume) Phase=ESpirePhase::Run;
    else if(Chosen==DoSettings) { SetTab=SetLine=0; Drag=-1; }
    else { Page=Chosen==DoHelp?int32(PauseHelp):int32(PauseLeave); Line=0; }
}
void ASpireController::UpdateFallen()
{
    if(Ending<80) { HoverWas=Hover; return; }
    const int32 Before=Line;
    auto Step=[this](FKey A,FKey B){ return int32(KeyPressed(A)||KeyPressed(B)); };
    const int32 Turn=Step(EKeys::S,EKeys::Down)-Step(EKeys::W,EKeys::Up);
    if(Turn) Line=(Line+Turn+3)%3;
    const FKey Slots[]={EKeys::One,EKeys::Two,EKeys::Three};
    int32 Chosen=-1;
    for(int32 I=0;I<3;I++)
    {
        if(Hover==Slots[I]&&Hover!=HoverWas) Line=I;
        if(KeyPressed(Slots[I])) { Line=I; Chosen=I; }
    }
    HoverWas=Hover;
    if(KeyPressed(EKeys::Enter)||KeyPressed(EKeys::SpaceBar)) Chosen=Line;
    if(Line!=Before&&Chosen<0) Sfx(ESpireSound::Select,Cam+480,.5f,1.3f);
    if(Chosen<0) return;
    Sfx(ESpireSound::Select,Cam+480,1.2f,Chosen==2?1.f:.7f);
    if(Chosen==0) Continue(); else if(Chosen==1) AskPerks(); else ToHub();
}
void ASpireController::Leave()
{
    // Walking away keeps the gold, the same as falling does.
    Profile->Bank+=Loot-Kept; Kept=Loot;
    Profile->Deepest=FMath::Max(Profile->Deepest,Depth);
    Save();
    ToHub();
}

void ASpireHUD::DrawChoice(FSpirePainter& P,FVector2f At,FVector2f Half,const TCHAR* Name,const FString& Hint,bool bLit,uint32 Tone,float Time)
{
    const float X=At.X-Half.X, Y=At.Y-Half.Y, W=Half.X*2, H=Half.Y*2;
    if(bLit) P.Soft(Art.Glow,At,FVector2f(W*1.35f,H*3.2f),SpireRgb(Tone,.26f+.06f*FMath::Sin(Time*5)));
    DrawKit(P,Tone==Warm?FSpireArt::ButtonDanger:bLit?FSpireArt::ButtonHover:FSpireArt::Button,X,Y,W,H,bLit?0xffffff:0xb8c4cc);
    P.Text(Name,At.X,At.Y-(Hint.Len()?14:9),SpireRgb(bLit?0xffffff:Pale),2.6f,.5f);
    if(Hint.Len()) P.Text(Hint,At.X,At.Y+9,SpireRgb(bLit?Tone:Dull),1.3f,.5f);
}
void ASpireHUD::DrawHelp(FSpirePainter& P,const ASpireController& A)
{
    if(A.bTouch&&!A.bPad)
    {
        const TCHAR* Tips[]={TEXT("STICK UP BY A CHAIN: CLIMB IT. JUMP LEAPS OFF"),TEXT("STAND STILL ON A LIFT AND IT MOVES"),TEXT("ROLL THEN ATTACK: DASH CUT THROUGH ENEMIES"),TEXT("IN THE AIR, STICK DOWN AND ATTACK: DIVE"),TEXT("STICK DOWN AND JUMP: DROP THROUGH A LEDGE"),TEXT("PARRY JUST BEFORE A HIT LANDS TO STUN"),TEXT("GRAB THINGS OFF THE FLOOR AND THROW THEM"),TEXT("JUMP AGAINST A WALL: KICK OFF IT"),TEXT("ROLL JUST BEFORE YOU LAND: SKIP LIKE A STONE")};
        for(int32 I=0;I<9;I++) P.Text(Tips[I],480,150.f+I*31,SpireRgb(I%2?Mint:Pale),1.8f,.5f);
        return;
    }
    const TCHAR* Keys[]={TEXT("A / D"),TEXT("W / SPACE"),TEXT("SHIFT"),TEXT("J"),TEXT("SHIFT THEN J"),TEXT("S + J IN AIR"),TEXT("E"),TEXT("F"),TEXT("K / Q"),TEXT("S IN AIR"),TEXT("HOLD W / S"),TEXT("M"),TEXT("SPACE"),TEXT("SHIFT")};
    const TCHAR* Pads[]={TEXT("STICK"),TEXT("CROSS"),TEXT("CIRCLE / L2"),TEXT("SQUARE"),TEXT("CIRCLE, SQUARE"),TEXT("DOWN + SQUARE"),TEXT("R1"),TEXT("L1"),TEXT("TRIANGLE / R2"),TEXT("STICK DOWN"),TEXT("UP / DOWN"),TEXT("M"),TEXT("CROSS"),TEXT("CIRCLE")};
    const TCHAR* Does[]={TEXT("MOVE"),TEXT("JUMP TWICE; HOLD DOWN TO DROP"),TEXT("ROLL"),TEXT("ATTACK, THREE-HIT COMBO"),TEXT("DASH CUT THROUGH ENEMIES"),TEXT("SPINNING DIVE, BOUNCES OFF HEADS"),TEXT("PARRY, REFLECTS SHOTS"),TEXT("PICK UP / THROW"),TEXT("SKILL / ULTIMATE"),TEXT("FALL PAST LEDGES"),TEXT("CLIMB A CHAIN; SPACE LEAPS OFF"),TEXT("SOUND ON / OFF"),TEXT("JUMP AT A WALL: KICK OFF IT"),TEXT("ROLL AS YOU LAND: SKIP, AGAIN AND AGAIN")};
    for(int32 I=0;I<14;I++)
    {
        const float Y=138.f+I*22;
        if(I%2) P.Rect(190,Y-5,580,22,SpireRgb(0xffffff,.035f));
        P.Text(A.bPad?Pads[I]:Keys[I],420,Y,SpireRgb(Mint),1.8f,1);
        P.Text(Does[I],446,Y,SpireRgb(Pale),1.8f);
    }
}
void ASpireHUD::DrawPause(FSpirePainter& P,const ASpireController& A,float Time)
{
    P.Rect(-130,0,1220,540,SpireRgb(0x05080f,.72f));
    const bool bHelp=A.Page==ASpireController::PauseHelp, bLeave=A.Page==ASpireController::PauseLeave;
    P.Soft(Art.Streak,FVector2f(480,bHelp?76:128),FVector2f(900,130),SpireRgb(bLeave?Warm:Gold,.3f));
    P.Text(bHelp?TEXT("HOW TO PLAY"):bLeave?TEXT("LEAVE THIS RUN?"):TEXT("PAUSED"),480,bHelp?56:100,SpireRgb(bLeave?Warm:Gold),bHelp?4.4f:5.8f,.5f);
    const uint32 Tones[]={Mint,Gold,0x9fd0ff,Warm};
    if(bHelp)
    {
        DrawHelp(P,A);
        DrawChoice(P,{480,478},{120,25},TEXT("BACK"),TEXT(""),true,Mint,Time);
    }
    else if(bLeave)
    {
        P.Text(TEXT("YOUR RUN WAITS FOR YOU AT THE START OF THIS FLOOR."),480,214,SpireRgb(Pale),1.9f,.5f);
        P.Text(FString::Printf(TEXT("YOU KEEP ALL %d GOLD, YOUR SKINS AND YOUR UPGRADES."),A.Loot),480,244,SpireRgb(Mint),1.9f,.5f);
        DrawChoice(P,{370,356},{102,29},TEXT("KEEP PLAYING"),TEXT(""),A.Line==0,Mint,Time);
        DrawChoice(P,{590,356},{102,29},TEXT("LEAVE"),TEXT(""),A.Line==1,Warm,Time);
    }
    else
    {
        P.Text(FString::Printf(TEXT("FLOOR %d    %s    %d GOLD"),A.Depth,SpireRealmInfo(A.Realm()).Name,A.Loot),480,160,SpireRgb(Dull),1.6f,.5f);
        const TCHAR* Names[]={TEXT("RESUME"),TEXT("HOW TO PLAY"),TEXT("SETTINGS"),TEXT("MAIN MENU")};
        const TCHAR* Hints[]={TEXT("BACK INTO THE FIGHT"),TEXT("MOVES AND CONTROLS"),TEXT("SOUND, PICTURE, BUTTONS"),TEXT("YOUR RUN AND GOLD ARE KEPT")};
        for(int32 I=0;I<ASpireController::PauseRows;I++) DrawChoice(P,A.PauseRow(I),{170,27},Names[I],Hints[I],A.Line==I,Tones[I],Time);
        if(!A.bTouch||A.bPad) P.Text(A.bPad?TEXT("UP / DOWN   CHOOSE      CROSS   SELECT      CIRCLE   RESUME"):TEXT("W / S   CHOOSE      ENTER   SELECT      ESC   RESUME      M   SOUND"),480,462,SpireRgb(Dull),1.4f,.5f);
    }
}
