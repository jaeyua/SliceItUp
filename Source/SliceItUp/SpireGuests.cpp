#include "Spire.h"
#include "SpirePaint.h"

// Nine more climbers. Six of them never come alone: somebody uninvited steps out behind them for every blow. The other
// three brought only what they are good at.

namespace
{
    constexpr uint32 Lift=0xffc050, Glassy=0xe8f0ff, Sugar=0xff7ab0, Sky=0x6ab8ff, Card=0xe84a5a, Tube=0x4af0ff, Pink=0xff5ad8, Chalk=0xffe060, Pier=0xff6a2a, Kite=0x8affc8;
    constexpr int32 GuestIdle=0, GuestArrive=1, GuestLeave=2, GuestJab=3, GuestSkillRow=6;
    /** Which blow of the ultimate lands on this one of its 36 frames, or -1. */
    int32 GuestBeat(int32 Who,int32 Frame)
    {
        static const int32 Marlowe[]={11,29}, Pilar[]={7,10,14,17,20,23,26}, Bruno[]={23}, Ottilie[]={7,12,15,18,25,27,30}, Cassio[]={21,25}, Noor[]={8,11,14,17,20,23,28};
        static const int32 Isko[]={14,17,20,23,26,29}, Dodong[]={5,7,9,11,13,15,17,19,21,23,29}, Ligaya[]={7,12,16,20,22,29};
        auto Find=[Frame](const int32* List,int32 Num){ for(int32 I=0;I<Num;I++) if(List[I]==Frame) return I; return -1; };
        switch(Who)
        {
        case SpireHero::Marlowe: return Find(Marlowe,2);
        case SpireHero::Pilar: return Find(Pilar,7);
        case SpireHero::Bruno: return Find(Bruno,1);
        case SpireHero::Ottilie: return Find(Ottilie,7);
        case SpireHero::Cassio: return Find(Cassio,2);
        case SpireHero::Noor: return Find(Noor,7);
        case SpireHero::Isko: return Find(Isko,6);
        case SpireHero::Dodong: return Find(Dodong,11);
        case SpireHero::Ligaya: return Find(Ligaya,6);
        default: return -1;
        }
    }
}
bool ASpireController::Hosts(int32 Who) { return Who>=SpireHero::Marlowe&&Who<=SpireHero::Noor; }
bool ASpireController::Halted(const FSpireEnemy& E) const { return Stopped>0&&(E.Kind!=3||Stopped>StopLength-StopBoss); }
FSpirePlant* ASpireController::Planted(int32 Kind)
{
    for(FSpirePlant& S:Plants) if(S.Kind==Kind&&S.Time>0) return &S;
    return nullptr;
}
void ASpireController::GuestActs(int32 Row,int32 Length) { GuestDo=Row; GuestTime=GuestFull=Length; }
void ASpireController::TemperGuests(FSpireHeroInfo& Me,bool bLast)
{
    if(Hero()<SpireHero::Marlowe) return;
    if(Hosts(Hero())) GuestActs(GuestJab+Combo,Combo==0?25:Combo==1?35:44);
    switch(Hero())
    {
    case SpireHero::Pilar:
        if(FSpirePlant* Twin=Planted(SpirePlant::Partner))
        {
            Twin->Face=Face; Twin->Held=22; const FVector2f At=Twin->Pos;
            Around(At,88,64,Me.Damage*3/5+(bLast?6:0),.6f); Fx.Ring(At-FVector2f(0,34),16,120,9,SpireRgb(Glassy,.7f));
        }
        break;
    case SpireHero::Cassio:
        if(Bet) { Me.Damage=Me.Damage*13/10; Me.Finisher=Me.Finisher*13/10; }
        break;
    case SpireHero::Noor:
        if(bLit) { bLit=false; Me.Damage=Me.Damage*3/2; Me.Finisher=Me.Finisher*3/2; Me.Reach+=24; Fx.Ring({X+40*Face,Y-34},20,130,11,SpireRgb(Pink)); }
        break;
    case SpireHero::Dodong:
        if(Counter) { Counter=0; Me.Damage=Me.Damage*3+10; Me.bPierce=true; Me.Power=1.6f; Me.Reach+=20; Label(X+40*Face,Y-104,TEXT("COUNTER"),Pier,2.5f); Fx.Beam({X-10*Face,Y-34},{X+100*Face,Y-34},9,13,SpireRgb(Pier)); }
        break;
    default: break;
    }
}
void ASpireController::GuestLanded(FSpireEnemy& E,int32 Damage)
{
    const bool bThird=Combo==2&&Swing==SwingMax;
    // Once a blow, however many it struck.
    const bool bFirst=LastBlow!=Ticks; LastBlow=Ticks;
    switch(Hero())
    {
    case SpireHero::Marlowe:
        if(bThird&&bFirst) { Around({X+112*Face,Y},74,80,13,1.1f,14); Fx.Ring({X+116*Face,Y-34},18,150,12,SpireRgb(Lift)); Sfx(ESpireSound::Clink,X,.8f,.8f); }
        break;
    case SpireHero::Bruno:
        if(bThird&&E.HP>0) { E.Chill=FMath::Max(E.Chill,1); E.ChillTime=FMath::Max(E.ChillTime,170); Fx.Sparks({E.X,E.Y-20},0,10,.7f,SpireRgb(Sugar)); }
        break;
    case SpireHero::Ottilie:
        if(bThird&&bFirst)
        {
            for(FSpireEnemy& O:Enemies) if(O.HP>0&&(O.X-X)*Face>0&&FMath::Abs(O.X-X)<270&&Gap(O,Y)<70&&O.Kind!=3) O.Push+=Face*7;
            Fx.Beam({X+20*Face,Y-40},{X+270*Face,Y-40},14,14,SpireRgb(Sky,.5f)); Fx.Beam({X+20*Face,Y-20},{X+230*Face,Y-20},8,17,SpireRgb(0xffffff,.4f));
        }
        break;
    case SpireHero::Cassio:
        if(!Bet||!bFirst||++BetHits<5) break;
        // It pays the stake back, and more each time in a row.
        { const int32 Paid=12+4*Luck; HP=FMath::Min(MaxHealth(),HP+Paid); Loot+=4+2*Luck; Label(X,Y-108,FString::Printf(TEXT("BET WON  +%d"),Paid),0x8affa0,2.4f); }
        Luck=FMath::Min(3,Luck+1); Bet=0; Sfx(ESpireSound::Buy,X); Around({X,Y},120,80,16+4*Luck,1.1f,24); Fx.Ring({X,Y-30},20,240,16,SpireRgb(0xffd860)); GuestActs(GuestSkillRow,48);
        break;
    default: break;
    }
}
bool ASpireController::GuestSkill()
{
    const FVector2f Chest(X,Y-32);
    if(Hosts(Hero())) GuestActs(GuestSkillRow,48);
    switch(Hero())
    {
    case SpireHero::Marlowe:
    {
        const int32 I=Nearest(X+90*Face,Y,330,-1,true);
        if(I<0) { Label(X,Y-92,TEXT("NOBODY WAITING"),0xb0a890,1.5f); Bolt=40; Casting=22; return false; }
        FSpireEnemy& E=Enemies[I];
        E.Hoist=HoistLength; E.Wind=E.Spell=0; E.Stun=FMath::Max(E.Stun,E.Kind==3?22:HoistLength+30);
        Fx.Beam({E.X,E.Y-330},{E.X,E.Y-60},5,16,SpireRgb(Lift)); Sfx(ESpireSound::Clink,E.X,1,.7f);
        break;
    }
    case SpireHero::Pilar:
        if(FSpirePlant* Twin=Planted(SpirePlant::Partner))
        {
            // They change places, and whoever stood between them is cut twice.
            const FVector2f From(X,Y), To=Twin->Pos;
            Twin->Time=0;
            const float Half=FMath::Abs(From.X-To.X)*.5f+44;
            if(FMath::Abs(From.Y-To.Y)<90) Around({(From.X+To.X)*.5f,(From.Y+To.Y)*.5f},Half,84,30,1.1f,24); else { Around(To,110,80,30,1.1f,24); Around(From,110,80,30,1.1f,24); }
            X=OldX=To.X; Y=OldY=To.Y; V=0; OnChain=0; Safe=FMath::Max(Safe,24);
            for(const FVector2f& At:{From,To}) Fx.Ring(At-FVector2f(0,32),14,140,13,SpireRgb(Glassy));
            Fx.Beam(From-FVector2f(0,32),To-FVector2f(0,32),5,17,SpireRgb(SpireHeroInfo(Hero()).Tone));
            break;
        }
        Plant(SpirePlant::Partner,{X,Y},Face,420); Bolt=18; Casting=22; Label(X,Y-96,TEXT("ENCORE WAITS"),Glassy,1.6f); Sfx(ESpireSound::Reopen,X,.7f,1.3f);
        return false;
    case SpireHero::Bruno:
        Plant(SpirePlant::Glass,{X+58*Face,FloorUnder(X+58*Face,Y-2)},Face,110);
        break;
    case SpireHero::Ottilie:
        if(Weather==0)
        {
            for(FSpireEnemy& E:Enemies) if(E.HP>0&&(E.X-X)*Face>-10&&FMath::Abs(E.X-X)<330&&Gap(E,Y)<90) { bEcho=true; Hit(E,16,true,1.2f); bEcho=false; if(E.Kind!=3) { E.Push+=Face*13; E.Wind=0; E.Stun=FMath::Max(E.Stun,24); } }
            for(FSpireShot& S:Shots) if(!S.Friendly&&(S.Pos.X-X)*Face>-20&&FMath::Abs(S.Pos.X-X)<330&&FMath::Abs(S.Pos.Y-Y)<130) { S.Vel.X=9*Face; S.Friendly=true; S.Life=95; }
            for(int32 K=0;K<4;K++) Fx.Beam({X+20*Face,Y-14-K*18.f},{X+(330-K%2*60)*Face,Y-18-K*18.f},9,14+K*2,SpireRgb(K%2?0xffffff:Sky,.5f));
            Label(X,Y-96,TEXT("WIND"),Sky,2);
        }
        else if(Weather==1)
        {
            for(int32 K=0;K<6;K++) { const float At=X+(50+K*46)*Face; Plant(SpirePlant::Hail,{At,FloorUnder(At,Y-2)},Face,18+K*7); }
            Label(X,Y-96,TEXT("HAIL"),0xe8f8ff,2);
        }
        else { Plant(SpirePlant::Fog,{X+90*Face,Y-30},Face,300); Label(X,Y-96,TEXT("FOG"),0xc0d0dc,2); }
        Weather=(Weather+1)%3;
        break;
    case SpireHero::Cassio:
        if(Bet) return false;
        if(HP<=14) { Label(X,Y-92,TEXT("NOTHING LEFT TO BET"),0xb0a890,1.5f); Bolt=40; return false; }
        HP-=10; Bet=BetLength; BetHits=0; Label(X,Y-96,TEXT("-10   LAND FIVE"),Card,2.1f); Fx.Ring({X,Y-30},16,130,14,SpireRgb(Card));
        break;
    case SpireHero::Noor:
        Plant(SpirePlant::Arrow,{X+30*Face,FloorUnder(X+30*Face,Y-2)},Face,540);
        break;
    case SpireHero::Isko:
    {
        // At whoever stands ahead; with nobody there it goes looking.
        int32 Best=-1; float Near=460;
        for(int32 I=0;I<Enemies.Num();I++) { const float D=(Enemies[I].X-X)*Face; if(Enemies[I].HP>0&&D>10&&D<Near&&FMath::Abs(Enemies[I].Y-Y)<190) { Near=D; Best=I; } }
        FVector2f Way(9.4f*Face,-4.2f);
        if(Best>=0) { Way=FVector2f(Enemies[Best].X-X-20*Face,Enemies[Best].Y-30-Chest.Y); const float Far=FMath::Max(1.f,Way.Size()); Way=Way*(10.3f/Far); }
        RollBall(Chest+FVector2f(20*Face,0),Way,14,230);
        break;
    }
    case SpireHero::Dodong:
        Lean=LeanLength; Swing=0; Push-=Face*3;
        break;
    case SpireHero::Ligaya:
    {
        int32 Back=0;
        for(FSpireShot& S:Shots)
        {
            if(S.Friendly||S.Life<=0||FMath::Abs(S.Pos.X-X)>150||FMath::Abs(S.Pos.Y-Y+30)>110) continue;
            const int32 I=Nearest(float(S.Pos.X),Y,640,-1,true);
            const FVector2D Way=I>=0?(FVector2D(Enemies[I].X,Enemies[I].Y-28)-S.Pos).GetSafeNormal():FVector2D(Face,0);
            S.Friendly=true; S.Vel=Way*(9+Rally); S.Damage=18+7*Rally; S.Life=110; ++Back;
            Fx.Ring(FVector2f(S.Pos),8,90,11,SpireRgb(Kite));
        }
        if(Back) { Rally=FMath::Min(RallyFull,Rally+1); RallyTime=RallyLength; Label(X,Y-100,FString::Printf(TEXT("RALLY %d"),Rally),Kite,2.2f); Safe=FMath::Max(Safe,14); }
        else { FSpireShot S{{X+24.*Face,Y-34.},{(9.+Rally)*Face,0},true,14+5*Rally,80}; Shots.Add(S); }
        Fx.Impact({X+34.f*Face,Y-34},float(Face),.7f,SpireRgb(Kite));
        break;
    }
    default: return false;
    }
    return true;
}
void ASpireController::RollBall(FVector2f At,FVector2f Way,int32 Worth,int32 Time)
{
    FSpirePlant S; S.Kind=SpirePlant::Ball; S.Pos=S.Old=At; S.Vel=Way; S.Worth=Worth; S.Time=S.Long=Time; S.Face=Way.X>=0?1:-1; Plants.Add(S);
}
void ASpireController::SlipAway(FSpireEnemy* E)
{
    Lean=0; Counter=CounterLength; Slipped=FMath::Min(SlipFull,Slipped+1); Safe=FMath::Max(Safe,26); Bolt=FMath::Min(Bolt,20); Freeze=FMath::Max(Freeze,5);
    if(E&&E->HP>0) { E->Recover=FMath::Max(E->Recover,18); E->Stun=FMath::Max(E->Stun,E->Kind==3?14:46); Face=E->X>=X?1:-1; }
    Label(X,Y-96,TEXT("SLIPPED"),0xfff0d0,2.3f); Fx.Ring({X,Y-32},14,150,12,SpireRgb(Pier)); Sfx(ESpireSound::Parry,X,.8f,1.3f); BoonParry(nullptr);
}
void ASpireController::GuestUltimate(int32 Blow)
{
    const FVector2f Here(X,Y);
    const uint32 Own=SpireHeroInfo(Hero()).Tone;
    switch(Hero())
    {
    case SpireHero::Marlowe:
        // The rest of it happens after the picture: time stands, and only the hero does not.
        if(Blow==1) { Stopped=StopLength; Label(X,Y-150,TEXT("OUT OF SERVICE"),Lift,3); Fx.Ring({X,Y-34},20,900,34,SpireRgb(0xdce4f0)); Bolt=0; }
        else { Fx.Ring({X,Y-34},700,30,24,SpireRgb(Lift)); Shake=FMath::Max(Shake,9.f); }
        break;
    case SpireHero::Pilar:
        Around(Here,360,120,Blow<6?13:42,Blow<6?.5f:1.6f,20);
        for(int32 K=0;K<2;K++) { const float S=(Blow+K)%2?1.f:-1.f; Fx.Beam({X-330*S,Y-14-K*36.f},{X+330*S,Y-46+K*16.f},4,14,SpireRgb(K?Glassy:Own)); }
        if(Blow==6) Fx.Ring({X,Y-30},30,660,24,SpireRgb(Own));
        break;
    case SpireHero::Bruno:
        Around(Here,340,130,88,1.9f,70); Shake=FMath::Max(Shake,18.f); ShakeAt=FVector2f(0,18); Punch=.07f;
        for(int32 K=-3;K<=3;K++) { Fx.Shatter({X+K*80.f,Y-20},K<0?-1:1,3); Fx.Sparks({X+K*80.f,Y-12},0,10,1.4f,SpireRgb(K%2?Sugar:0xfff0d8)); }
        for(FSpireEnemy& E:Enemies) if(E.HP>0&&FMath::Abs(E.X-X)<340) { E.Chill=FMath::Max(E.Chill,1); E.ChillTime=FMath::Max(E.ChillTime,240); }
        Fx.Ring({X,Y-8},40,620,24,SpireRgb(Sugar));
        break;
    case SpireHero::Ottilie:
        if(!Blow) { for(FSpireEnemy& E:Enemies) if(E.HP>0&&E.Kind!=3&&FMath::Abs(E.X-X)<460&&Gap(E,Y)<130) E.Pull=FMath::Clamp(X+(E.X>X?130.f:-130.f),E.Left,E.Right); Around(Here,460,130,8,.4f,40); for(FSpireShot& S:Shots) if(!S.Friendly) S.Life=0; }
        else if(Blow<3) { Around(Here,360,130,13,.6f,20); for(int32 K=-5;K<=5;K++) Fx.Beam({X+K*62.f+18,Y-240},{X+K*62.f,Y-6},3,10,SpireRgb(0xe8f8ff,.8f)); }
        else if(Blow==3) Plant(SpirePlant::Fog,{X,Y-30},Face,300);
        else { Around(Here,360,140,20,1.1f,30); const float At=X+(Blow==4?-150.f:Blow==5?160.f:0.f); Fx.Beam({At+24,Y-420},{At-10,Y-160},9,13,SpireRgb(0xfff0a0)); Fx.Beam({At-10,Y-170},{At,Y},9,13,SpireRgb(0xffffff)); Fx.Flash({At,Y-10},260,10,SpireRgb(0xffe880)); Shake=FMath::Max(Shake,12.f); Sfx(ESpireSound::Zap,At,1.1f,.7f); }
        break;
    case SpireHero::Cassio:
        if(!Blow) { bHeads=FMath::FRand()<.5f; Label(X,Y-150,bHeads?TEXT("DOUBLE"):TEXT("NOTHING"),bHeads?0xffe070:Card,3); break; }
        if(bHeads) { Around(Here,380,140,104,1.9f,60); Loot+=24; Label(X,Y-112,TEXT("+24 GOLD"),0xf5b83a,2.4f); for(int32 K=-4;K<=4;K++) Fx.Sparks({X+K*70.f,Y-60},0,8,1.4f,SpireRgb(0xffd860)); Fx.Ring({X,Y-30},30,720,24,SpireRgb(0xffd860)); Shake=FMath::Max(Shake,15.f); }
        else { const int32 Lost=FMath::Min(FMath::Max(0,HP-1),FMath::Max(1,MaxHealth()*3/20)); HP-=Lost; Label(X,Y-112,FString::Printf(TEXT("-%d"),Lost),Card,2.6f); Around(Here,260,120,44,1.2f,30); Nova=Nova/2; Fx.Ring({X,Y-30},30,420,20,SpireRgb(Card)); }
        break;
    case SpireHero::Noor:
        if(Blow<6)
        {
            TArray<int32> Near;
            for(int32 I=0;I<Enemies.Num();I++) if(Enemies[I].HP>0&&FMath::Abs(Enemies[I].X-X)<430&&FMath::Abs(Enemies[I].Y-Y)<130) Near.Add(I);
            const float At=Near.Num()?Enemies[Near[Blow%Near.Num()]].X:X+(Blow%2?1:-1)*(70.f+Blow*40);
            Around({At,Y},90,100,24,1,30); Fx.Beam({At-46,Y-88},{At+46,Y-88},6,20,SpireRgb(Blow%2?Pink:Tube)); Fx.Beam({At,Y-88},{At,Y-4},6,16,SpireRgb(0xffffff)); Fx.Ring({At,Y-40},16,170,14,SpireRgb(Blow%2?Tube:Pink)); Sfx(ESpireSound::Zap,At,.7f,1.3f);
        }
        else { Around(Here,430,140,46,1.6f,50); Fx.Ring({X,Y-30},30,780,24,SpireRgb(Tube)); Fx.Ring({X,Y-30},10,620,28,SpireRgb(Pink)); bLit=true; Boost=BoostLength*2; }
        break;
    case SpireHero::Isko:
        if(Blow<5) { Around(Here,330,130,14,.7f,20); for(int32 K=0;K<4;K++) { const float A=(Blow*4+K)*1.31f; Fx.Sparks({X+FMath::Cos(A)*220,Y-46+FMath::Sin(A)*44},0,6,1,SpireRgb(K%2?Own:Chalk)); } }
        else { Around(Here,340,140,40,1.6f,40); Fx.Ring({X,Y-30},30,640,22,SpireRgb(Chalk)); for(int32 K=0;K<3;K++) RollBall({X,Y-46},{(K-1)*8.f+(K==1?6.f*Face:0),-6.f-K},12,170); }
        break;
    case SpireHero::Dodong:
    {
        const FVector2f Front(X+76*Face,Y);
        if(Blow<10) { Around(Front,118,86,8+2*Slipped,.35f,16); Fx.Impact({X+FMath::FRandRange(50.f,120.f)*Face,Y-FMath::FRandRange(16.f,56.f)},float(Face),.5f,SpireRgb(Pier)); break; }
        Around({X+110*Face,Y},190,120,52+8*Slipped,2.1f,70); Slipped=0; Shake=FMath::Max(Shake,17.f); ShakeAt=FVector2f(17.f*Face,0); Punch=.07f;
        Fx.Beam({X,Y-34},{X+300*Face,Y-34},26,16,SpireRgb(Pier,.7f)); Fx.Ring({X+120*Face,Y-34},24,480,20,SpireRgb(0xfff0d0));
        break;
    }
    case SpireHero::Ligaya:
    {
        const float S=Blow%2?-1.f:1.f;
        Around(Here,400,130,Blow<5?9+4*Blow:58,Blow<5?.6f:1.9f,24);
        Fx.Beam({X-380*S,Y-90},{X+380*S,Y-20},4+Blow*1.4f,15,SpireRgb(Blow<5?Kite:0xffffff));
        if(Blow==5) { Fx.Ring({X+90*Face,Y-10},30,640,22,SpireRgb(Kite)); Shake=FMath::Max(Shake,15.f); Rally=RallyFull; RallyTime=RallyLength; }
        break;
    }
    default: break;
    }
}
void ASpireController::GuestFrame()
{
    const int32 Last=(UltLength-Ulting)*36/UltLength, Prior=(UltLength-Ulting-1)*36/UltLength;
    for(int32 F=Prior+1;F<=Last;F++)
    {
        const int32 Blow=GuestBeat(Hero(),F);
        if(Blow<0) continue;
        if(!Blow) Unleash();
        GuestUltimate(Blow);
    }
}
void ASpireController::Resume(bool bBosses)
{
    // Everything that was dealt while nothing moved arrives together, as one number.
    const bool bWas=bEcho; bEcho=true;
    for(int32 I=0;I<Enemies.Num();I++)
    {
        FSpireEnemy& E=Enemies[I];
        if(!E.Held||(bBosses&&E.Kind!=3)) continue;
        const int32 Sum=E.Held; E.Held=0;
        if(E.HP<=0) continue;
        Hit(E,FMath::Max(1,Sum-3*Profile->Power),true,1.7f);
        Fx.Ring({E.X,E.Y-34},16,220,16,SpireRgb(Lift));
    }
    bEcho=bWas;
}
void ASpireController::StepGuests()
{
    if(Stopped)
    {
        --Stopped;
        if(Stopped==StopLength-StopBoss) Resume(true);
        if(!Stopped) { Resume(false); Fx.Ring({X,Y-34},60,900,26,SpireRgb(Lift)); Sfx(ESpireSound::Toll,X,.9f,1.4f); Shake=FMath::Max(Shake,10.f); }
        else if(Stopped%60==0) Sfx(ESpireSound::Clink,X,.5f,.6f);
    }
    for(FSpireEnemy& E:Enemies)
    {
        if(!E.Hoist||--E.Hoist||E.HP<=0) continue;
        const float At=E.X, Floor=E.Y;
        Around({At,Floor},70,70,46,1.7f,50); Fx.Dust({At,Floor},0,18,1.8f); Fx.Ring({At,Floor-8},16,210,15,SpireRgb(Lift)); Shake=FMath::Max(Shake,9.f); ShakeAt=FVector2f(0,9); Sfx(ESpireSound::Slam,At);
    }
    if(GuestTime) --GuestTime;
    bool bNear=GuestTime>0;
    if(Hosts(Hero())) for(const FSpireEnemy& E:Enemies) bNear|=E.HP>0&&E.bSeen&&FMath::Abs(E.X-X)<430&&Gap(E,Y)<140;
    GuestIn=FMath::Clamp(GuestIn+(bNear?1:-1),0,int32(GuestStep)); bGuestNear=bNear;
    if(Lean) --Lean;
    if(Counter) --Counter;
    if(Boost) --Boost;
    if(RallyTime&&!--RallyTime) Rally=0;
    if(Bet&&!--Bet) { Luck=0; Label(X,Y-96,TEXT("BET LOST"),Card,2.1f); Sfx(ESpireSound::Smash,X,.6f,.8f); }
}
void ASpireController::StepGuestPlant(FSpirePlant& S)
{
    using namespace SpirePlant;
    const int32 Age=S.Long-S.Time;
    switch(S.Kind)
    {
    case Partner:
        if(S.Held) --S.Held;
        if(!S.Time) Fx.Ring(S.Pos-FVector2f(0,34),90,14,14,SpireRgb(Glassy));
        break;
    case Glass:
        for(FSpireShot& O:Shots) if(!O.Friendly&&O.Life>0&&FMath::Abs(O.Pos.X-S.Pos.X)<24&&O.Pos.Y>S.Pos.Y-104&&O.Pos.Y<S.Pos.Y+8) { O.Life=0; Fx.Sparks(FVector2f(O.Pos),0,8,.7f,SpireRgb(Sugar)); Sfx(ESpireSound::Clink,S.Pos.X,.6f,1.6f); }
        if(Age>8) for(FSpireEnemy& E:Enemies) if(E.HP>0&&E.Kind!=3&&FMath::Abs(E.X-S.Pos.X)<30&&FMath::Abs(E.Y-S.Pos.Y)<60) E.Push+=S.Face*1.4f;
        if(Age==8) Around(S.Pos,40,80,12,1);
        if(!S.Time)
        {
            Around({S.Pos.X+120*S.Face,S.Pos.Y},140,86,40,1.4f,30); Shake=FMath::Max(Shake,7.f); Sfx(ESpireSound::Shatter,S.Pos.X,1.1f);
            for(int32 K=0;K<5;K++) { Fx.Shatter({S.Pos.X+K*22.f*S.Face,S.Pos.Y-16-K*14.f},float(S.Face),2); Fx.Beam({S.Pos.X,S.Pos.Y-10-K*18.f},{S.Pos.X+(210+K%2*40)*S.Face,S.Pos.Y-14-K*16.f},4,12,SpireRgb(K%2?0xffffff:Sugar)); }
        }
        break;
    case Hail:
        if(!S.Time) { Around(S.Pos,40,90,17,.9f,14); Fx.Shatter(S.Pos-FVector2f(0,8),1,1); Fx.Sparks(S.Pos,0,8,1,SpireRgb(0xe8f8ff)); Sfx(ESpireSound::Clink,S.Pos.X,.5f,1.1f); }
        break;
    case Fog:
        // Nobody inside finds the time to aim.
        for(FSpireEnemy& E:Enemies) if(E.HP>0&&FMath::Abs(E.X-S.Pos.X)<175&&FMath::Abs(E.Y-30-S.Pos.Y)<100)
        {
            E.Chill=FMath::Max(E.Chill,1); E.ChillTime=FMath::Max(E.ChillTime,20);
            if(E.Kind!=3&&E.Wind&&Age%50==0) { E.Wind=0; E.Cool=FMath::Max(E.Cool,40); Label(E.X,E.Y-96,TEXT("?"),0xc0d0dc,2.2f); }
        }
        break;
    case Arrow:
        if(FMath::Abs(X-S.Pos.X)<34&&FMath::Abs(Y-S.Pos.Y)<80&&Boost<BoostLength-20) { if(!Boost) { Fx.Ring({X,Y-30},14,120,12,SpireRgb(Tube)); Sfx(ESpireSound::Dash,X,.7f,1.3f); } Boost=BoostLength; bLit=true; }
        for(FSpireShot& O:Shots) if(O.Friendly&&O.Life>0&&FMath::Abs(O.Pos.X-S.Pos.X)<14&&FMath::Abs(O.Pos.Y-S.Pos.Y+40)<60&&FMath::Abs(O.Vel.X)<13) { O.Vel*=1.5; O.Damage=O.Damage*3/2; }
        if(Age%40==20) Around(S.Pos,46,70,9,.3f,8);
        break;
    case Ball:
    {
        const float Fast=S.Vel.Size();
        FVector2f Next=S.Pos+S.Vel;
        const float Floor=FloorUnder(S.Pos.X,S.Pos.Y-4)-9, High=Floor-290;
        bool bBounce=false;
        if(Next.X<RoomLow()||Next.X>RoomHigh()||InRock(Next.X,S.Pos.Y)) { S.Vel.X=-S.Vel.X; bBounce=true; }
        if((Next.Y>Floor&&S.Vel.Y>0)||(Next.Y<High&&S.Vel.Y<0)) { S.Vel.Y=-S.Vel.Y; bBounce=true; }
        S.Pos+=S.Vel; S.Pos.Y=FMath::Min(S.Pos.Y,Floor);
        for(int32 I=0;I<Enemies.Num();I++)
        {
            FSpireEnemy& E=Enemies[I];
            if(E.HP<=0||FMath::Abs(E.X-S.Pos.X)>30||(E.Kind==3?Gap(E,S.Pos.Y)>20:FMath::Abs(E.Y-28-S.Pos.Y)>38)||(E.Shadowed==Ball&&E.ShadowTime)) continue;
            E.Shadowed=Ball; E.ShadowTime=26;
            bEcho=true; Hit(E,S.Worth+5*FMath::Min(S.Held,6),true,.7f); bEcho=false;
            // On to whoever stands closest, or back the way it came.
            int32 Best=-1; float Near=420;
            for(int32 J=0;J<Enemies.Num();J++) if(J!=I&&Enemies[J].HP>0) { const float D=FMath::Abs(Enemies[J].X-S.Pos.X)+FMath::Abs(Enemies[J].Y-28-S.Pos.Y); if(D<Near) { Near=D; Best=J; } }
            if(Best>=0) { FVector2f Way(Enemies[Best].X-S.Pos.X,Enemies[Best].Y-30-S.Pos.Y); const float Far=FMath::Max(1.f,Way.Size()); S.Vel=Way*(Fast/Far); } else S.Vel.X=-S.Vel.X;
            bBounce=true; break;
        }
        if(bBounce) { ++S.Held; Fx.Sparks(S.Pos,0,5,.7f,SpireRgb(Chalk)); Fx.Ring(S.Pos,5,50,8,SpireRgb(Chalk)); Sfx(ESpireSound::Clink,S.Pos.X,.4f,1.5f+.08f*FMath::Min(S.Held,8)); if(S.Held>12) S.Time=0; }
        if(S.Time<=0) Fx.Ring(S.Pos,6,90,12,SpireRgb(Chalk));
        break;
    }
    default: break;
    }
}
void ASpireController::ResetGuests(bool bRun)
{
    Stopped=GuestTime=GuestIn=Lean=Counter=Boost=Bet=BetHits=0; bLit=bGuestNear=false; LastBlow=-1;
    if(bRun) Luck=Weather=Slipped=Rally=RallyTime=0;
}

