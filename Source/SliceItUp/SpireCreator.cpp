#include "Spire.h"
#include "SpirePaint.h"

// Jay, who made this: the hacker finds weak spots, takes over the room, and ships a patch after every boss.

namespace { constexpr uint32 Code=0x5ff0c0, White=0xeafff6; }

int32 ASpireController::Patches() const
{
    int32 N=0;
    for(int32 I=SpireBoon::Hotfix;I<=SpireBoon::Botnet;I++) N+=Boons[I];
    return N;
}
bool ASpireController::RunExploit()
{
    // The nearest foe that has no hole in it yet; those ahead come first.
    const int32 Most=Boons[SpireBoon::Botnet]?3:1;
    int32 Found=0;
    for(;Found<Most;Found++)
    {
        int32 Best=-1; float Near=560;
        for(int32 I=0;I<Enemies.Num();I++)
        {
            const FSpireEnemy& E=Enemies[I];
            const float D=(FMath::Abs(E.X-X)+FMath::Abs(E.Y-Y)*1.3f)*((E.X-X)*Face>=0?1.f:1.5f);
            if(E.HP>0&&!E.Exploit&&!E.Charm&&!E.bGone&&!E.Down&&D<Near) { Near=D; Best=I; }
        }
        if(Best<0) break;
        FSpireEnemy& E=Enemies[Best];
        const FVector2f At(E.X,E.Y-(E.Kind==3?64:34));
        E.Exploit=ExploitLength; E.bSeen=true;
        // Traces that only run along or up and down, like a board's.
        const FVector2f Hand(X+22*Face,Y-34), Turn((Hand.X+At.X)*.5f,Hand.Y), Down(Turn.X,At.Y);
        Fx.Beam(Hand,Turn,3,16,SpireRgb(Code)); Fx.Beam(Turn,Down,3,18,SpireRgb(Code)); Fx.Beam(Down,At,3,20,SpireRgb(White));
        Fx.Ring(At,90,18,18,SpireRgb(Code)); Label(E.X,E.Y-(E.Kind==3?140:92),TEXT("WEAK SPOT"),Code,1.9f);
        if(E.Kind!=3) { E.Wind=0; E.Stun=FMath::Max(E.Stun,16); }
    }
    if(!Found) { Label(X,Y-74,TEXT("NOTHING TO EXPLOIT"),0xb0c0c0); return false; }
    return true;
}
void ASpireController::Breach(FSpireEnemy& E)
{
    const FVector2f At(E.X,E.Y-(E.Kind==3?64:34));
    E.Exploit=0; E.Ward=0; E.Wind=0; E.Spell=E.bGone?E.Spell:0;
    E.Stun=FMath::Max(E.Stun,E.Kind==3?14:46);
    Fx.Ring(At,14,170,14,SpireRgb(Code)); Fx.Flash(At,190,9,SpireRgb(Code)); Fx.Sparks(At,0,22,1.1f,SpireRgb(White));
    Label(E.X,E.Y-(E.Kind==3?150:104),TEXT("BREACH"),Code,2.3f);
    Sfx(ESpireSound::Clink,E.X,1.1f,.7f);
}
void ASpireController::StepRoot()
{
    if(PatchDue&&!--PatchDue&&Phase==ESpirePhase::Run&&!Leaving)
    {
        bPatching=true;
        Offer(SpireBoon::Common);
        if(Phase!=ESpirePhase::Choice) bPatching=false;
    }
    if(!Root) return;
    --Root;
    for(FSpireEnemy& E:Enemies)
    {
        if(E.HP<=0||FMath::Abs(E.X-X)>620||FMath::Abs(E.Y-Y)>330) continue;
        // Anything ordinary changes sides; a guardian or an elite only slows down or stumbles.
        if(E.Kind==3||E.Elite||E.Special||E.bTwin) { if(E.Kind!=3) E.Stun=FMath::Max(E.Stun,Root%60==0?18:0); }
        else if(!E.Charm) { E.Charm=Root+1; E.bRooted=true; E.Stun=0; E.Cool=10; E.bSeen=true; Fx.Ring({E.X,E.Y-34},80,14,14,SpireRgb(Code)); }
    }
    // Everything already in the air is his now.
    for(FSpireShot& S:Shots) if(!S.Friendly)
    {
        S.Friendly=true; S.Damage=FMath::Max(S.Damage*2,20); S.Vel*=-1; S.Life=FMath::Max(S.Life,60);
        Fx.Flash(FVector2f(S.Pos),90,8,SpireRgb(Code));
    }
    for(FSpireLate& L:Lates) L.bFriendly=true;
    if(Root%60==0) { Fx.Ring({X,Y-28},40,520,26,SpireRgb(Code,.5f)); Sfx(ESpireSound::Clink,X,.35f,1.8f); }
    if(Root) return;
    // The session ends, and whoever was in it takes the crash.
    TArray<int32> Hits;
    for(int32 I=0;I<Enemies.Num();I++) if(Enemies[I].bRooted&&Enemies[I].HP>0) Hits.Add(I);
    bEcho=true;
    for(const int32 I:Hits) { Enemies[I].bRooted=false; Enemies[I].Charm=0; Enemies[I].Stun=60; Hit(Enemies[I],36,true,1.1f); }
    bEcho=false;
    Label(X,Y-92,TEXT("LOGGED OUT"),Code,2);
}
