#include "SpireGuardian.h"
#include "Spire.h"
#include "SpirePaint.h"
#include "SpireGuardMoves.inl"

// Guardians: every one picks from a list of moves by where the player stands, strings them together in later phases,
// and leaves an opening after each string. The first few places play their moves slower.

namespace
{
    using namespace SpireMoveKind;
    // The Warden has no pictures of its own for these; it winds up and strikes with the ones it has.
    const FSpireMove WardenMoves[]={
        {0,1,Slash,78,2,{34,58,0,0},138,40,{-1,0,0}},
        {0,1,Slam,84,1,{56,0,0,0},150,40,{-1,0,0}},
        {0,1,Thrust,62,1,{38,0,0,0},130,40,{-1,0,0}},
        {0,2,Ring,86,1,{52,0,0,0},150,150,{-1,0,0}},
        {0,2,Slash,104,3,{30,50,78,0},138,40,{-1,0,0}},
    };
    constexpr int32 WardenCount=int32(sizeof(WardenMoves)/sizeof(WardenMoves[0]));
    constexpr int32 PackedCount=int32(sizeof(GuardMoves)/sizeof(GuardMoves[0]));
    bool Far(int32 Kind) { return Kind==Rain||Kind==Orbs||Kind==Spikes||Kind==Wall||Kind==Beam||Kind==Blink; }
}
const FSpireMove& SpireMove(int32 Which)
{
    const int32 I=FMath::Clamp(Which-1,0,WardenCount+PackedCount-1);
    return I<WardenCount?WardenMoves[I]:GuardMoves[I-WardenCount];
}
int32 SpireMoveCount() { return WardenCount+PackedCount; }

