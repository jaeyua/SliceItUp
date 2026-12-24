#include "Spire.h"
#include "SpirePaint.h"

// What the ten late places do by themselves: salt that crusts, plates that glow, standing water, trapdoors, wax walls,
// tides of ink, solid light, rides, and antlers that grow. The last room borrows all of them.

namespace
{
    constexpr int32 HotRound=480, HotWarn=330, HotFrom=400, HotTo=460; // One round of eight beats.
    constexpr int32 SetRound=600, SetWarn=70;
    constexpr int32 InkRound=1100;
    constexpr int32 WaxHits=3, GrowTime=26, GrownFor=780;
    constexpr float InkTall=58, WaxTall=210;
    float Ease(float K) { K=FMath::Clamp(K,0.f,1.f); return K*K*(3-2*K); }
}

bool ASpireController::Standable(const FSpireFixture& F) const
{
    if(F.Rule==SpireRealm::Understage) return SetUp(F);
    if(F.Rule==SpireRealm::Observatory||F.Rule==SpireRealm::Carnival) return true;
    return F.Rule==SpireRealm::Bonegarden&&F.State>GrowTime/2;
}
bool ASpireController::SetUp(const FSpireFixture& F) const { return (Ticks/SetRound)%2==F.Turn; }
int32 ASpireController::HeatAt(const FSpireFixture& F) const { return (Ticks+F.Turn*HotRound/3)%HotRound; }
bool ASpireController::Hot(const FSpireFixture& F) const { const int32 T=HeatAt(F); return T>=HotFrom&&T<HotTo; }
float ASpireController::InkHigh() const
{
    // Low for half the round, then in, up for a while, and out.
    if(Realm()!=SpireRealm::Archive&&!bInky) return 0;
    const float T=float(Ticks%InkRound)/InkRound;
    return Ease((T-.42f)/.1f)*(1-Ease((T-.88f)/.1f));
}
bool ASpireController::Inked() const { return InkHigh()>.7f&&TierAt(Y)==0&&Y>Floor0-30; }

