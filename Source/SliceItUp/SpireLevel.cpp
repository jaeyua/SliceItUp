#include "Spire.h"
#include "SpirePaint.h"

// One run is three storeys deep: rooftops, the hall and the caves below it, joined by climbing
// shafts. Rockfalls close some stretches, so the way to the Warden changes from run to run.

float ASpireController::FloorOf(int32 Tier) { return Floor0+Tier*Storey; }

int32 ASpireController::TierAt(float AtY)
{
    return FMath::Clamp(FMath::CeilToInt((AtY-Floor0-1)/Storey),-1,1);
}
const FSpireShaft* ASpireController::ShaftAt(float AtX,int32 Tier,float Margin) const
{
    for(const FSpireShaft& S:Shafts) if(S.Tier==Tier&&AtX>S.A-Margin&&AtX<S.B+Margin) return &S;
    return nullptr;
}
bool ASpireController::InRock(float AtX,float AtY) const
{
    const int32 Tier=TierAt(AtY);
    for(const FSpireBlock& B:Blocks) if(B.Tier==Tier&&AtX>B.A&&AtX<B.B) return true;
    for(const FSpirePost& P:Posts) if(AtX>P.A&&AtX<P.B&&AtY>P.Top+4) return true;
    return false;
}
float ASpireController::ChainAt(float AtX,float AtY,float Reach) const
{
    for(const FSpireShaft& S:Shafts)
    {
        if(AtY<FloorOf(S.Tier)-1||AtY>FloorOf(S.Tier+1)+1) continue;
        for(const float C:{S.A+ChainInset,S.B-ChainInset}) if(FMath::Abs(AtX-C)<Reach) return C;
    }
    return 0;
}
bool ASpireController::Climb(int32 Dir,bool bUp,bool bDown)
{
    if(LetGo) --LetGo;
    if(!OnChain)
    {
        if(LetGo||bUp==bDown||Roll||Dash||bDive||Hurting) return false;
        const float C=ChainAt(X,Y,bGround?40.f:26.f);
        const int32 Tier=TierAt(Y);
        const bool bEdge=bGround&&FMath::Abs(Y-FloorOf(Tier))<2;
        // From a floor, up needs a chain hanging overhead and down one hanging below.
        if(!C||(bDown&&!(bEdge&&ShaftAt(C,Tier,0)))||(bUp&&bEdge&&!(Tier>-1&&ShaftAt(C,Tier-1,0)))) return false;
        OnChain=C; bGround=false; JumpBuffer=0; Slip=0;
        if(bEdge) Y+=bDown?26:-6;
        Sfx(ESpireSound::Clink,X);
        Fx.Sparks({C,Y-46},0,4,.4f,SpireRgb(0xffe0a0));
    }
    X=FMath::Lerp(X,OnChain,.4f);
    V=Vx=Push=0; Jumps=2; Grace=0;
    if(Dir) Face=Dir;
    if(JumpBuffer)
    {
        // Leap off, away from the chain when a direction is held.
        JumpBuffer=0; OnChain=0; LetGo=16; V=Dir?-9.6f:-3; Vx=Dir*6.f; Push=Dir*3.f; Jumps=1;
        Sfx(ESpireSound::Jump,X); Sfx(ESpireSound::Clink,X,.8f,.8f);
        return false;
    }
    if(Roll||Dash||Hurting) { OnChain=0; LetGo=16; return false; }
    Grip=bUp?1:bDown?-1:0; Slip=bDown?Slip+1:0;
    const float Fast=FMath::Clamp((Slip-SlideAfter)/12.f,0.f,1.f);
    const float Move=bUp?-4.f:bDown?3.4f+5.4f*Fast:0.f;
    Y+=Move; Walk+=FMath::Abs(Move);
    // A clink for each hand, or a steady rasp on the way down.
    if(Move&&(Fast>0?Ticks%5==0:FMath::FloorToInt(Walk/28.5f)!=FMath::FloorToInt((Walk-FMath::Abs(Move))/28.5f))) Sfx(ESpireSound::Clink,X,Fast>0?.3f:.5f,Fast>0?1.5f:bUp?1.1f:.9f);
    if(Fast>0&&Ticks%4==0) Fx.Sparks({X,Y-6},0,2,.35f,SpireRgb(0xffd890));
    for(const FSpireShaft& S:Shafts)
    {
        const bool bLeft=FMath::Abs(OnChain-S.A-ChainInset)<1;
        if(!bLeft&&FMath::Abs(OnChain-S.B+ChainInset)>1) continue;
        const float Top=FloorOf(S.Tier), Low=FloorOf(S.Tier+1);
        if(bUp&&Y<=Top+8&&Y>Top-30)
        {
            // Over the lip, onto the floor beside the shaft.
            OnChain=0; LetGo=24; Y=Top-3; V=-4.6f; Push=(bLeft?-1:1)*9.5f; Face=bLeft?-1:1; Jumps=1;
            return true;
        }
        if(bDown&&Y>=Low) { OnChain=0; LetGo=24; Y=Low; bGround=true; return true; }
    }
    return true;
}
int32 ASpireController::LiftHere() const
{
    // In a fight on the road the button stays free for bombs; holding up or down still works.
    if(!bGround||OnChain||(TierAt(Y)==0&&Fighting())) return -1;
    for(int32 I=0;I<Lifts.Num();I++)
    {
        const FSpireLift& L=Lifts[I];
        if(!L.Ride&&FMath::Abs(X-(L.A+L.B)*.5f)<165&&(FMath::Abs(Y-L.Top)<2||FMath::Abs(Y-L.Low)<2)) return I;
    }
    return -1;
}
void ASpireController::RideLift(int32 Index)
{
    FSpireLift& L=Lifts[Index];
    // Whichever floor the hero stands on, the cage is already there and leaves for the other one.
    const bool bAbove=FMath::Abs(Y-L.Top)<2;
    L.Y=L.OldY=bAbove?L.Top:L.Low; L.Goal=bAbove?1:0;
    L.Ride=1; L.Hold=0;
    Face=(L.A+L.B)*.5f>=X?1:-1;
    Sfx(ESpireSound::Winch,L.A,1.2f,1.25f); Fx.Dust({(L.A+L.B)*.5f,L.Y},0,8,1);
}
bool ASpireController::StepLifts(int32 Dir,bool bUp,bool bDown)
{
    bool bInside=false;
    for(int32 I=0;I<Lifts.Num();I++)
    {
        FSpireLift& L=Lifts[I];
        L.OldY=L.Y;
        const float Mid=(L.A+L.B)*.5f;
        if(!L.Ride)
        {
            // Holding up or down on the deck, without walking, works as well as the use button.
            const bool bRider=bGround&&!OnChain&&X>L.A-6&&X<L.B+6&&FMath::Abs(Y-L.Y)<2;
            L.Hold=bRider&&!Dir&&(L.Goal?bUp:bDown)?L.Hold+1:0;
            if(L.Hold>9) RideLift(I);
            else continue;
        }
        bInside=true;
        const int32 T=L.Ride++;
        const float From=L.Goal?L.Top:L.Low, To=L.Goal?L.Low:L.Top;
        const float K=FMath::Clamp(float(T-LiftShut)/LiftMove,0.f,1.f);
        L.Y=FMath::Lerp(From,To,K*K*(3-2*K));
        X=FMath::Lerp(X,Mid,.3f); Y=L.Y; bGround=true;
        V=Vx=Push=Rush=0; Roll=Dash=Swing=Guard=JumpBuffer=0; bDive=false;
        // Nothing can touch whoever is inside, and nothing else comes along.
        Safe=FMath::Max(Safe,12);
        if(T==LiftShut) { Sfx(ESpireSound::Dive,Mid,.7f,L.Goal?.9f:1.25f); Scarf.Reset(); }
        if(T>LiftShut&&T<=LiftShut+LiftMove) Fx.Sparks({Mid,L.Y-40},0,4,.8f,SpireRgb(0xfff0c8));
        if(T==LiftShut+LiftMove)
        {
            Sfx(ESpireSound::LiftStop,L.A); Fx.Dust({Mid,L.Y},0,14,1.3f);
            Shake=FMath::Max(Shake,4.f); ShakeAt=FVector2f(0,4);
        }
        if(T>=LiftShut+LiftMove+LiftOpen) { L.Ride=0; bInside=false; }
    }
    return bInside;
}
void ASpireController::Collide()
{
    for(const FSpireBlock& B:Blocks)
    {
        if(TierAt(Y)!=B.Tier||X<=B.A-15||X>=B.B+15) continue;
        // Feet dip under a floor for a moment on landing; the rock one storey down must not push them.
        if(B.Tier>-1&&Y<=FloorOf(B.Tier-1)+Headroom) continue;
        const bool bBefore=OldX<(B.A+B.B)*.5f;
        X=bBefore?B.A-15:B.B+15;
        Push=Rush=0; WallSide=bBefore?1:-1; WallTime=8;
    }
    for(const FSpirePost& P:Posts)
    {
        if(X<=P.A-14||X>=P.B+14||Y<=P.Top+15) continue;
        const bool bBefore=OldX<(P.A+P.B)*.5f;
        X=bBefore?P.A-14:P.B+14;
        Push=Rush=0; WallSide=bBefore?1:-1; WallTime=8;
    }
    // Under an open sky the only ceiling is the edge of the picture.
    // Nobody walks out of a sealed fight, or out of the room they are in.
    if(const FSpireFight* F=Fighting()) X=FMath::Clamp(X,F->A+16,F->B-16);
    if(bOpen&&TierAt(Y)==0) { if(Y<44) { Y=44; V=FMath::Max(V,0.f); } return; }
    // Between two storeys there is only the shaft, and elsewhere a stone ceiling.
    for(int32 T=-1;T<=0;T++)
    {
        const float Top=FloorOf(T);
        if(Y<=Top+1||Y>=Top+Headroom) continue;
        const FSpireShaft* S=ShaftAt(OldX,T,1);
        if(S&&OldY<Top+Headroom)
        {
            const float In=FMath::Clamp(X,S->A+13,S->B-13);
            if(In!=X) { WallSide=X>In?1:-1; WallTime=8; Rush=0; X=In; }
            continue;
        }
        if(ShaftAt(X,T,-12)) continue;
        if(OldY>=Top+Headroom-1) { Y=Top+Headroom; V=FMath::Max(V,0.f); }
    }
}
void ASpireController::Span(int32 Tier,float At,float& Left,float& Right) const
{
    Left=20; Right=Gate;
    if(At>Gate+200) { Left=Gate+300; Right=1e6f; }
    for(const FSpireBlock& B:Blocks) if(B.Tier==Tier) { if(B.B<=At) Left=FMath::Max(Left,B.B+22); else if(B.A>=At) Right=FMath::Min(Right,B.A-22); }
    if(Tier==0) for(const FSpirePost& P:Posts) { if(P.B<=At) Left=FMath::Max(Left,P.B+22); else if(P.A>=At) Right=FMath::Min(Right,P.A-22); }
    if(Tier==0) for(const FSpireMire& M:Swamps) { if(M.B<=At) Left=FMath::Max(Left,M.B+18); else if(M.A>=At) Right=FMath::Min(Right,M.A-18); }
    for(const FSpireShaft& S:Shafts) if(S.Tier==Tier) { if(S.B<=At) Left=FMath::Max(Left,S.B+14); else if(S.A>=At) Right=FMath::Min(Right,S.A-14); }
}
void ASpireController::Toughen(FSpireEnemy& E) const
{
    // Guardians grow more than their people: by then the player holds a build made for them.
    E.HP=FMath::RoundToInt(E.HP*(1.f+(E.Kind==3?.46f:.24f)*Steep()));
    if(E.Kind==3) E.HP=E.HP*3/2;
    // From the fourth floor on a build feeds itself, so health has to climb faster than a bare weapon would call for.
    const float Built=float(FMath::Clamp(Depth-3,0,5)), Deep=float(FMath::Max(0,Depth-8));
    E.HP=FMath::RoundToInt(E.HP*(E.Kind==3?1+.34f*Built+.16f*Deep:1+.07f*Built+.05f*Deep));
    // Tougher foes on hard, softer ones in story mode.
    E.HP=E.HP*(Options.Challenge==0?80:Options.Challenge==2?130:100)/100;
    // Every patch Jay has shipped is one the foes got as well.
    E.HP=E.HP*(100+6*Patches())/100;
    E.Max=E.HP;
}
void ASpireController::Spawn(int32 Kind,float At,float Ledge,int32 Tier,float Half)
{
    const int32 Life[]={49,39,70,360};
    FSpireEnemy E{At,Ledge,Kind,Life[Kind],0};
    // Madam Proxy lives alone with her paperwork; whoever roams her hills is a stray of the Warden's.
    const int32 Here=Realm();
    E.Look=Here>=SpireRealm::Station?Here:Here==1?1:Here==2&&Kind==3?2:0;
    if(Kind==3&&E.Look) E.HP=E.Look==1?400:E.Look==2?260:E.Look==SpireRealm::Orchard?430:340;
    // First the four older places, then two each for the late ones; the last mixes everybody.
    const int32 Own[13][2]={{62,44},{45,78},{74,44},{44,52},{76,60},{70,58},{52,84},{88,46},{48,64},{44,82},{66,42},{92,54},{84,58}};
    if(Here==SpireRealm::Throne&&Kind<2) E.Look=SpireRealm::Saltworks+FMath::RandHelper(9);
    if(E.Look>=SpireRealm::Station&&Kind<2) E.HP=Own[E.Look-SpireRealm::Station][Kind];
    LateSpawn(E);
    Toughen(E); E.Home=Ledge;
    if(Half>0) { E.Left=At-Half; E.Right=At+Half; }
    else Span(Tier,At,E.Left,E.Right);
    E.X=E.OldX=FMath::Clamp(E.X,E.Left,E.Right);
    Enemies.Add(E);
}
void ASpireController::CutThreads(float From,float To)
{
    const float Low=FMath::Min(From,To), High=FMath::Max(From,To);
    if(TierAt(Y)!=0||Y<Floor0-120) return;
    for(FSpireFolk& F:Folk)
    {
        if(F.State||F.X<Low||F.X>High||!bMet) continue;
        const FVector2f At(F.X,Floor0-44);
        Fx.Sparks(At,0,12,.8f,SpireRgb(0x5cf0b0));
        if(--F.Thread>0) { Sfx(ESpireSound::Clink,F.X,1,1.5f); continue; }
        F.State=1; F.Time=0;
        Loot+=25;
        const int32 Mend=FMath::Min(8,MaxHealth()-HP);
        HP+=Mend;
        Label(F.X,Floor0-104,TEXT("FREED  +25 GOLD"),0x7dffc0,2);
        Fx.Ring(At,16,150,16,SpireRgb(0x7dffc0)); Fx.Flash(At,170,12,SpireRgb(0x50e0a0)); Fx.Sparks(At,0,22,1.1f,SpireRgb(0xd8fff0));
        Sfx(ESpireSound::Sever,F.X,1.2f);
    }
}
bool ASpireController::StepProxy(FSpireEnemy& E,float DX)
{
    const bool bHurt=E.HP<E.Max/2;
    if(E.Spell)
    {
        --E.Spell;
        if(E.Move==1)
        {
            // Case Closed: a seal under the player's feet, two more behind it once she is losing.
            if(E.Spell==40||(bHurt&&(E.Spell==20||E.Spell==1))) { Seals.Add({FVector2f(X+(E.Spell==40?0.f:Vx*16),FloorUnder(X,Y-4))}); Sfx(ESpireSound::Cast,X,1,.7f); }
        }
        else if(E.Spell==30)
        {
            // Signed Over: a stray, or one of the player's own ghosts, changes sides.
            FSpireEnemy* Who=nullptr;
            int32 Mine=0;
            for(FSpireEnemy& O:Enemies)
            {
                Mine+=O.HP>0&&O.Signed>0;
                if(O.Kind!=3&&O.HP>0&&!O.Signed&&FMath::Abs(O.X-E.X)<620) Who=&O;
            }
            if(Mine<2)
            {
                FVector2f At(FMath::Clamp(E.X+E.Face*130.f,E.Left,E.Right),E.Y);
                if(Who) { Who->Signed=3; Who->Charm=0; Who->HP=Who->Max; Who->Stun=0; Who->Cool=25; Who->bSeen=true; At=FVector2f(Who->X,Who->Y); }
                else
                {
                    if(Allies.Num()) { At.X=FMath::Clamp(Allies[0].Pos.X,E.Left,E.Right); Allies.RemoveAt(0); }
                    FSpireEnemy O{At.X,At.Y,0,60,60};
                    O.Left=E.Left; O.Right=E.Right; O.bSeen=true; O.Cool=40; O.Signed=3;
                    Arrivals.Add(O);
                }
                Label(At.X,At.Y-104,TEXT("SIGNED OVER"),0x5cf0b0,2.2f);
                Fx.Ring(At+FVector2f(0,-28),130,12,18,SpireRgb(0x5cf0b0)); Fx.Flash(At+FVector2f(0,-28),170,12,SpireRgb(0x30d090));
                Fx.Beam({E.X+30*E.Face,E.Y-86},At+FVector2f(0,-30),5,18,SpireRgb(0x5cf0b0));
                Sfx(ESpireSound::SkillVerrine,At.X,.9f,.8f);
            }
        }
        if(!E.Spell) E.Cool=bHurt?34:52;
        return true;
    }
    if(E.Cool||E.Wind||E.Recover||FMath::Abs(DX)>620) return false;
    // Up close she sweeps the stamp round; otherwise she lets the paperwork do it.
    if(FMath::Abs(DX)<132&&E.Turn%3!=2) return false;
    ++E.Turn;
    E.Move=E.Turn%3==0?2:1; E.Spell=SpellLength;
    E.Face=DX>=0?1:-1;
    return true;
}
void ASpireController::StepContracts()
{
    for(FSpireFolk& F:Folk)
    {
        ++F.Time;
        if(F.State==2&&F.Time==40) Fx.Smoke({F.X,Floor0-26},0,8,SpireRgb(0x9ad8c0,.6f));
    }
    Folk.RemoveAll([](const FSpireFolk& F){ return F.State&&F.Time>(F.State==1?110:66); });
    // By index: a borrowed seal that fells Madam Proxy clears the list.
    for(int32 I=0;I<Seals.Num();I++)
    {
        if(++Seals[I].Time!=SealFall) continue;
        const FSpireSeal S=Seals[I];
        Shake=FMath::Max(Shake,12.f); ShakeAt=FVector2f(0,12); Punch=FMath::Max(Punch,.03f);
        Fx.Dust(S.Pos,0,18,1.8f); Fx.Ring(S.Pos,20,230,16,SpireRgb(0x7dffc0)); Fx.Flash(S.Pos+FVector2f(0,-20),240,10,SpireRgb(0x50f0a8));
        Sfx(ESpireSound::Verdict,S.Pos.X);
        if(!S.bFriendly) { if(FMath::Abs(X-S.Pos.X)<64&&FMath::Abs(Y-S.Pos.Y)<260) Hurt(22,nullptr); }
        else for(FSpireEnemy& E:Enemies)
            if(FMath::Abs(E.X-S.Pos.X)<84&&FMath::Abs(E.Y-S.Pos.Y)<140) { Hit(E,58,true,1.6f); E.Wind=0; E.Stun=FMath::Max(E.Stun,E.Kind==3?16:50); }
    }
    Seals.RemoveAll([](const FSpireSeal& S){ return S.Time>=SealLength; });
}
void ASpireController::StepLevel()
{
    const int32 Tier=TierAt(Y), At=FMath::FloorToInt(X/SeenStep);
    for(int32 I=At-1;I<=At+1;I++) if(Seen[Tier+1].IsValidIndex(I)) Seen[Tier+1][I]=1;
    for(FSpireChest& C:Chests)
    {
        if(C.Tier<0) FillChest(C);
        if(C.Open)
        {
            if(C.Open<60) ++C.Open;
            if(C.Open==ChestPop)
            {
                // Two or three things jump out; the gold among them grows with what the chest was worth.
                Loot+=PerkChest(C.Gold/4); SpillThese(C.Pos+FVector2f(0,-30),C.Holds);
                const uint32 Glint[]={0xffd860,0x70c8ff,0xffb040,0xff5a60,0xfff0b0};
                Label(C.Pos.X,C.Pos.Y-84,FString::Printf(TEXT("+%d GOLD"),PerkChest(C.Gold/4)),0xf5b83a,2);
                Fx.Sparks(C.Pos+FVector2f(0,-26),0,30+8*C.Tier,1.2f+.1f*C.Tier,SpireRgb(Glint[C.Tier])); Fx.Flash(C.Pos+FVector2f(0,-26),240+50*C.Tier,16,SpireRgb(Glint[C.Tier]));
                Fx.Ring(C.Pos+FVector2f(0,-24),20,150+50*C.Tier,16+2*C.Tier,SpireRgb(Glint[C.Tier])); if(C.Tier>2) Shake=FMath::Max(Shake,6.f);
            }
            continue;
        }
        if(C.Near) { if(C.Near<45) ++C.Near; }
        else if(FMath::Abs(C.Pos.X-X)<150&&FMath::Abs(C.Pos.Y-Y)<70) C.Near=1;
        if(FMath::Abs(C.Pos.X-X)>34||FMath::Abs(C.Pos.Y-Y)>(C.bHigh?14:50)) continue;
        C.Open=1;
        Sfx(ESpireSound::Chest,X);
    }
}