float ASpireHUD::HoistUp(const FSpireEnemy& E)
{
    if(!E.Hoist) return 0;
    const float Age=float(ASpireController::HoistLength-E.Hoist);
    return Age<12?0:Age<34?118*FMath::Sin((Age-12)/22*1.57f):118*FMath::Max(0.f,1-FMath::Square((Age-34)/float(ASpireController::HoistLength-34)));
}
void ASpireHUD::DrawGuest(FSpirePainter& P,const ASpireController& A,FVector2f At,float Alpha,float Time)
{
    // Behind its host, or wherever it was asked to wait.
    if(!A.Hosts(A.Hero())||A.Ulting||A.Phase!=ESpirePhase::Run||A.Leaving||A.Emerge) return;
    const int32 Look=A.WornSkin(A.Hero());
    const uint32 Own=SpireHeroInfo(A.Hero()).Tone;
    for(const FSpirePlant& S:A.Plants) if(S.Kind==SpirePlant::Partner)
    {
        const FSpireFrame* F=Art.Guest(A.Hero(),Look,S.Held?4:0,S.Held?1-S.Held/22.f:FMath::Frac(Time));
        const FVector2f To=S.Pos+FVector2f(0,2);
        P.Soft(Art.Glow,To-FVector2f(0,34),FVector2f(150,150),SpireRgb(Glassy,.4f)); P.Rect(To.X-20,To.Y-112,40*float(S.Time)/S.Long,3,SpireRgb(Glassy,.9f));
        if(F) P.Sprite(*F,To,FLinearColor(1,1,1,S.Time<60&&S.Time/6%2?.5f:.95f),S.Face<0);
        return;
    }
    if(!A.GuestIn) return;
    int32 Row=GuestIdle; float K=FMath::Frac(Time);
    if(A.GuestTime) { Row=A.GuestDo; K=1-float(A.GuestTime)/FMath::Max(1,A.GuestFull); }
    else if(A.GuestIn<A.GuestStep) { Row=A.bGuestNear?GuestArrive:GuestLeave; K=A.bGuestNear?float(A.GuestIn)/A.GuestStep:1-float(A.GuestIn)/A.GuestStep; }
    if(const FSpireFrame* F=Art.Guest(A.Hero(),Look,Row,FMath::Min(K,.999f)))
    {
        P.Soft(Art.Glow,At-FVector2f(20.f*A.Face,50),FVector2f(210,190),SpireRgb(Own,.16f));
        P.Sprite(*F,At,FLinearColor(1,1,1,(A.GuestTime?.96f:.62f)*Alpha),A.Face<0);
    }
}
void ASpireHUD::DrawGuestThings(FSpirePainter& P,const ASpireController& A,FVector2f At,float Time)
{
    // What the nine carry about them.
    if(A.Lean) P.Arc(At-FVector2f(6.f*A.Face,32),44,5,-120,120,A.Face,SpireRgb(Pier,.8f),SpireRgb(0xffffff,.6f),.6f);
    if(A.Counter) { P.Soft(Art.Star,At+FVector2f(16.f*A.Face,-34),FVector2f(1,1)*(56+12*FMath::Sin(Time*18)),SpireRgb(Pier),Time*5); P.Soft(Art.Glow,At-FVector2f(0,32),FVector2f(120,120),SpireRgb(Pier,.4f)); }
    if(A.Boost) for(int32 I=0;I<3;I++) { const float K=FMath::Frac(Time*2.4f+I*.33f); P.Line(At+FVector2f(-(18+60*K)*A.Face,-14.f-I*17),At+FVector2f(-(40+70*K)*A.Face,-14.f-I*17),3,1,SpireRgb(I%2?Pink:Tube,1-K),SpireRgb(I%2?Pink:Tube,0)); }
    if(A.Bet) for(int32 I=0;I<5;I++)
    {
        const FVector2f Q=At+FVector2f((I-2)*17.f,-98-4*FMath::Sin(Time*4+I));
        const bool bWon=I<A.BetHits;
        P.Rect(Q.X-7,Q.Y-10,14,20,SpireRgb(0x140c14)); P.Rect(Q.X-6,Q.Y-9,12,18,SpireRgb(bWon?0xfff0c0:0x4a2430)); if(bWon) P.Rect(Q.X-2,Q.Y-3,5,6,SpireRgb(Card));
    }
}
void ASpireHUD::DrawHalted(FSpirePainter& P,const ASpireController& A,const FSpireEnemy& E,const FSpireFrame& F,FVector2f At,float Size,float Time)
{
    if(E.Hoist)
    {
        // The cage closes from above before it moves.
        const float Age=float(A.HoistLength-E.Hoist), Shut=FMath::Min(1.f,Age/10), Wide=E.Kind==3?74.f:40.f, Tall=E.Kind==3?150.f:92.f;
        const FVector2f Q=At-FVector2f(0,(1-Shut)*190);
        P.Line(Q-FVector2f(0,Tall),Q-FVector2f(0,Tall+420),3,3,SpireRgb(0x3a2c18),SpireRgb(0x3a2c18,0));
        P.Rect(Q.X-Wide-3,Q.Y-Tall-6,Wide*2+6,11,SpireRgb(0x2a1c10)); P.Rect(Q.X-Wide,Q.Y-Tall-4,Wide*2,6,SpireRgb(Lift)); P.Rect(Q.X-Wide-3,Q.Y-4,Wide*2+6,10,SpireRgb(0x2a1c10)); P.Rect(Q.X-Wide,Q.Y-2,Wide*2,5,SpireRgb(Lift));
        for(int32 I=0;I<=6;I++) P.Rect(Q.X-Wide+I*Wide/3-1.5f,Q.Y-Tall,3,Tall,SpireRgb(I%3?0xb07820:Lift,.9f));
    }
    if(!A.Halted(E)) return;
    P.Sprite(F,At,FLinearColor(.36f,.42f,.52f,.5f),E.Face<0,Size,0,true);
    if(E.Held) P.Text(FString::FromInt(E.Held),At.X,At.Y-(E.Kind==3?168:110),SpireRgb(Lift),2.6f,.5f);
}
void ASpireHUD::DrawGuestPlant(FSpirePainter& P,const ASpireController& A,const FSpirePlant& S,FVector2f At,float Time)
{
    using namespace SpirePlant;
    const float Age=float(S.Long-S.Time), K=Age/FMath::Max(1,S.Long);
    switch(S.Kind)
    {
    case Glass:
    {
        const float Up=FMath::Min(1.f,Age/8), Crack=FMath::Max(0.f,K-.6f)*2.5f, Jig=Crack>0?FMath::Sin(Time*60)*Crack*1.6f:0;
        P.Soft(Art.Glow,At-FVector2f(0,50),FVector2f(130,170),SpireRgb(Sugar,.35f));
        for(int32 I=0;I<3;I++) { const float W=18.f-I*4, H=(100.f-I*8)*Up; P.Fade(At.X-W*.5f+Jig,At.Y-H,W,H,SpireRgb(I==0?0xc83c7c:I==1?Sugar:0xffd8ec,.72f),SpireRgb(I==0?0x8a2858:I==1?0xe05a98:Sugar,.8f)); }
        P.Rect(At.X-5+Jig,At.Y-92*Up,3,70*Up,SpireRgb(0xffffff,.8f));
        for(int32 I=0;I<int32(Crack*6);I++) P.Line(At+FVector2f((I%2?6.f:-6.f)+Jig,-18.f-I*14),At+FVector2f((I%2?-5.f:7.f)+Jig,-28.f-I*14),2,1,SpireRgb(0xffffff),SpireRgb(0xffffff));
        break;
    }
    case Hail:
    {
        const float Drop=FMath::Max(0.f,1-S.Time/12.f);
        P.Soft(Art.Hoop,At-FVector2f(0,2),FVector2f(74,18),SpireRgb(Sky,.35f+.5f*K));
        if(Drop>0) { const FVector2f Q=At-FVector2f(-60*(1-Drop),300*(1-Drop)+12); P.Line(Q,Q+FVector2f(14,-60),12,1,SpireRgb(0xd8f0ff,.8f),SpireRgb(Sky,0)); P.Soft(Art.Disc,Q,FVector2f(20,20),SpireRgb(0xffffff),0,false); }
        break;
    }
    case Fog:
    {
        const float O=FMath::Min(1.f,FMath::Min(S.Time/40.f,Age/16));
        for(int32 I=0;I<7;I++) P.Soft(Art.Puff,At+FVector2f(FMath::Sin(Time*.5f+I*1.9f)*40+(I-3)*46.f,20+FMath::Sin(Time*.7f+I)*12-(I%3)*26.f),FVector2f(190,100),SpireRgb(I%2?0xc8d6e2:0x90a4b8,.3f*O),Time*.2f+I,false);
        break;
    }
    case Arrow:
    {
        const bool bOn=S.Time>60||S.Time/5%2; const float O=bOn?1.f:.3f, F=float(S.Face), Bob=3*FMath::Sin(Time*4);
        P.Rect(At.X-2,At.Y-46,4,46,SpireRgb(0x1a2030)); P.Soft(Art.Glow,At-FVector2f(0,60),FVector2f(150,110),SpireRgb(Tube,.5f*O)); P.Soft(Art.Hoop,At-FVector2f(0,2),FVector2f(92,22),SpireRgb(Pink,.5f*O));
        for(int32 I=0;I<2;I++) { const float W=I?2.4f:6.f; const FLinearColor C=I?SpireRgb(0xffffff,O):SpireRgb(Tube,.8f*O); const FVector2f Q=At-FVector2f(0,62-Bob); P.Line(Q-FVector2f(30*F,0),Q+FVector2f(28*F,0),W,W,C,C); P.Line(Q+FVector2f(28*F,0),Q+FVector2f(10*F,-15),W,W,C,C); P.Line(Q+FVector2f(28*F,0),Q+FVector2f(10*F,15),W,W,C,C); }
        break;
    }
    case Ball:
    {
        static const uint32 Tones[]={0xffe060,0xff5a8a,0x4ac0ff,0x8affa0,0xff8a3c};
        const uint32 Tone=Tones[S.Held%5]; const float R=17+FMath::Min(S.Held,6)*1.4f;
        P.Line(At-S.Vel*4.f,At,2,R*.8f,SpireRgb(Tone,0),SpireRgb(Tone,.6f)); P.Soft(Art.Glow,At,FVector2f(80,80),SpireRgb(Tone,.6f));
        P.Soft(Art.Disc,At,FVector2f(R+4,R+4),SpireRgb(0x140c18),0,false); P.Soft(Art.Disc,At,FVector2f(R,R),SpireRgb(Tone),0,false); P.Soft(Art.Disc,At-FVector2f(3,3),FVector2f(6,6),SpireRgb(0xffffff),0,false);
        break;
    }
    default: break;
    }
}
void ASpireHUD::DrawGuestStatus(FSpirePainter& P,const ASpireController& A,float Time)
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
    static const TCHAR* Next[]={TEXT("NEXT  WIND"),TEXT("NEXT  HAIL"),TEXT("NEXT  FOG")};
    switch(A.Hero())
    {
    case SpireHero::Marlowe: if(A.Stopped) Clock(TEXT("TIME STOPPED"),float(A.Stopped)/A.StopLength,Lift); break;
    case SpireHero::Ottilie: P.Text(Next[A.Weather],26,62,SpireRgb(SpireHeroInfo(A.Hero()).Tone),1.4f); break;
    case SpireHero::Cassio: if(A.Bet) Clock(TEXT("SIDE BET"),float(A.Bet)/A.BetLength,Card); else Pips(TEXT("LUCK"),A.Luck,3,0xffd860,72); break;
    case SpireHero::Dodong: Pips(TEXT("SLIPS"),A.Slipped,A.SlipFull,Pier,78); break;
    case SpireHero::Ligaya: Pips(TEXT("RALLY"),A.Rally,A.RallyFull,Kite,78); break;
    default: break;
    }
}
bool ASpireHUD::DrawGuestPower(FSpirePainter& P,int32 Who,bool bUltimate,FVector2f At,float S,uint32 Tint,float Alpha)
{
    const uint32 Tone=Tint==0xffffff?SpireHeroInfo(Who).Tone:Tint;
    const FLinearColor Ink=SpireRgb(Tint,Alpha), Own=SpireRgb(Tone,Alpha);
    auto Cut=[&](float X0,float Y0,float X1,float Y1,float W0,float W1,const FLinearColor& C){ P.Line(At+FVector2f(X0,Y0)*S,At+FVector2f(X1,Y1)*S,W0*S,W1*S,C,C); };
    auto Dot=[&](float X0,float Y0,float R,const FLinearColor& C){ P.Soft(Art.Disc,At+FVector2f(X0,Y0)*S,FVector2f(R,R)*S,C,0,false); };
    auto Loop=[&](float X0,float Y0,float R,float W,float From,float To,const FLinearColor& C){ P.Arc(At+FVector2f(X0,Y0)*S,R*S,W*S,From,To,1,C,C,1); };
    switch(Who)
    {
    case SpireHero::Marlowe:
        // A dial with its hand torn off; a lift cage.
        if(bUltimate) { Loop(0,0,.37f,.07f,0,360,Ink); Cut(0,0,0,-.26f,.07f,.04f,Own); Cut(0,0,.17f,.1f,.07f,.04f,Own); Cut(-.38f,.38f,.38f,-.38f,.05f,.05f,Own); return true; }
        Cut(-.3f,-.26f,.3f,-.26f,.09f,.09f,Ink); Cut(-.3f,.32f,.3f,.32f,.09f,.09f,Ink); for(int32 I=-1;I<=1;I++) Cut(I*.25f,-.24f,I*.25f,.3f,.06f,.06f,I?Ink:Own); Cut(0,-.42f,0,-.28f,.05f,.05f,Own); return true;
    case SpireHero::Pilar:
        if(bUltimate) { for(const float Q:{-1.f,1.f}) { Dot(Q*.2f,-.26f,.17f,Q<0?Ink:Own); Cut(Q*.2f,-.16f,Q*.05f,.1f,.13f,.09f,Q<0?Ink:Own); Cut(Q*.05f,.1f,Q*.3f,.38f,.1f,.04f,Q<0?Ink:Own); } return true; }
        Cut(-.36f,-.14f,.3f,-.14f,.07f,.07f,Ink); Cut(.14f,-.3f,.36f,-.13f,.06f,.06f,Ink); Cut(.36f,.16f,-.3f,.16f,.07f,.07f,Own); Cut(-.14f,.32f,-.36f,.15f,.06f,.06f,Own); return true;
    case SpireHero::Bruno:
        if(bUltimate) { Cut(-.3f,.32f,.3f,.32f,.13f,.13f,Ink); Cut(-.2f,.16f,.2f,.16f,.16f,.16f,Own); Cut(-.11f,-.02f,.11f,-.02f,.16f,.16f,Ink); Dot(0,-.22f,.2f,Own); return true; }
        Cut(-.1f,.36f,-.1f,-.34f,.2f,.14f,Own); for(int32 I=0;I<3;I++) Cut(.08f,-.2f+I*.2f,.38f,-.26f+I*.26f,.13f,.01f,Ink); return true;
    case SpireHero::Ottilie:
        Dot(-.13f,-.1f,.3f,Ink); Dot(.1f,-.16f,.38f,Ink); Cut(-.24f,0,.27f,0,.17f,.17f,Ink);
        if(bUltimate) { Cut(.04f,.06f,-.1f,.24f,.1f,.08f,Own); Cut(-.1f,.24f,.1f,.22f,.06f,.06f,Own); Cut(.1f,.2f,-.04f,.44f,.08f,.01f,Own); return true; }
        for(int32 I=-1;I<=1;I++) Cut(I*.17f+.03f,.16f,I*.17f-.05f,.36f,.06f,.04f,Own); return true;
    case SpireHero::Cassio:
        if(bUltimate) { Loop(0,0,.35f,.09f,0,360,Ink); Cut(0,-.2f,.13f,0,.02f,.02f,Own); Cut(0,-.2f,0,.2f,.02f,.02f,Own); Cut(-.13f,0,.13f,0,.3f,.3f,Own); return true; }
        Cut(-.17f,-.3f,-.07f,.28f,.34f,.34f,Own); Cut(.12f,-.26f,.12f,.32f,.36f,.36f,Ink); Dot(.12f,.03f,.17f,Own); return true;
    case SpireHero::Noor:
        if(bUltimate) { for(int32 I=0;I<3;I++) { Cut(-.34f+I*.06f,-.26f+I*.26f,.3f-I*.05f,-.26f+I*.26f,.17f,.17f,I%2?Ink:Own); } return true; }
        Cut(-.38f,0,.3f,0,.1f,.1f,Ink); Cut(.36f,0,.08f,-.28f,.1f,.08f,Own); Cut(.36f,0,.08f,.28f,.1f,.08f,Own); return true;
    case SpireHero::Isko:
        if(bUltimate) { for(int32 R=0;R<3;R++) for(int32 I=0;I<=R;I++) Dot((I-R*.5f)*.27f,-.22f+R*.23f,.24f,(R+I)%2?Own:Ink); return true; }
        Cut(-.4f,.4f,0,0,.09f,.04f,Ink); Dot(.17f,-.17f,.34f,Own); Dot(.13f,-.21f,.1f,Ink); return true;
    case SpireHero::Dodong:
        if(bUltimate) { Dot(.06f,0,.56f,Ink); Cut(-.4f,.16f,-.12f,.08f,.2f,.26f,Own); for(int32 I=0;I<3;I++) Cut(.1f,-.13f+I*.13f,.3f,-.13f+I*.13f,.03f,.03f,Own); return true; }
        Dot(-.16f,-.24f,.2f,Ink); Cut(-.14f,-.12f,.1f,.32f,.2f,.13f,Ink); Loop(.06f,-.08f,.34f,.06f,-70,50,Own); return true;
    case SpireHero::Ligaya:
        if(bUltimate) { Dot(.18f,-.18f,.32f,Ink); for(int32 I=0;I<3;I++) Cut(-.38f+I*.12f,.12f+I*.13f,.02f+I*.05f,-.1f+I*.1f,.02f,.08f,Own); return true; }
        Loop(.08f,-.12f,.25f,.07f,0,360,Ink); Cut(-.1f,.08f,-.34f,.36f,.09f,.09f,Ink); Cut(-.1f,-.12f,.26f,-.12f,.025f,.025f,Own); Cut(.08f,-.3f,.08f,.06f,.025f,.025f,Own); return true;
    default: return false;
    }
}