void ASpireController::BuildFixtures()
{
    Fixtures.Reset(); Crust=Still=0; RideOn=-1; bInky=false;
    const int32 Here=Realm();
    if(Here<SpireRealm::Saltworks) return;
    using namespace SpireRealm;
    const int32 Many=6+FMath::RandHelper(4);
    TArray<int32> Used; Used.Init(0,Stretches.Num());
    for(int32 Try=0;Try<400&&Fixtures.Num()<Many;Try++)
    {
        // The last room takes its turns from everybody.
        const int32 All[]={Bells,Aquarium,Understage,Apiary,Observatory,Carnival,Bonegarden};
        const int32 Rule=Here==Throne?All[FMath::RandHelper(7)]:Here;
        if(Rule==Saltworks||Rule==Archive) return;
        const float Wide=Rule==Bells?FMath::FRandRange(110.f,190.f):Rule==Aquarium?120.f:Rule==Understage?436.f:Rule==Apiary?44.f:Rule==Observatory?150.f:Rule==Carnival?430.f:90.f;
        // The kept stretches are filled first; anything else has to find a gap.
        const int32 Slot=Try<30&&Stretches.Num()?Try%Stretches.Num():-1;
        if(Slot>=0&&(Used[Slot]||Rule==Bells||Rule==Apiary)&&Try<Stretches.Num()*2) continue;
        if(Slot>=0&&Used[Slot]) continue;
        const float A=Slot>=0?Stretches[Slot]+FMath::FRandRange(10.f,FMath::Max(12.f,StretchLong-Wide-190)):FMath::FRandRange(760.f,Gate-1520-Wide);
        bool bFree=true;
        // Plain ledges that hold nothing make way; posts, stones and shelves with a chest stay.
        TArray<FVector> Before;
        if(Rule!=Bells)
        {
            Before=Platforms;
            Platforms.RemoveAll([&](const FVector& L)
            {
                if(L.Z>270||L.Y>Floor0-1||L.Y<Floor0-330||L.X>A+Wide+250||L.X+L.Z<A-30) return false;
                for(const FSpirePost& Q:Posts) if(L.X<Q.B&&L.X+L.Z>Q.A) return false;
                for(const FSpireMire& M:Swamps) if(L.X<M.B+20&&L.X+L.Z>M.A-20) return false;
                for(const FSpireFight& Q:Fights) if(L.X<Q.B&&L.X+L.Z>Q.A) return false;
                for(const FSpireChest& C:Chests) if(FMath::Abs(C.Pos.Y-L.Y)<4&&C.Pos.X>L.X&&C.Pos.X<L.X+L.Z) return false;
                return true;
            });
        }
        // The guardian's ground, fights and doors keep to themselves.
        bFree=MireFits(A,A+Wide+(Rule==Bells||Rule==Apiary?0.f:160.f),false);
        for(const FSpireFixture& F:Fixtures) bFree&=A>F.B+120||A+Wide<F.A-120;
        // Two prizes never share the same air.
        if(Rule!=Bells&&Rule!=Apiary) for(const FSpireChest& C:Chests) if(C.bHigh&&C.Pos.X>A-420&&C.Pos.X<A+Wide+420) bFree=false;
        // Whatever rises needs clear air over it.
        if(Rule!=Bells) for(const FVector& L:Platforms) if(L.Z<700&&L.Y<Floor0-1&&L.Y>Floor0-330&&L.X<A+Wide+14&&L.X+L.Z>A-14) bFree=false;
        if(!bFree) { if(Rule!=Bells) Platforms=Before; continue; }
        // Nothing keeps standing on, or floating over, a ledge that is gone.
        auto Bare=[&](const FVector2f& Q){ if(Q.Y>Floor0-4||Q.Y<Floor0-340||Q.X<A-300||Q.X>A+Wide+520) return false; for(const FVector& L:Platforms) if(FMath::Abs(L.Y-Q.Y)<4&&Q.X>L.X-4&&Q.X<L.X+L.Z+4) return false; return true; };
        Props.RemoveAll([&](const FSpireProp& Q){ return Bare(Q.Pos); });
        for(FSpireEnemy& E:Enemies) if(Bare(FVector2f(E.X,E.Y))) E.Y=Floor0;
        if(Slot>=0) Used[Slot]=1;
        FSpireFixture F; F.Rule=Rule; F.A=A; F.B=A+Wide; F.Y=Floor0; F.Turn=Rule==Bells?FMath::RandHelper(3):0;
        const float Mid=A+Wide*.5f;
        auto Prize=[&](float At,float Up){ Platforms.Emplace(At-80,Floor0-Up,160); FSpireChest C{FVector2f(At,Floor0-Up),70}; C.bHigh=true; Chests.Add(C); };
        if(Rule==Aquarium) { F.Y=Floor0-300; Prize(Mid+(FMath::FRand()<.5f?-150.f:150.f),288); }
        if(Rule==Understage)
        {
            // Two sets of three, never both at once; either set leads up if it is climbed in time.
            for(int32 K=0;K<6;K++) { FSpireFixture S=F; S.Turn=K%2; S.A=A+K*66.f; S.B=S.A+106; S.Y=Floor0-(70+K*34); S.Home=S.A; Fixtures.Add(S); }
            Prize(A+Wide+70,274);
            continue;
        }
        if(Rule==Apiary) { F.State=WaxHits; F.Turn=FMath::RandHelper(3); }
        if(Rule==Observatory) { F.Y=Floor0-60; F.Turn=FMath::RandHelper(300); Prize(Mid+150,250); }
        if(Rule==Carnival) { F.B=A+130; F.Y=Floor0-FMath::FRandRange(96.f,128.f); F.Turn=FMath::RandHelper(300); F.Far=Wide-130; Prize(A+Wide+70,232); }
        if(Rule==Bonegarden) { F.Y=Floor0-128; if(Fixtures.Num()%2) Prize(Mid+130,252); }
        F.Home=F.A;
        Fixtures.Add(F);
    }
    bInky=Here==Throne&&FMath::FRand()<.5f;
}
void ASpireController::StepFixtures()
{
    if(Realm()<SpireRealm::Saltworks) return;
    using namespace SpireRealm;
    const bool bSalt=Realm()==Saltworks||(Realm()==Throne&&!bInky);
    if(bSalt)
    {
        // Salt settles on whoever waits, three crusts deep; each one takes the edge off one blow.
        Still=bGround&&FMath::Abs(X-OldX)<.3f&&!Swing&&!Roll&&!Dash?Still+1:0;
        if(Still>=75&&Crust<3)
        {
            Still=30; ++Crust;
            Fx.Ring({X,Y-28},70,20,14,SpireRgb(0xffd8c8)); Fx.Sparks({X,Y-28},0,10,.5f,SpireRgb(0xfff0e8)); Sfx(ESpireSound::Freeze,X,.5f,1.2f+.12f*Crust);
        }
    }
    else Crust=0;
    if(RideOn>=Fixtures.Num()||!bGround) RideOn=-1;
    for(int32 I=0;I<Fixtures.Num();I++)
    {
        FSpireFixture& F=Fixtures[I];
        const float WasA=F.A, WasY=F.Y;
        const bool bClose=FMath::Abs((F.A+F.B)*.5f-X)<900;
        if(F.Rule==Bells)
        {
            const int32 T=HeatAt(F);
            if(bClose&&T==HotWarn) Sfx(ESpireSound::Toll,F.A,.35f,1.6f);
            if(bClose&&T==HotFrom) { Sfx(ESpireSound::Dive,F.A,.7f,1.2f); for(int32 K=0;K<3;K++) Fx.Sparks({F.A+(F.B-F.A)*(K+.5f)/3,Floor0-4},0,6,1.1f,SpireRgb(0xffa04a)); }
            if(!Hot(F)) continue;
            if(bGround&&Y>Floor0-6&&TierAt(Y)==0&&X>F.A&&X<F.B) Hurt(8,nullptr);
            // It does not care who stands on it.
            if(T==HotFrom+4) for(FSpireEnemy& E:Enemies) if(E.HP>0&&E.Kind!=3&&FMath::Abs(E.Y-Floor0)<6&&E.X>F.A&&E.X<F.B) { bEcho=true; Hit(E,24,true,1.1f); bEcho=false; }
        }
        else if(F.Rule==Aquarium)
        {
            if(X<F.A||X>F.B||Y>Floor0+2||Y<F.Y-6||TierAt(Y)!=0) continue;
            // Standing water: jump rises, down sinks, and nothing falls hard.
            const bool bRise=KeyDown(EKeys::SpaceBar)||KeyDown(EKeys::W)||KeyDown(EKeys::Up), bSink=KeyDown(EKeys::S)||KeyDown(EKeys::Down);
            bDive=false; Jumps=2;
            if(bRise) V=FMath::Lerp(V,Y<F.Y+26?-9.4f:-5.6f,.22f); else if(!bGround) V=FMath::Lerp(V,bSink?4.f:1.1f,.2f);
            if(Ticks%9==0) Fx.Sparks({X+FMath::FRandRange(-10.f,10.f),Y-34},0,1,.3f,SpireRgb(0xd8fff8));
        }
        else if(F.Rule==Understage)
        {
            const int32 Left=SetRound-Ticks%SetRound;
            if(bClose&&!F.Turn&&(Left==SetWarn||Left==SetWarn/2)) Sfx(ESpireSound::Clink,F.A,.4f,1.4f);
            if(bClose&&Left==1&&!F.Turn) Sfx(ESpireSound::Winch,F.A,.5f,1.5f);
        }
        else if(F.Rule==Apiary)
        {
            if(F.State<=0) continue;
            if(F.Time) --F.Time;
            const float Mid=(F.A+F.B)*.5f;
            if(TierAt(Y)!=0||Y<Floor0-WaxTall) continue;
            const float Ahead=(Mid-X)*Face;
            const bool bStruck=(Swing&&Ahead>-10&&Ahead<96)||((Dash||Roll)&&FMath::Abs(Mid-X)<44);
            if(bStruck&&!F.Time)
            {
                F.Time=16; --F.State;
                Sfx(ESpireSound::Smash,Mid,.6f,.8f+.15f*F.State); Fx.Sparks({Mid,Y-34},Face,14,.9f,SpireRgb(0xffd060)); Shake=FMath::Max(Shake,3.f);
                if(!F.State)
                {
                    Fx.Dust({Mid,Floor0},0,20,1.6f); Fx.Ring({Mid,Floor0-60},20,200,16,SpireRgb(0xffd060));
                    if(!F.Turn) { Heal(MaxHealth()*12/100); Label(X,Y-96,TEXT("HONEY"),0xffd060,2.2f); Sfx(ESpireSound::Renew,X,.9f); }
                    else if(F.Turn==1) Spill({Mid,Floor0-60},1,false);
                    continue;
                }
            }
            if(X>F.A-15&&X<F.B+15) { X=OldX<Mid?F.A-15:F.B+15; Rush=Push=0; }
        }
        else if(F.Rule==Observatory) F.Y=Floor0-60-Ease(.5f-.5f*FMath::Cos((Ticks+F.Turn)*.0125f))*186;
        else if(F.Rule==Carnival) { F.A=F.Home+Ease(.5f-.5f*FMath::Cos((Ticks+F.Turn)*.013f))*F.Far; F.B=F.A+130; }
        else if(F.Rule==Bonegarden)
        {
            const float Mid=(F.A+F.B)*.5f, Ahead=(Mid-X)*Face;
            if(F.State) { if(++F.State>GrownFor) { F.State=0; Fx.Dust({Mid,F.Y},0,10,1); if(RideOn==I) RideOn=-1; } }
            else if(Swing&&TierAt(Y)==0&&Y>Floor0-60&&Ahead>-14&&Ahead<92)
            {
                F.State=1; Sfx(ESpireSound::Snip,Mid,.9f,.8f); Fx.Sparks({Mid,Floor0-20},0,16,1,SpireRgb(0xe8f0b8)); Fx.Dust({Mid,Floor0},0,8,1);
            }
        }
        // Whoever stands on it goes with it.
        if(RideOn==I) { X=FMath::Clamp(X+F.A-WasA,RoomLow(),RoomHigh()); Y+=F.Y-WasY; }
    }
}
void ASpireController::LandOnFixtures(float Old)
{
    RideOn=-1;
    if(OnChain||V<0||TierAt(Y)!=0) return;
    if((KeyDown(EKeys::S)||KeyDown(EKeys::Down))&&!bDive) return;
    for(int32 I=0;I<Fixtures.Num();I++)
    {
        const FSpireFixture& F=Fixtures[I];
        if(!Standable(F)||X<F.A-4||X>F.B+4||Old>F.Y+4||Y<F.Y) continue;
        Y=F.Y; V=0; Grace=7; Jumps=2; bGround=true; RideOn=I;
        return;
    }
}
bool ASpireController::Crusted()
{
    if(!Crust) return false;
    --Crust; Still=0;
    Fx.Sparks({X,Y-30},0,26,1.1f,SpireRgb(0xffe0d0)); Fx.Ring({X,Y-30},20,150,12,SpireRgb(0xffd8c8)); Sfx(ESpireSound::Smash,X,.8f,1.5f);
    Label(X,Y-84,TEXT("SALT"),0xffd8c8,2.f);
    return true;
}

