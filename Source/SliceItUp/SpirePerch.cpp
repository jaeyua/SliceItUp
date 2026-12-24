#include "Spire.h"
#include "SpirePaint.h"

// Ledges are for moving through, not for waiting on: foes climb up after the player, and guardians strike them there.

void ASpireController::StepPerched()
{
    // Hopping on the spot does not count as leaving.
    if(!bGround) return;
    if(Y<FloorOf(TierAt(Y))-40) ++Perched; else Perched=0;
}
bool ASpireController::Ledge(float PX,float PY,float& Left,float& Right) const
{
    const int32 Tier=TierAt(PY);
    if(FMath::Abs(PY-FloorOf(Tier))<4) { Span(Tier,PX,Left,Right); KeepInFight(PX,Left,Right); return true; }
    for(const FVector& Q:Platforms)
    {
        if(FMath::Abs(float(Q.Y)-PY)>3||PX<Q.X-14||PX>Q.X+Q.Z+14) continue;
        const float Edge=FMath::Min(14.f,float(Q.Z)*.25f);
        Left=Q.X+Edge; Right=Q.X+Q.Z-Edge;
        return true;
    }
    return false;
}
void ASpireController::KeepInFight(float At,float& Left,float& Right) const
{
    for(const FSpireFight& F:Fights) if(F.State==1&&At>=F.A&&At<=F.B) { Left=FMath::Max(Left,F.A+24); Right=FMath::Min(Right,F.B-24); }
}
void ASpireController::AnswerPerch(FSpireEnemy& E)
{
    // Every guardian has an answer to a player who will not come down, and it takes turns between three.
    // Side rooms lie far beyond the gate; nobody in one is standing over the guardian.
    if(RoomA>0) return;
    const bool bHurt=E.HP<E.Max/2;
    if(E.Bored) { --E.Bored; }
    // Struck from up there, or stood over, it knows; and it answers whoever has hurt it wherever they stand.
    const bool bSame=TierAt(Y)==TierAt(E.Y), bStruck=E.HP<E.Max;
    if(Perched>=40&&bSame&&(X>E.Left-30||bStruck||FMath::Abs(X-E.X)<760)) E.bSeen=true;
    if(Perched<40||!E.bSeen||FMath::Abs(X-E.X)>1300||(!bSame&&!(bStruck&&FMath::Abs(Y-E.Y)<420))) return;
    if(E.Bored) return;
    const int32 Wait=bHurt?38:46, Damage=14+Bite();
    float L=X-40,R=X+40;
    Ledge(X,Y,L,R);
    switch(E.Answers++%3)
    {
    case 0:
        AddLate({X,Y},76,Damage,Wait,false);
        break;
    case 1:
    {
        // Rolls along the ledge from one end to the other; the far end is safe first, the near end last.
        const bool bLeft=X-L<R-X;
        for(int32 I=0;I<3;I++) AddLate({FMath::Lerp(bLeft?L:R,bLeft?R:L,I*.5f),Y},FMath::Max(46.f,(R-L)*.3f),Damage,Wait+I*13,false);
        break;
    }
    default:
        // Where they are, and then where they are heading.
        AddLate({X,Y},64,Damage,Wait,false);
        AddLate({FMath::Clamp(X+Vx*26,L,R),Y},64,Damage,Wait+26,false);
        break;
    }
    E.Bored=bHurt?76:98;
    // The body shows it too: the same wind-up as a blow, timed to land together.
    if(E.Look!=2&&!E.Wind&&!E.Spell&&!E.Rush&&!E.Act) { E.Wind=E.Long=Wait; E.Face=X>=E.X?1:-1; }
    Fx.Beam({E.X,E.Y-90},{X,Y-6},4,20,SpireRgb(0xff7a4a)); Fx.Flash({E.X,E.Y-90},150,12,SpireRgb(0xff7a4a));
    Sfx(ESpireSound::Alert,E.X,1.1f,.7f);
}
bool ASpireController::StepLeap(FSpireEnemy& E,float DX,float DY,bool bMayRise)
{
    using namespace SpireSpecial;
    if(E.Kind==3) { AnswerPerch(E); return false; }
    if(E.Leap)
    {
        --E.Leap;
        const int32 Air=LeapLength-LeapCrouch;
        E.Face=E.ToX>=E.FromX?1:-1;
        if(E.Leap>=Air) { if(E.Leap==Air) { Fx.Dust({E.X,E.Y},0,8,1.1f); Sfx(ESpireSound::Swing,E.X,.7f,.7f); } E.FromX=E.X; return true; }
        const float K=1-float(E.Leap)/Air, Up=E.ToY<E.FromY?64.f:34.f;
        E.X=FMath::Lerp(E.FromX,E.ToX,K); E.Y=FMath::Lerp(E.FromY,E.ToY,K)-Up*4*K*(1-K);
        if(E.Leap) return true;
        E.X=E.ToX; E.Y=E.Home=E.ToY; E.Rise=0; E.bAloft=false; E.Bored=0;
        E.bPerch=E.ToY<E.FloorY-4;
        if(E.bPerch) Ledge(E.X,E.Y,E.Left,E.Right); else { E.Left=E.FloorL; E.Right=E.FloorR; }
        E.Cool=FMath::Max(E.Cool,16); Fx.Dust({E.X,E.Y},0,8,1.1f); Sfx(ESpireSound::Land,E.X,.8f,.9f);
        return true;
    }
    if(E.Wind||E.Spell||E.Rush||E.Recover||E.bAloft||E.bTwin||(E.Kind==1&&!E.Look&&!E.Special)||Rooted(E)) return false;
    if(E.Special&&E.Special!=Doorman&&E.Special!=Clapper&&E.Special!=Kettle) return false;
    auto Go=[&](float ToX,float ToY)
    {
        E.Leap=LeapLength; E.FromX=E.X; E.FromY=E.Y; E.ToX=ToX; E.ToY=ToY; E.Bored=0;
        Sfx(ESpireSound::Alert,E.X,.7f,1.3f);
    };
    if(E.bPerch)
    {
        // Nobody left up here: back down where it belongs.
        if(FMath::Abs(DY)<40||!bGround) { E.Bored=0; return false; }
        if(++E.Bored>26) { Go(FMath::Clamp(E.X+FMath::Clamp(DX,-90.f,90.f),E.FloorL,E.FloorR),E.FloorY); return true; }
        return false;
    }
    if(!bMayRise||!bGround||!E.bSeen||Perched<48||DY>-44||DY<-330||FMath::Abs(DX)>300) return false;
    // Two at a time, so there is always a way off.
    int32 Up=0;
    for(const FSpireEnemy& O:Enemies) Up+=O.HP>0&&(O.bPerch||O.Leap>0);
    if(Up>=2) return false;
    float L=0,R=0;
    if(!Ledge(X,Y,L,R)) return false;
    float To=FMath::Clamp(X+(DX>0?-66.f:66.f),L,R);
    if(FMath::Abs(To-X)<40) To=X-L>R-X?L:R;
    if(To<E.Left-60||To>E.Right+60) return false;
    E.FloorL=E.Left; E.FloorR=E.Right; E.FloorY=E.Y;
    Go(To,Y);
    return true;
}
