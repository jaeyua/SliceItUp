#include "Spire.h"
#include "SpirePaint.h"

// Four more sides of Jay. The musician plays in time, the lifter loads a bar, the unmasked one sees through a feint,
// and the unanswered one carries every blow until it can be given back.

namespace
{
    constexpr uint32 Moonlit=0x8fc4ff, Ember=0xff6a3a, Claw=0xff4a1a, Frost=0x9fd8f4;
    /** Frames of the 36 in an ultimate's sheet on which its blows land. */
    struct FBlows { int32 First, Second; };
    FBlows BlowsOf(int32 Who)
    {
        switch(Who)
        {
        case SpireHero::Movement: return {25,29};
        case SpireHero::Organist: return {12,0};
        case SpireHero::Lifter: return {23,0};
        case SpireHero::Unmasked: return {22,26};
        case SpireHero::Unanswered: return {21,0};
        default: return {0,0};
        }
    }
}
int32 ASpireController::BlowAt(bool bSecond) const
{
    const FBlows B=BlowsOf(Hero());
    const int32 Frame=bSecond?B.Second:B.First;
    return Frame?UltLength-Frame*UltLength/36:bSecond?-1:30;
}
void ASpireController::KeepTime()
{
    // Follow whatever is playing. With no sound to follow, keep the last tempo.
    float Heard=0, Bpm=0;
    const bool bAlone=Presto>0;
    if(bAlone) Tempo=160;
    else if(Mixer&&Mixer->Beat(Heard,Bpm))
    {
        // Slow pieces are counted twice as fast, so there is always a beat to hit.
        const float Twice=Bpm<90?2.f:1.f;
        if(Heard!=LastHeard)
        {
            const float Goal=FMath::Frac(Heard*Twice);
            float Off=Goal-Pulse; Off-=FMath::RoundToInt(Off);
            Pulse+=Off*(FMath::Abs(Off)>.2f?1.f:.12f);
            LastHeard=Heard;
        }
        Tempo=Bpm*Twice;
    }
    Pulse+=Tempo/3600;
    Pulse-=FMath::FloorToInt(Pulse);
}
bool ASpireController::OnBeat() const
{
    // Seven ticks to either side: a person's sense of time, not a machine's.
    return FMath::Min(Pulse,1-Pulse)*3600/Tempo<=7.5f;
}
float ASpireController::Pace() const
{
    return (1-.06f*Crust)*(Boost?1.32f:Devil?1.12f:Hero()==SpireHero::Lifter?1-.06f*Plates:Hero()==SpireHero::Unmasked&&Demon?1.15f:1.f);
}
void ASpireController::Temper(FSpireHeroInfo& Me,bool bLast)
{
    switch(Hero())
    {
    case SpireHero::Movement:
        bInTime=OnBeat();
        Me.Damage=Me.Damage*(bInTime?13:8)/10; Me.Finisher=Me.Finisher*(bInTime?13:8)/10;
        if(bInTime) Fx.Ring({X+30*Face,Y-34},16,90,10,SpireRgb(Moonlit));
        if(Presto) { Me.Time=9; Me.Cool=8; }
        break;
    case SpireHero::Lifter:
        Me.Damage+=Me.Damage*Plates/4; Me.Finisher+=Me.Finisher*Plates/4;
        Me.Time+=2*Plates; Me.Cool+=2*Plates; Me.Reach+=5*Plates; Me.Power+=.14f*Plates;
        Me.bPierce=Plates==PlatesFull;
        break;
    case SpireHero::Unmasked:
        if(Demon) { Me.Damage=Me.Damage*13/10; Me.Finisher=Me.Finisher*13/10; Me.Reach+=16; }
        break;
    case SpireHero::Unanswered:
        Me.Damage+=Me.Damage*Carried/8;
        // Every full run of cuts gives one hurt back.
        if(bLast&&Carried)
        {
            --Carried;
            FSpireShot S{{X+22*Face,Y-32},{10.0*Face,0},true,24,60};
            S.Kind=ESpireShot::Gust; Shots.Add(S);
            Fx.Shatter({X+26*Face,Y-32},Face,2); Sfx(ESpireSound::Smash,X,.6f,1.3f);
        }
        break;
    default: break;
    }
}
int32 ASpireController::Bear(int32 Damage)
{
    if(Hero()!=SpireHero::Unanswered) return Damage;
    if(Carried<CarryFull) { ++Carried; Label(X,Y-92,FString::Printf(TEXT("CARRIED %d"),Carried),Frost,1.9f); }
    CarryTime=CarryLength;
    if(!Bracing) return Damage;
    // Braced for it: most of the pain is put away for later.
    Bracing=0; Fx.Ring({X,Y-30},150,24,16,SpireRgb(Frost)); Sfx(ESpireSound::Freeze,X,.9f,1.2f);
    if(Carried<CarryFull) ++Carried;
    return FMath::Max(1,Damage*3/10);
}
bool ASpireController::FourSkill()
{
    const FVector2f Chest(X,Y-30);
    switch(Hero())
    {
    case SpireHero::Movement:
        Swing=0;
        if(OnBeat())
        {
            if(Notes<NotesFull) ++Notes;
            Fx.Ring(Chest,20,110,14,SpireRgb(0xfff0c0)); Label(X,Y-88,Notes==NotesFull?TEXT("FULL CHORD"):TEXT("IN TIME"),0xfff0c0,1.7f);
        }
        else { Notes=FMath::Max(0,Notes-1); Label(X,Y-88,TEXT("OFF THE BEAT"),0x8090a0,1.5f); }
        for(FSpireEnemy& E:Enemies) if(E.HP>0&&FMath::Abs(E.X-X)<92&&Gap(E,Y)<70) { bEcho=true; Hit(E,6,true,.4f); bEcho=false; }
        break;
    case SpireHero::Lifter:
        if(Plates<PlatesFull)
        {
            ++Plates;
            Label(X,Y-92,FString::Printf(TEXT("%d OF 3 PLATES"),Plates),Ember,1.9f); Fx.Sparks(Chest-FVector2f(0,30),0,12,.8f,SpireRgb(0xffd0a0));
            break;
        }
        // A full bar goes down on somebody's foot.
        Plates=0;
        Fx.Dust({X+40*Face,Y},0,22,2); Fx.Ring({X+40*Face,Y-6},20,280,16,SpireRgb(Ember)); Shake=FMath::Max(Shake,10.f); ShakeAt=FVector2f(0,10);
        Sfx(ESpireSound::Slam,X,1,.8f);
        for(FSpireEnemy& E:Enemies) if(E.HP>0&&FMath::Abs(E.X-X-40*Face)<150&&Gap(E,Y)<70) { Hit(E,46,true,1.6f); E.Wind=0; E.Stun=FMath::Max(E.Stun,E.Kind==3?16:60); }
        break;
    case SpireHero::Unmasked:
    {
        int32 Read=0;
        for(FSpireEnemy& E:Enemies)
        {
            if(E.HP<=0||E.Down||FMath::Abs(E.X-X)>400||Gap(E,Y)>210) continue;
            ++Read; E.Seen=SeenLength; E.bSeen=true;
            Fx.Ring({E.X,E.Y-(E.Kind==3?70.f:36.f)},70,16,16,SpireRgb(Claw));
            if(E.bGone) { E.bGone=false; E.Spell=E.Wind=0; E.Stun=FMath::Max(E.Stun,50); Label(E.X,E.Y-92,TEXT("FOUND"),Claw,2); }
            // A copy knows it has been recognised.
            if(E.bTwin) { bEcho=true; Hit(E,34,true,1); bEcho=false; }
        }
        Fx.Ring(Chest,30,620,26,SpireRgb(Claw,.6f));
        if(!Read) { Label(X,Y-84,TEXT("NOBODY HERE IS PRETENDING"),0xb0a0a0,1.6f); }
        break;
    }
    case SpireHero::Unanswered:
        Bracing=BraceLength; Swing=0; Vx=0;
        Fx.Ring(Chest,30,90,14,SpireRgb(Frost));
        break;
    default: return false;
    }
    return true;
}
void ASpireController::FourUltimate(bool bSecond)
{
    const FVector2f Chest(X,Y-30);
    auto Near=[this](const FSpireEnemy& E,float Wide,float Tall){ return E.HP>0&&FMath::Abs(E.X-X)<Wide&&Gap(E,Y)<Tall; };
    switch(Hero())
    {
    case SpireHero::Movement:
        for(FSpireEnemy& E:Enemies) if(Near(E,340,170)) { Hit(E,bSecond?30:22,true,1.1f); E.Stun=FMath::Max(E.Stun,E.Kind==3?12:50); }
        Fx.Ring(Chest,20,560,20,SpireRgb(bSecond?0xfff0c0:Moonlit));
        if(bSecond) { Presto=PrestoLength; Pulse=0; Notes=NotesFull; Label(X,Y-104,TEXT("PRESTO"),0xfff0c0,2.8f); if(Mixer) Mixer->Play(ESpireSound::Sonata,1.1f); }
        break;
    case SpireHero::Lifter:
        for(int32 K=0;K<9;K++) { const FVector2f At(X+(K-4)*110.f,Y-4); Fx.Dust(At,0,7,1.8f); Fx.Ring(At,10,110,12+K%3*3,SpireRgb(Ember,.7f)); }
        for(FSpireEnemy& E:Enemies) if(Near(E,520,90)) { Hit(E,58+18*Plates,true,1.9f); E.Wind=0; E.Stun=FMath::Max(E.Stun,E.Kind==3?24:80); }
        Plates=0; Shake=FMath::Max(Shake,18.f); ShakeAt=FVector2f(0,18);
        break;
    case SpireHero::Unmasked:
        for(FSpireEnemy& E:Enemies) if((E.X-X)*Face>-60&&Near(E,250,120)) Hit(E,bSecond?34:26,true,1.3f);
        for(int32 K=-1;K<=1;K++) Fx.Beam({X+20*Face,Y-74+K*20.f},{X+230*Face,Y-14+K*20.f},6,14,SpireRgb(K?Claw:0xffffff));
        if(bSecond) { Demon=DemonLength; DemonHP=HP; Label(X,Y-104,TEXT("NOBODY'S MIRROR"),Claw,2.5f); }
        break;
    case SpireHero::Unanswered:
    {
        const float Wide=200+50.f*Carried;
        for(FSpireEnemy& E:Enemies) if(Near(E,Wide,190))
        {
            Hit(E,34+17*Carried,true,1.5f);
            E.Chill=FMath::Max(E.Chill,2); E.ChillTime=FMath::Max(E.ChillTime,180);
        }
        for(int32 K=0;K<4+3*Carried;K++) Fx.Shatter(Chest+FVector2f(FMath::FRandRange(-.8f,.8f)*Wide,FMath::FRandRange(-70.f,20.f)),K%2?1:-1,2);
        Fx.Ring(Chest,20,Wide*2,22,SpireRgb(Frost));
        if(Carried==CarryFull)
        {
            // For two seconds nobody says anything.
            Label(X,Y-108,TEXT("SILENCE"),0xffffff,2.8f);
            for(FSpireEnemy& E:Enemies) if(Near(E,760,360)) { E.Wind=E.Spell=0; E.bGone=false; E.Stun=FMath::Max(E.Stun,E.Kind==3?60:120); }
            for(FSpireShot& S:Shots) if(!S.Friendly) S.Life=0;
        }
        Carried=CarryTime=0;
        break;
    }
    default: break;
    }
}
void ASpireController::FourLanded(FSpireEnemy& E,int32 Damage)
{
    if(Hero()==SpireHero::Movement&&bInTime&&Swing)
    {
        const FVector2f From(E.X,E.Y-34);
        bEcho=true;
        // The closing cut plays every note that is waiting.
        if(Combo==2&&Notes)
        {
            const int32 Chord=8*Notes;
            for(FSpireEnemy& O:Enemies) if(O.HP>0&&FMath::Abs(O.X-E.X)<230&&FMath::Abs(O.Y-E.Y)<110) { Fx.Beam({O.X,O.Y-170},{O.X,O.Y-20},8,14,SpireRgb(Moonlit)); Hit(O,Chord,true,.9f); }
            Fx.Ring(From,20,460,20,SpireRgb(0xfff0c0)); Sfx(ESpireSound::SkillMovement,E.X,1.2f,.75f);
            if(!Presto) Notes=0;
        }
        else if(Presto)
        {
            int32 Best=-1; float Close=300;
            for(int32 I=0;I<Enemies.Num();I++) { const FSpireEnemy& O=Enemies[I]; const float D=FMath::Abs(O.X-E.X)+FMath::Abs(O.Y-E.Y); if(&O!=&E&&O.HP>0&&D<Close) { Close=D; Best=I; } }
            if(Best>=0) { Fx.Beam(From,{Enemies[Best].X,Enemies[Best].Y-34},4,12,SpireRgb(Moonlit)); Hit(Enemies[Best],12,true,.5f); }
        }
        bEcho=false;
    }
}
void ASpireController::StepFour()
{
    if(Hero()==SpireHero::Movement) { KeepTime(); if(Presto&&!--Presto) Notes=0; }
    for(FSpireEnemy& E:Enemies) if(E.Seen) --E.Seen;
    if(Demon)
    {
        --Demon;
        // Nothing heals and nothing lingers while the wings are open.
        DemonHP=FMath::Min(DemonHP,HP); HP=DemonHP; Hurting=0;
        if(Ticks%4==0) Fx.Sparks({X-10*Face,Y-40},-Face,2,.6f,SpireRgb(Claw));
        if(!Demon) { Label(X,Y-92,TEXT("MASK OFF, STILL ME"),0xffc0a0,1.8f); Fx.Ring({X,Y-30},30,200,18,SpireRgb(Claw)); }
    }
    if(Bracing) { --Bracing; Vx*=.4f; }
    if(Carried&&CarryTime&&!--CarryTime) { --Carried; CarryTime=120; Fx.Smoke({X,Y-50},0,3,SpireRgb(Frost,.5f)); }
}
void ASpireController::ResetFour() { Notes=Plates=Carried=CarryTime=Bracing=Demon=Presto=0; Pulse=0; }