void ASpireHUD::DrawFixtures(FSpirePainter& P,const ASpireController& A,float Cam,float Time)
{
    using namespace SpireRealm;
    const float Floor=ASpireController::Floor0;
    for(const FSpireFixture& F:A.Fixtures)
    {
        if(F.B<Cam-260||F.A>Cam+1220) continue;
        const float W=F.B-F.A, Mid=(F.A+F.B)*.5f;
        if(F.Rule==Bells)
        {
            const int32 T=A.HeatAt(F);
            const bool bHot=A.Hot(F);
            const float K=bHot?1.f:T>HotWarn?(T-HotWarn)/float(HotFrom-HotWarn):T>=HotTo?1-(T-HotTo)/float(HotRound-HotTo):0.f;
            P.Rect(F.A-3,Floor-4,W+6,13,SpireRgb(0x140a10)); P.Fade(F.A,Floor-2,W,9,SpireRgb(0x6a4440),SpireRgb(0x3a2024));
            for(float Q=F.A+10;Q<F.B-4;Q+=24) P.Rect(Q,Floor+1,3,3,SpireRgb(0x1c0e12));
            P.Fade(F.A,Floor-2,W,9,SpireRgb(0xffe0a0,K),SpireRgb(0xff5a20,K));
            if(K>.05f) P.Soft(Art.Glow,{Mid,Floor-8},{W*1.5f,60+90*K},SpireRgb(0xff7a2a,.55f*K));
            if(bHot) for(int32 I=0;I<int32(W/22);I++) { const float Up=FMath::Frac(Time*2.2f+I*.37f); P.Line({F.A+11+I*22.f,Floor-4-Up*20},{F.A+11+I*22.f,Floor-20-Up*46},7*(1-Up),0,SpireRgb(0xffc060,.8f*(1-Up)),SpireRgb(0xff5a20,0),true); }
        }
        else if(F.Rule==Aquarium)
        {
            P.Fade(F.A,F.Y,W,Floor-F.Y,SpireRgb(0x8af0ff,.42f),SpireRgb(0x1a4a8a,.62f));
            P.Rect(F.A-3,F.Y-12,W+6,3,SpireRgb(0xf0c860)); P.Soft(Art.Glow,{(F.A+F.B)*.5f,F.Y+10},{W*1.7f,90},SpireRgb(0x9af4ff,.45f));
            if(A.Options.bTips&&FMath::Abs(A.X-Mid)<150&&A.Y>Floor-40) P.Text(TEXT("HOLD JUMP TO SWIM UP"),Mid,Floor-150,SpireRgb(0xf0ffff),1.7f,.5f);
            for(int32 I=0;I<3;I++) { const float Up=FMath::Frac(Time*.35f+I/3.f), At=Floor-30-Up*(Floor-F.Y-60); for(const float S:{-1.f,1.f}) P.Line({Mid+S*16,At+9},{Mid,At},4,4,SpireRgb(0xffffff,.55f*FMath::Sin(Up*3.14f)),SpireRgb(0xffffff,.55f*FMath::Sin(Up*3.14f))); }
            for(int32 S=0;S<2;S++) { const float Q=S?F.B-5:F.A; P.Fade(Q,F.Y-10,5,Floor-F.Y+10,SpireRgb(0xe8fffa,.75f),SpireRgb(0x8ad8d0,.45f)); }
            for(int32 I=0;I<6;I++) P.Line({F.A+I*W/6,F.Y+3*FMath::Sin(Time*3+I)},{F.A+(I+1)*W/6,F.Y+3*FMath::Sin(Time*3+I+1)},4,4,SpireRgb(0xf0fffc,.9f),SpireRgb(0xf0fffc,.9f));
            for(int32 I=0;I<9;I++) { const float Up=FMath::Frac(Time*.24f+I*.113f); P.Soft(Art.Hoop,{F.A+14+FMath::Frac(I*.618f)*(W-28)+FMath::Sin(Time*2+I)*4,Floor-Up*(Floor-F.Y)},FVector2f(1,1)*(6.f+I%3*4),SpireRgb(0xe8fffa,.6f),0,false); }
            P.Fade(F.A-8,Floor-8,W+16,10,SpireRgb(0xc8a878),SpireRgb(0x5a4a3c));
        }
        else if(F.Rule==Understage)
        {
            // Lit when it can be stood on; an outline when it is the other set's turn; red just before the change.
            const bool bOn=A.SetUp(F);
            const int32 Left=SetRound-A.Ticks%SetRound;
            const bool bWarn=Left<SetWarn&&Left/8%2==0;
            const uint32 Rope=0x8a6a58;
            for(const float Q:{F.A+10,F.B-10}) P.Line({Q,F.Y},{Q,FMath::Max(F.Y-330,-30.f)},2,2,SpireRgb(Rope,bOn?.7f:.25f),SpireRgb(Rope,0));
            if(bOn) { P.Rect(F.A-2,F.Y-2,W+4,16,SpireRgb(0x140a14)); P.Fade(F.A,F.Y,W,11,SpireRgb(bWarn?0xff6a70:0xe8a878),SpireRgb(bWarn?0x8a2030:0x7a4a40)); P.Rect(F.A,F.Y,W,2,SpireRgb(0xfff0d0,.8f)); P.Rect(Mid-1,F.Y,2,12,SpireRgb(0x140a14)); }
            else { P.Rect(F.A,F.Y,W,1.5f,SpireRgb(bWarn?0xffe0a0:0xc890a0,.6f)); for(float Q=F.A;Q<F.B;Q+=16) P.Rect(Q,F.Y+9,8,1.5f,SpireRgb(0xc890a0,.4f)); }
        }
        else if(F.Rule==Apiary)
        {
            const float Tall=WaxTall, K=F.State/float(WaxHits);
            if(F.State<=0) { P.Soft(Art.Disc,{Mid,Floor+2},{W*2.2f,16},SpireRgb(0xc88a28),0,false); continue; }
            const float Shiver=F.Time>8?FMath::Sin(F.Time*2.f)*3:0;
            P.Rect(F.A-3+Shiver,Floor-Tall-3,W+6,Tall+6,SpireRgb(0x2a1408)); P.Fade(F.A+Shiver,Floor-Tall,W,Tall,SpireRgb(0xffe08a),SpireRgb(0xc87a20));
            for(int32 R=0;R<9;R++) for(int32 C=0;C<2;C++) P.Soft(Art.Hoop,{F.A+Shiver+12+C*20+(R%2)*4.f,Floor-14-R*23.f},{22,22},SpireRgb(0x8a4a10,.8f),0,false);
            for(int32 I=0;I<3;I++) { const float L=30+I*26+(1-K)*70; P.Line({F.A+8+I*14.f+Shiver,Floor-Tall},{F.A+8+I*14.f+Shiver,Floor-Tall+L},8,5,SpireRgb(0xfff0b0),SpireRgb(0xffd060,.8f)); }
            if(!F.Turn) P.Soft(Art.Glow,{Mid,Floor-90},{130,170},SpireRgb(0xffc040,.4f+.1f*FMath::Sin(Time*3)));
            if(A.Options.bTips&&FMath::Abs(A.X-Mid)<170) P.Text(TEXT("HIT IT"),Mid,Floor-Tall-24,SpireRgb(0xfff0c0),1.7f,.5f);
        }
        else if(F.Rule==Observatory)
        {
            for(const float Q:{F.A-6,F.B+6}) { P.Line({Q,Floor},{Q,Floor-262},3,3,SpireRgb(0x5a4a8a,.8f),SpireRgb(0x5a4a8a,.3f)); P.Soft(Art.Disc,{Q,F.Y+4},{17,17},SpireRgb(0x2a1c48),0,false); P.Soft(Art.Disc,{Q,F.Y+4},{10,10},SpireRgb(0xffe8ff),0,false); }
            P.Soft(Art.Glow,{Mid,F.Y+4},{W*1.5f,70},SpireRgb(0xf090e0,.5f)); P.Fade(F.A,F.Y,W,8,SpireRgb(0xfff4ff),SpireRgb(0xf090e0,.8f));
        }
        else if(F.Rule==Carnival)
        {
            // A little car on a rail.
            const float Low=F.Y+34;
            P.Line({F.Home,Low},{F.Home+F.Far+130,Low},4,4,SpireRgb(0x5a5a8a),SpireRgb(0x5a5a8a));
            for(int32 S=0;S<2;S++) { const float Q=S?F.Home+F.Far+130:F.Home; P.Rect(Q-3,Low,6,Floor-Low,SpireRgb(0x3a3a60)); }
            P.Rect(F.A-2,F.Y-2,W+4,30,SpireRgb(0x14101e));
            for(int32 I=0;I<int32(W/18.5f);I++) P.Fade(F.A+I*18.6f,F.Y+6,18.7f,20,SpireRgb(I%2?0xf4f0ff:0xd84a5a),SpireRgb(I%2?0xa8a4c8:0x8a2038));
            P.Fade(F.A,F.Y,W,7,SpireRgb(0xffe8a0),SpireRgb(0xc89040));
            for(const float Q:{F.A+24,F.B-24}) { P.Soft(Art.Disc,{Q,Low-3},{20,20},SpireRgb(0x14101e),0,false); P.Soft(Art.Hoop,{Q,Low-3},{16,16},SpireRgb(0xffe8a0),0,false); }
            for(int32 I=0;I<6;I++) P.Soft(Art.Glow,{F.A+12+I*(W-24)/5,F.Y+3},{16,16},SpireRgb((I+int32(Time*4))%2?0xffe08a:0x9ad8ff,.9f));
        }
        else if(F.Rule==Bonegarden)
        {
            if(!F.State)
            {
                P.Line({Mid,Floor+2},{Mid-3,Floor-24},9,5,SpireRgb(0x6a5a48),SpireRgb(0xa89878)); P.Soft(Art.Disc,{Mid-3,Floor-30},{22,24},SpireRgb(0x4a5a2a),0,false); P.Soft(Art.Disc,{Mid-4,Floor-32},{13,15},SpireRgb(0xe07a8a),0,false);
                P.Soft(Art.Glow,{Mid-3,Floor-30},{80,80},SpireRgb(0xd8f0a0,.35f+.15f*FMath::Sin(Time*3)));
                if(A.Options.bTips&&FMath::Abs(A.X-Mid)<150) P.Text(TEXT("CUT IT"),Mid,Floor-74,SpireRgb(0xf0f8d0),1.7f,.5f);
                continue;
            }
            const float K=Ease(F.State/float(GrowTime))*(F.State>GrownFor-90&&F.State/6%2?.97f:1.f), Top=FMath::Lerp(Floor,F.Y,K);
            const uint32 Dark=0x2a2018, Bone=F.State>GrownFor-90?0xb89880:0xe8dcc0;
            auto Horn=[&](FVector2f U,FVector2f V,float WideA,float WideB){ P.Line(U,V,WideA+4,WideB+4,SpireRgb(Dark),SpireRgb(Dark)); P.Line(U,V,WideA,WideB,SpireRgb(0xa08c70),SpireRgb(Bone)); };
            Horn({Mid,Floor+4},{Mid,Top+10},15,11);
            for(const float S:{-1.f,1.f}) { Horn({Mid,Top+(Floor-Top)*.45f},{Mid+S*30*K,Top+18},8,4); Horn({Mid,Top+12},{Mid+S*W*.5f*K,Top+5},10,7); Horn({Mid+S*W*.5f*K,Top+5},{Mid+S*(W*.5f+8)*K,Top-13*K},6,2); }
        }
    }
    const float Ink=A.InkHigh();
    if(Ink>0)
    {
        const float Top=Floor-InkTall*Ink;
        for(int32 I=-4;I<26;I++)
        {
            const float Q=FMath::FloorToInt(Cam/48)*48.f+I*48, Y0=Top+4*FMath::Sin(Time*1.8f+Q*.02f), Y1=Top+4*FMath::Sin(Time*1.8f+(Q+48)*.02f);
            if(A.ShaftAt(Q+24,0,0)) continue;
            P.Fade(Q,(Y0+Y1)*.5f,48.5f,Floor-(Y0+Y1)*.5f+4,SpireRgb(0x1a1638,.72f),SpireRgb(0x0a0818,.94f)); P.Line({Q,Y0},{Q+48,Y1},3,3,SpireRgb(0x8a88d8,.8f),SpireRgb(0x8a88d8,.8f));
        }
        if(A.Inked()&&A.Options.bTips) P.Text(TEXT("HIDDEN"),A.X,A.Y-96,SpireRgb(0xb8b4ff),1.7f,.5f);
    }
    for(int32 I=0;I<A.Crust;I++)
    {
        const float Q=Time*1.2f+I*2.09f;
        const FVector2f At(FMath::Lerp(A.OldX,A.X,A.Between())+FMath::Cos(Q)*28,FMath::Lerp(A.OldY,A.Y,A.Between())-32+FMath::Sin(Q)*9);
        P.Soft(Art.Glow,At,{40,40},SpireRgb(0xffd8c8,.5f)); P.Soft(Art.Star,At,{24,24},SpireRgb(0xffffff,.95f),Q);
    }
}