int32 ASpireController::ActTick(const FSpireEnemy& E,int32 Tick) const
{
    // Gentle at first: a sixth slower on the first floors, at full speed from the fifth.
    return FMath::RoundToInt(Tick*(Depth<3?1.2f:Depth<5?1.1f:1.f));
}
int32 ASpireController::PickMove(const FSpireEnemy& E,float DX) const
{
    const float Off=FMath::Abs(DX);
    float Odds[24]; int32 Which[24], Have=0; float Sum=0;
    for(int32 I=1;I<=SpireMoveCount()&&Have<24;I++)
    {
        const FSpireMove& M=SpireMove(I);
        if(M.Place!=E.Look||M.Phase>E.Stage||I==E.LastAct||BarsLate(E,M)) continue;
        float W=1;
        const bool bFar=Far(M.Kind);
        if(Off>300) W=bFar?3.f:M.Kind==SpireMoveKind::Thrust||M.Kind==SpireMoveKind::Slam?1.4f:0.f;
        else if(Off>M.Ahead+30.f) W=bFar?1.6f:M.Kind==SpireMoveKind::Thrust?2.6f:M.Kind==SpireMoveKind::Slam?1.6f:.15f;
        else W=bFar?.35f:M.Kind==SpireMoveKind::Ring||M.Kind==SpireMoveKind::Spin?1.2f:1.5f;
        // Someone who just rolled past gets an answer meant for them.
        if(E.Swap) W*=M.Kind==SpireMoveKind::Back?7.f:M.Kind==SpireMoveKind::Spin||M.Kind==SpireMoveKind::Ring?2.2f:1.f;
        else if(M.Kind==SpireMoveKind::Back) W=0;
        if(M.Kind==SpireMoveKind::Charge) W=E.Fury?0.f:.7f;
        if(M.Phase==E.Stage&&E.Stage>1) W*=1.6f;
        if(I==E.OldAct) W*=.3f;
        if(W<=0) continue;
        Which[Have]=I; Odds[Have++]=W; Sum+=W;
    }
    float Roll01=FMath::FRandRange(0.f,FMath::Max(Sum,.001f));
    for(int32 I=0;I<Have;I++) { Roll01-=Odds[I]; if(Roll01<=0) return Which[I]; }
    return Have?Which[Have-1]:0;
}
void ASpireController::BeginMove(FSpireEnemy& E,int32 Which,float DX)
{
    const FSpireMove& M=SpireMove(Which);
    E.Act=Which; E.ActAt=0; E.OldAct=E.LastAct; E.LastAct=Which; E.Aim=E.X;
    E.Face=(DX>=0?1:-1)*(M.Kind==SpireMoveKind::Back?-1:1);
    BeginLate(E,M);
    Sfx(ESpireSound::Alert,E.X,.75f,M.Kind==SpireMoveKind::Charge?.45f:Far(M.Kind)?.8f:.62f);
}
void ASpireController::NextStage(FSpireEnemy& E)
{
    ++E.Stage; E.Act=0; E.Chain=0; E.Wind=0; E.Spell=0; E.Cool=46; E.LastAct=0; E.Fury=FuryLength;
    const FLinearColor Tone=SpireRgb(E.Look?SpireRealmInfo(E.Look).Tone:0xff7a4a);
    for(FSpireShot& S:Shots) if(!S.Friendly) S.Life=0;
    for(FSpireLate& L:Lates) if(!L.bFriendly) L.Time=1000000;
    Lates.RemoveAll([](const FSpireLate& L){ return L.Time>900000; });
    // Pushes, but does not hurt.
    if(FMath::Abs(X-E.X)<190&&FMath::Abs(Y-E.Y)<130) { V=-5; bGround=false; Safe=FMath::Max(Safe,30); }
    Freeze=FMath::Max(Freeze,10); Shake=FMath::Max(Shake,13.f);
    Fx.Ring({E.X,E.Y-70},30,520,26,Tone); Fx.Ring({E.X,E.Y-70},20,300,18,Tone); Fx.Flash({E.X,E.Y-70},420,18,Tone); Fx.Sparks({E.X,E.Y-70},0,34,1.5f,Tone); Fx.Dust({E.X,E.Y},0,20,2);
    Label(E.X,E.Y-210,E.Stage>2?TEXT("ONE LAST BREATH"):TEXT("THE FIGHT TURNS"),0xffd0a0,2.4f);
    Sfx(ESpireSound::BossSlam,E.X,1.2f,.6f);
    TurnLate(E);
}
bool ASpireController::InReach(const FSpireEnemy& E,float Ahead,float Behind,float Up) const
{
    const float D=(X-E.X)*E.Face;
    return D<Ahead&&D>-Behind&&FMath::Abs(Y-E.Y)<Up;
}
void ASpireController::LandMove(FSpireEnemy& E,const FSpireMove& M,int32 Hit01)
{
    if(LandLate(E,M,Hit01)) return;
    const int32 Light=11+Bite(), Heavy=17+Bite(), Blowed=M.Hits>1?Light:Heavy;
    const FLinearColor Tone=SpireRgb(E.Look?SpireRealmInfo(E.Look).Tone:0xff7a4a);
    const float Front=E.X+M.Ahead*.7f*E.Face, Floor=E.Y;
    auto Send=[&](ESpireShot Kind,FVector2D From,FVector2D Speed,int32 Damage,int32 Life){ FSpireShot S{From,Speed,false,Damage,Life}; S.Kind=Kind; Shots.Add(S); };
    auto Slammed=[&](float AtX,float Size){ Shake=FMath::Max(Shake,9.f); ShakeAt=FVector2f(0,9); Fx.Dust({AtX,Floor-2},0,18,1.8f); Fx.Sparks({AtX,Floor-4},0,20,1,Tone); Fx.Ring({AtX,Floor-4},20,Size*2,14,Tone); Fx.Flash({AtX,Floor-4},180,9,Tone); Sfx(ESpireSound::BossSlam,AtX,1,1); };
    const bool bBody=!Far(M.Kind)&&M.Kind!=SpireMoveKind::Charge;
    if(bBody&&M.Kind!=SpireMoveKind::Slam&&M.Kind!=SpireMoveKind::Ring) { Sfx(ESpireSound::Swing,E.X,1,.75f+.08f*Hit01); Shake=FMath::Max(Shake,4.f); }
    switch(M.Kind)
    {
    case SpireMoveKind::Slash: if(InReach(E,M.Ahead,20,104)) Hurt(Blowed,&E); break;
    case SpireMoveKind::Low: Fx.Dust({Front,Floor-2},E.Face,12,1.3f); if(InReach(E,M.Ahead,24,30)) Hurt(Blowed,&E); break;
    case SpireMoveKind::Slam: Slammed(Front,M.Ahead*.62f); if(FMath::Abs(X-Front)<M.Ahead*.62f&&FMath::Abs(Y-Floor)<92) Hurt(Blowed,&E); break;
    case SpireMoveKind::Thrust: Fx.Dust({E.X,Floor-2},-E.Face,8,1.2f); if(InReach(E,M.Ahead,20,78)) Hurt(Blowed,&E); break;
    case SpireMoveKind::Spin: Fx.Ring({E.X,Floor-50},30,M.Ahead*1.9f,12,Tone); if(InReach(E,M.Ahead,FMath::Max<float>(M.Behind,M.Ahead*.85f),96)) Hurt(Blowed,&E); break;
    case SpireMoveKind::Back: if(InReach(E,60,M.Behind+30.f,96)) Hurt(Blowed,&E); break;
    case SpireMoveKind::Ring:
        Slammed(E.X,150);
        if(FMath::Abs(X-E.X)<150&&FMath::Abs(Y-Floor)<120) Hurt(Heavy,&E);
        for(const int32 S:{-1,1}) Send(ESpireShot::Wave,{E.X+S*120.,Floor-12.},{S*(E.Stage>2?6.2:5.2),0},Light,130);
        break;
    case SpireMoveKind::Rain:
    {
        // Lands on the player first, then to either side in turn: there is always a way out between two of them.
        float L=E.Left,R=E.Right; KeepInFight(E.X,L,R);
        const int32 Many=E.Stage>2?5:E.Stage>1?4:3;
        const float Lead=X+Vx*14, Base=FloorOf(TierAt(Y));
        for(int32 I=0;I<Many;I++) AddLate({FMath::Clamp(Lead+(I%2?1:-1)*((I+1)/2)*142.f,L,R),Base},56,Light+2,44+I*11,false);
        Fx.Flash({E.X,Floor-150},260,12,Tone); Sfx(ESpireSound::Cast,E.X,1,.6f);
        break;
    }
    case SpireMoveKind::Orbs:
    {
        const FVector2D From(E.X+M.Ahead*.55f*E.Face,Floor-74);
        const FVector2D Way=(FVector2D(X,Y-26)-From).GetSafeNormal();
        const int32 Many=E.Stage>1?3:2;
        for(int32 I=0;I<Many;I++) { const double Turn=(I-(Many-1)*.5)*.24; Send(ESpireShot::Orb,From,FVector2D(Way.X-Way.Y*Turn,Way.Y+Way.X*Turn)*5.2,Light,150); }
        Fx.Flash(FVector2f(From),150,10,Tone); Sfx(ESpireSound::Cast,E.X,1,.8f);
        break;
    }
    case SpireMoveKind::Repeat:
        if(InReach(E,M.Ahead,20,96)) Hurt(Blowed,&E);
        // The same blow again, where it fell, a moment later.
        AddLate({Front,Floor},M.Ahead*.55f,Light,46,false);
        break;
    case SpireMoveKind::Spikes:
    {
        const int32 Many=E.Stage>2?6:5;
        for(int32 I=0;I<Many;I++) { const float At=E.X+(110.f+I*96)*E.Face; if(At>E.Left-20&&At<E.Right+20) AddLate({At,Floor},44,Light+2,16+I*9,false); }
        Sfx(ESpireSound::BossSlam,E.X,.8f,1.3f); Shake=FMath::Max(Shake,6.f);
        break;
    }
    case SpireMoveKind::Wall:
        for(int32 I=0;I<(E.Stage>1?2:1);I++) Send(ESpireShot::Wave,{E.X+(M.Ahead*.6-I*210.)*E.Face,Floor-12.},{4.6*E.Face,0},Light+2,170);
        Sfx(ESpireSound::BossSlam,E.X,.9f,.9f); Shake=FMath::Max(Shake,6.f);
        break;
    case SpireMoveKind::Charge:
        E.Fury=FuryLength; Slammed(E.X,130);
        if(FMath::Abs(X-E.X)<130&&FMath::Abs(Y-Floor)<110) Hurt(Light,&E);
        break;
    case SpireMoveKind::Blink:
        // The far side of the player, shown by the ring that opened when the move began.
        Fx.Smoke({E.X,Floor-50},0,16,Tone); E.X=E.OldX=E.Aim; E.Face=X>=E.X?1:-1;
        Fx.Smoke({E.X,Floor-50},0,16,Tone); Fx.Ring({E.X,Floor-50},150,20,14,Tone); Sfx(ESpireSound::Snip,E.X,1,.7f);
        break;
    case SpireMoveKind::Beam:
        Fx.Beam({E.X+60.f*E.Face,Floor-46},{E.X+720.f*E.Face,Floor-46},13,18,Tone); Shake=FMath::Max(Shake,8.f); Sfx(ESpireSound::BossSlam,E.X,.9f,1.5f);
        if((X-E.X)*E.Face>0&&(X-E.X)*E.Face<720&&Y>Floor-52&&Y<Floor+20) Hurt(Heavy,&E);
        break;
    default: break;
    }
    // A blow that missed leaves no doubt about where it went.
    if(M.Clip[0]<0) E.Recover=12;
}
bool ASpireController::StepGuardian(FSpireEnemy& E,float DX,float DY)
{
    if(E.Kind!=3||E.Charm) return false;
    if(E.Fury) --E.Fury;
    if(E.Swap) --E.Swap;
    const int32 Side=DX>=0?1:-1;
    if(E.Side&&E.Side!=Side&&FMath::Abs(DX)<170) E.Swap=40;
    E.Side=Side;
    // Places one to six have two phases, the later ones three.
    const int32 Stages=E.Look>SpireRealm::Laundry?3:2;
    if(E.Stage<Stages&&!E.Down&&E.HP>0&&E.HP<E.Max*(1.f-float(E.Stage)/Stages)) { NextStage(E); return true; }
    StepLateRules(E);
    if(E.Act)
    {
        const FSpireMove& M=SpireMove(E.Act);
        ++E.ActAt;
        for(int32 I=0;I<M.Hits;I++)
        {
            const int32 At=ActTick(E,M.At[I]);
            // Turns with the player until shortly before the blow, then is committed to it.
            if(I==0&&E.ActAt<At-14&&M.Kind!=SpireMoveKind::Back&&M.Kind!=SpireMoveKind::Beam) E.Face=Side;
            if(M.Kind==SpireMoveKind::Blink&&E.ActAt==FMath::Max(1,At-26))
            {
                float L=E.Left,R=E.Right; KeepInFight(E.X,L,R);
                E.Aim=X+Side*130.f; if(E.Aim<L||E.Aim>R) E.Aim=X-Side*130.f;
                E.Aim=FMath::Clamp(E.Aim,L,R); Fx.Ring({E.Aim,E.Y-50},20,150,26,SpireRgb(SpireRealmInfo(E.Look).Tone));
            }
            if(E.ActAt<At&&E.ActAt>=At-14)
            {
                // The step or leap that goes with it.
                const float Gap=(X-E.X)*E.Face-M.Ahead*.6f;
                const float Most=M.Kind==SpireMoveKind::Thrust?13.f:M.Kind==SpireMoveKind::Slam?(I?6.f:15.f):M.Kind==SpireMoveKind::Slash||M.Kind==SpireMoveKind::Repeat?4.5f:M.Kind==SpireMoveKind::Spin?4.f:0.f;
                const float Go=FMath::Clamp(Gap,0.f,Most);
                E.X=FMath::Clamp(E.X+E.Face*Go,E.Left,E.Right); E.Walk+=Go;
                if(I&&E.ActAt==At-13&&M.Kind!=SpireMoveKind::Back) E.Face=Side;
            }
            if(E.ActAt==At) { LandMove(E,M,I); if(!E.Act) return true; }
        }
        if(E.ActAt<ActTick(E,M.Length)) return true;
        E.Act=0; ++E.Chain;
        // Later phases string moves together; a string always ends in an opening.
        const int32 Most=E.Stage+(M.Kind==SpireMoveKind::Blink?1:0);
        const bool bAgain=E.Chain<Most&&(M.Kind==SpireMoveKind::Blink||FMath::RandHelper(100)<(E.Stage>2?66:52));
        if(bAgain) { const int32 Next=PickMove(E,DX); if(Next) { BeginMove(E,Next,DX); return true; } }
        const int32 Rest=(Depth<3?62:Depth<5?52:44)+E.Chain*8;
        E.Cool=E.Fury?Rest*2/3:Rest; E.Chain=0;
        return true;
    }
    if(E.Cool||E.Wind||E.Spell||E.Recover||E.Rush||E.Down||FMath::Abs(DX)>Sight(600)||FMath::Abs(DY)>300) return false;
    // Every so often the older trick of the house.
    if(E.Look<=SpireRealm::Laundry&&++E.Beat%4==0) return false;
    if(!E.bSeen) return false;
    const int32 Next=PickMove(E,DX);
    if(!Next) return false;
    BeginMove(E,Next,DX);
    return true;
}