void ASpireHUD::DrawFour(FSpirePainter& P,const ASpireController& A,FVector2f At,float Time)
{
    const FVector2f Chest=At+FVector2f(0,-32);
    if(A.Hero()==SpireHero::Movement&&A.Phase==ESpirePhase::Run&&!A.Ulting)
    {
        // A ring closes on the hero and arrives exactly on the beat.
        const float Off=FMath::Min(A.Pulse,1-A.Pulse), Lit=FMath::Max(0.f,1-Off*5);
        P.Arc(Chest,30+44*(1-A.Pulse),2.4f,0,360,1,SpireRgb(Moonlit,.18f+.5f*A.Pulse),SpireRgb(Moonlit,.18f+.5f*A.Pulse));
        P.Arc(Chest,30,2.4f+2*Lit,0,360,1,SpireRgb(Lit>0?0xfff0c0:Moonlit,.3f+.6f*Lit),SpireRgb(Lit>0?0xfff0c0:Moonlit,.3f+.6f*Lit));
        for(int32 I=0;I<A.Notes;I++)
        {
            const float Q=Time*1.6f+I*6.2832f/FMath::Max(1,A.Notes);
            const FVector2f N=Chest+FVector2f(FMath::Cos(Q)*46,FMath::Sin(Q)*20-10);
            P.Soft(Art.Disc,N,FVector2f(9,7),SpireRgb(0xfff0c0),0,false); P.Rect(N.X+3,N.Y-13,2,13,SpireRgb(0xfff0c0)); P.Rect(N.X+3,N.Y-13,6,3,SpireRgb(0xfff0c0));
        }
    }
    if(A.Demon) { P.Soft(Art.Glow,Chest,FVector2f(230,210),SpireRgb(Claw,.5f+.15f*FMath::Sin(Time*11))); P.Soft(Art.Hoop,Chest,FVector2f(1,1)*(150+10*FMath::Sin(Time*7)),SpireRgb(Claw,.35f)); }
    if(A.Bracing) P.Arc(Chest,46,5,0,360*float(A.Bracing)/A.BraceLength,1,SpireRgb(Frost,.9f),SpireRgb(0xffffff,.9f));
    for(int32 I=0;I<A.Carried;I++)
    {
        const FVector2f N=At+FVector2f((I-(A.Carried-1)*.5f)*15,-84+3*FMath::Sin(Time*3+I));
        P.Soft(Art.Glow,N,FVector2f(30,30),SpireRgb(Frost,.7f)); P.Line(N-FVector2f(0,8),N,2,6,SpireRgb(0xffffff),SpireRgb(Frost)); P.Line(N,N+FVector2f(0,8),6,1,SpireRgb(Frost),SpireRgb(Frost));
    }
}
void ASpireHUD::DrawFourStatus(FSpirePainter& P,const ASpireController& A,float Time)
{
    auto Pips=[&](const TCHAR* Name,int32 Have,int32 Full,uint32 Tone,float X0)
    {
        P.Text(Name,26,62,SpireRgb(Have?0xffffff:0x7a8890),1.4f);
        for(int32 I=0;I<Full;I++) P.Rect(X0+I*13,64,10,9,I<Have?SpireRgb(Tone):SpireRgb(0x2a3640,.9f));
    };
    auto Clock=[&](const TCHAR* Name,float K,uint32 Tone)
    {
        P.Text(Name,480,124,SpireRgb(Tone,.75f+.25f*FMath::Sin(Time*8)),2.2f,.5f);
        P.Rect(390,144,180,5,SpireRgb(0x0a121e,.8f)); P.Rect(390,144,180*K,5,SpireRgb(Tone));
    };
    switch(A.Hero())
    {
    case SpireHero::Movement: Pips(TEXT("NOTES"),A.Notes,A.NotesFull,0xfff0c0,72); if(A.Presto) Clock(TEXT("PRESTO"),float(A.Presto)/A.PrestoLength,Moonlit); break;
    case SpireHero::Lifter: Pips(TEXT("PLATES"),A.Plates,A.PlatesFull,Ember,80); break;
    case SpireHero::Unmasked: if(A.Demon) Clock(TEXT("NOBODY'S MIRROR"),float(A.Demon)/A.DemonLength,Claw); break;
    case SpireHero::Unanswered: Pips(TEXT("CARRIED"),A.Carried,A.CarryFull,Frost,90); break;
    default: break;
    }
}
bool ASpireHUD::DrawFourPower(FSpirePainter& P,int32 Who,bool bUltimate,FVector2f At,float S,uint32 Tint,float Alpha)
{
    const uint32 Tone=Tint==0xffffff?SpireHeroInfo(Who).Tone:Tint;
    const FLinearColor Ink=SpireRgb(Tint,Alpha), Own=SpireRgb(Tone,Alpha);
    auto Cut=[&](float X0,float Y0,float X1,float Y1,float W0,float W1,const FLinearColor& C){ P.Line(At+FVector2f(X0,Y0)*S,At+FVector2f(X1,Y1)*S,W0*S,W1*S,C,C); };
    switch(Who)
    {
    case SpireHero::Movement:
        if(bUltimate) { for(int32 I=0;I<5;I++) Cut(-.36f+I*.18f,.34f,-.36f+I*.18f,-.02f,.13f,.13f,Ink); for(int32 I=0;I<4;I++) if(I!=2) Cut(-.27f+I*.18f,.16f,-.27f+I*.18f,-.04f,.08f,.08f,Own); P.Arc(At-FVector2f(0,.12f*S),.26f*S,.07f*S,180,360,1,Own,Own); return true; }
        P.Soft(Art.Disc,At+FVector2f(-.17f,.22f)*S,FVector2f(.24f,.19f)*S,Ink,0,false); P.Soft(Art.Disc,At+FVector2f(.19f,.14f)*S,FVector2f(.24f,.19f)*S,Ink,0,false);
        Cut(-.07f,.2f,-.07f,-.28f,.06f,.06f,Ink); Cut(.29f,.12f,.29f,-.36f,.06f,.06f,Ink); Cut(-.09f,-.27f,.31f,-.35f,.12f,.12f,Own); return true;
    case SpireHero::Lifter:
        if(bUltimate) { Cut(-.36f,-.14f,.36f,-.14f,.06f,.06f,Ink); for(const float Q:{-1.f,1.f}) { Cut(Q*.26f,-.32f,Q*.26f,.04f,.12f,.12f,Own); Cut(Q*.08f,.2f,Q*.36f,.34f,.05f,.02f,Own); } Cut(0,.08f,0,.34f,.09f,.02f,Ink); return true; }
        Cut(-.4f,0,.4f,0,.06f,.06f,Ink); for(const float Q:{-1.f,1.f}) { Cut(Q*.2f,-.28f,Q*.2f,.28f,.1f,.1f,Own); Cut(Q*.31f,-.18f,Q*.31f,.18f,.08f,.08f,Ink); } return true;
    case SpireHero::Unmasked:
        if(bUltimate) { for(const float Q:{-1.f,1.f}) { Cut(Q*.05f,.2f,Q*.4f,-.3f,.1f,.03f,Own); Cut(Q*.14f,.12f,Q*.4f,.02f,.09f,.02f,Own); Cut(Q*.05f,-.06f,Q*.13f,-.34f,.1f,.02f,Ink); } Cut(0,-.08f,0,.34f,.14f,.04f,Ink); return true; }
        P.Arc(At+FVector2f(0,.2f)*S,.42f*S,.07f*S,212,328,1,Ink,Ink); P.Arc(At-FVector2f(0,.2f)*S,.42f*S,.07f*S,32,148,1,Ink,Ink); Cut(0,-.16f,0,.16f,.09f,.09f,Own); return true;
    case SpireHero::Unanswered:
        if(bUltimate) { for(int32 I=0;I<6;I++) { const float Q=I*1.0472f; Cut(FMath::Cos(Q)*.08f,FMath::Sin(Q)*.08f,FMath::Cos(Q)*.42f,FMath::Sin(Q)*.42f,.13f,.02f,I%2?Ink:Own); } return true; }
        for(const float Q:{-1.f,1.f}) { Cut(Q*.34f,-.2f,Q*.34f,.24f,.06f,.06f,Ink); Cut(-.36f,Q*.22f,.36f,Q*.22f,.06f,.06f,Ink); } Cut(-.32f,-.18f,0,.05f,.06f,.06f,Own); Cut(.32f,-.18f,0,.05f,.06f,.06f,Own); return true;
    default: return false;
    }
}
