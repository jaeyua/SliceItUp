#include "SpireLoot.h"
#include "Spire.h"
#include "SpirePaint.h"

// Chest loot, curios, buffs and bombs; and picking a run up again from the start of the floor.

const FSpireItemInfo& SpireItemInfo(int32 Item)
{
    static const FSpireItemInfo Info[SpireItem::Count]={
        {TEXT("COINS"),TEXT(""),0xf5b83a},{TEXT("PURSE"),TEXT(""),0xffd860},
        {TEXT("POTION"),TEXT("HEALS"),0xff7a8a},{TEXT("BIG POTION"),TEXT("HEALS A LOT"),0xff5a6a},
        {TEXT("OLD KEY"),TEXT("OPENS ONE LOCKED DOOR"),0xf5b83a},{TEXT("WHETSTONE"),TEXT("10% MORE DAMAGE FOR THIS RUN"),0xffd8a0},
        {TEXT("LUCKY DIE"),TEXT("SWAPS THE THREE CARDS ONCE"),0xf2ead2},{TEXT("TONIC"),TEXT("30% MORE DAMAGE FOR TWO FIGHTS"),0xff9ac0},
        {TEXT("SECONDHAND"),TEXT("THE BLOW THAT WOULD KILL YOU IS TAKEN BACK, ONCE"),0x9ad8ff},
        {TEXT("WRONG MAP"),TEXT("SHOWS EVERY CHEST AND OPENS CRACKED WALLS"),0xe0c890},
        {TEXT("RUDE BELL"),TEXT("20 HITS WITHOUT BEING HURT: IT RINGS AND STUNS EVERYONE"),0xffc060},
        {TEXT("BORROWED SHOE"),TEXT("ONE MORE JUMP IN THE AIR"),0xc89aff},
        {TEXT("MOTH COIN"),TEXT("LOOT FLIES TO YOU AND ZAPS A FOE ON THE WAY"),0xffe08a},
        {TEXT("LOUD SPOON"),TEXT("WHATEVER YOU THROW EXPLODES"),0xff8a3a},
        {TEXT("SALTED HEART"),TEXT("POTIONS HEAL HALF AS MUCH AGAIN AND FREEZE FOES NEAR YOU"),0xff8aa0},
        {TEXT("INK EGG"),TEXT("FLOATS ALONG AND SPITS AT FOES"),0x9a7aff},
        {TEXT("KIND UMBRELLA"),TEXT("TAKES THE FIRST HIT OF EVERY SEALED FIGHT"),0x7dffe0},
        {TEXT("SOAP STAR"),TEXT("HOLD JUMP TO DRIFT DOWN SLOWLY"),0xd8f4ff},
        {TEXT("ODD MIRROR"),TEXT("CHESTS HOLD ONE MORE THING"),0xc8d8ff},
        {TEXT("UNPAID BILL"),TEXT("WIN A SEALED FIGHT UNHURT FOR DOUBLE GOLD"),0xffe6b0},
        {TEXT("QUICKSILVER"),TEXT("FASTER, AND ENERGY NEVER RUNS OUT"),0xc8f0ff},{TEXT("GIANT'S BREATH"),TEXT("HITS LAND 40% HARDER"),0xffb050},
        {TEXT("STONE SKIN"),TEXT("TAKE HALF DAMAGE"),0xb8b0a0},{TEXT("RED SUPPER"),TEXT("HITS HEAL A LITTLE"),0xff4a5a},
        {TEXT("SECOND VOICE"),TEXT("HITS LAND AGAIN, SOFTER"),0xc89aff},{TEXT("STORM IN A BOTTLE"),TEXT("LIGHTNING STRIKES NEAR YOU"),0x7ac8ff},
        {TEXT("EMBER POT"),TEXT("KEEPS BURNING"),0xff7a2a},{TEXT("FROST BELL"),TEXT("FREEZES EVERYONE NEAR"),0xbfeaff},
        {TEXT("THUNDER JAR"),TEXT("JUMPS FROM FOE TO FOE"),0x7ac8ff},{TEXT("VENOM FLASK"),TEXT("LEAVES A POISON CLOUD"),0x9adf4a},
        {TEXT("POCKET HOLE"),TEXT("PULLS THEM IN, THEN BURSTS"),0xa070ff},{TEXT("LOUD CHICKEN"),TEXT("FOES CHASE IT UNTIL IT GOES OFF"),0xffe08a},
        {TEXT("OLD FAITHFUL"),TEXT("ONE BIG PLAIN BLAST"),0xffa040},{TEXT("PIN PEAR"),TEXT("BOUNCES TWICE, THEN GOES OFF"),0x8adf4a},
        {TEXT("BUNDLE OF TROUBLE"),TEXT("THREE BLASTS IN A ROW"),0xff5a4a},{TEXT("FLASH BULB"),TEXT("BLINDS EVERYONE FOR 3 SECONDS"),0xfff0a0},
        {TEXT("SMOKE TIN"),TEXT("FOES LOSE YOU WHILE YOU STAND IN IT"),0xb8c8d8},{TEXT("FIRE BOTTLE"),TEXT("SETS THE FLOOR ON FIRE"),0xff8a3a},
        {TEXT("STOMP PLATE"),TEXT("WAITS FOR SOMEBODY TO STEP ON IT"),0xc8a050},{TEXT("JAM JAR"),TEXT("STICKS TO A FOE, THEN BURSTS"),0xff4a6a},
        {TEXT("POPCORN SHELL"),TEXT("SPLITS INTO EIGHT"),0xffe6a0},{TEXT("SECOND THOUGHTS"),TEXT("FLIES OUT, COMES BACK, GOES OFF ON THE WAY"),0x4adfb0},
        {TEXT("RUNAWAY BOOT"),TEXT("RUNS UNTIL IT KICKS SOMETHING"),0xff9a50},{TEXT("BAD BALLOON"),TEXT("DROPS AN ANVIL ON A FOE"),0xff8ac0},
        {TEXT("HEAVY BUN"),TEXT("PINS EVERYONE NEAR TO THE FLOOR"),0xc88aff},{TEXT("PAINT SHELL"),TEXT("PAINTED FOES TAKE 30% MORE DAMAGE"),0x5affd0},
        {TEXT("BIRTHDAY SURPRISE"),TEXT("FIVE CANDLES, THEN A HUGE BLAST"),0xff9ad8},{TEXT("QUACKSHOT"),TEXT("BOUNCES UNTIL YOU THROW AGAIN"),0xffe04a}};
    return Info[FMath::Clamp(Item,0,int32(SpireItem::Count)-1)];
}

int32 ASpireController::RollItem(bool bRich) const
{
    using namespace SpireItem;
    float Odds[Count]={};
    Odds[Coins]=30; Odds[Purse]=bRich?16:9; Odds[Potion]=15; Odds[BigPotion]=bRich?5:2; Odds[Key]=Keys?1:4; Odds[Whetstone]=bRich?4:1.2f; Odds[Die]=3; Odds[Tonic]=3;
    for(int32 I=0;I<int32(SpireItem::Curios);I++) if(!Has(Curio0+I)) Odds[Curio0+I]=bRich?1.3f:.35f;
    for(int32 I=0;I<Buffs;I++) Odds[Buff0+I]=2.2f;
    for(int32 I=0;I<Bombs;I++) Odds[Bomb0+I]=Bomb0+I==Cake?(bRich?.8f:.3f):1.15f;
    float All=0;
    for(const float Q:Odds) All+=Q;
    float At=FMath::FRandRange(0.f,All);
    for(int32 I=0;I<Count;I++) { At-=Odds[I]; if(At<=0&&Odds[I]>0) return I; }
    return Coins;
}
void ASpireController::Spill(FVector2f At,int32 Num,bool bRich)
{
    TArray<int32> Out; Draw(Out,Num,bRich); SpillThese(At,Out);
}
void ASpireController::Draw(TArray<int32>& Out,int32 Num,bool bRich) const
{
    for(int32 I=0;I<Num;I++)
    {
        int32 Item=RollItem(bRich);
        // Never the same thing twice from one chest, money aside.
        for(int32 Try=0;Try<6&&Item>SpireItem::Purse&&Out.Contains(Item);Try++) Item=RollItem(bRich);
        Out.Add(Item);
    }
}
void ASpireController::SpillThese(FVector2f At,const TArray<int32>& Out)
{
    for(int32 I=0;I<Out.Num();I++) NewFinds.Add({At,FVector2f((I-(Out.Num()-1)*.5f)*2.6f+FMath::FRandRange(-.4f,.4f),-7.4f-FMath::FRandRange(0.f,1.6f)),Out[I]});
}
void ASpireController::FillChest(FSpireChest& C)
{
    using namespace SpireItem;
    const bool bRich=C.bRich||C.bHigh;
    Draw(C.Holds,2+(FMath::FRand()<.45f?1:0)+(Has(Mirror)?1:0),bRich);
    // The best thing inside decides the chest: money, then potions and bombs, then keys and buffs, then curios, then two of the best at once.
    int32 Fine=0; C.Tier=0;
    for(const int32 I:C.Holds)
    {
        const int32 Worth=I>=Curio0&&I<Curio0+int32(Curios)?3:I==BigPotion||I==Whetstone||I==Cake?2:I==Key||I==Die||I==Tonic||I>=Buff0?1:0;
        C.Tier=FMath::Max(C.Tier,Worth); Fine+=Worth>1;
    }
    if(Fine>1) C.Tier=4;
}
bool ASpireController::PickUp(int32 Item)
{
    using namespace SpireItem;
    const FSpireItemInfo& I=SpireItemInfo(Item);
    if(Item>=Bomb0&&Belt.Num()>=BeltMost()) return false;
    if((Item==Potion||Item==BigPotion)&&HP>=MaxHealth()) return false;
    Sfx(ESpireSound::Pickup,X,1,Item<=Purse?1.5f:1.f);
    Fx.Ring({X,Y-28},14,90,12,SpireRgb(I.Tone));
    if(Item<=Purse)
    {
        const int32 Gold=PerkChest((Item==Coins?10:26)+3*Depth+FMath::RandHelper(6));
        Loot+=Gold; Label(X,Y-74,FString::Printf(TEXT("+%d GOLD"),Gold),0xf5b83a,1.8f);
        if(Has(Magnet)) Arc({X,Y-40},1,14*BoonScale(),nullptr);
        return true;
    }
    if(Item==Potion||Item==BigPotion)
    {
        const bool bSalt=Has(Heart);
        Heal(PerkPotion(MaxHealth()*(Item==Potion?20:45)/100*(bSalt?3:2)/2*(Boons[SpireBoon::Hotfix]?7:5)/5));
        if(bSalt) { Fx.Ring({X,Y-28},20,340,20,SpireRgb(0xd8f4ff)); for(FSpireEnemy& E:Enemies) if(E.HP>0&&!E.Ice&&!E.Thaw&&FMath::Abs(E.X-X)<170&&Gap(E,Y)<110) Freezes(E); }
        return true;
    }
    switch(Item)
    {
    case Key: ++Keys; break;
    case Whetstone: ++Whetted; break;
    case Die: ++Dice; break;
    case Tonic: TonicLeft=2; break;
    default:
        if(Item<Buff0) { Curios|=1u<<(Item-Curio0); if(Item==Map) for(FSpireDoor& D:Doors) D.Cracks=0; if(Item==Umbrella) bUmbrella=true; Sfx(ESpireSound::Chest,X,1,1.2f); Fx.Flash({X,Y-28},260,16,SpireRgb(I.Tone)); }
        else if(Item<Bomb0) { Buff[Item-Buff0]=BuffLength; Fx.Flash({X,Y-28},200,12,SpireRgb(I.Tone)); Sfx(ESpireSound::Renew,X,.6f,1.4f); }
        else Belt.Add(Item);
    }
    Label(X,Y-104,I.Name,I.Tone,2.2f);
    if(Item<Buff0) Label(X,Y-86,I.Text,0xf2ead2,1.3f);
    return true;
}
void ASpireController::ThrowBomb()
{
    using namespace SpireItem;
    for(FSpireFuse& F:Fuses) if(F.Kind==Duck&&F.Time>12) { F.Bounces=99; Throwing=10; Sfx(ESpireSound::Alert,F.Pos.X,.8f,2.4f); return; }
    if(!Belt.Num()) return;
    const int32 Bomb=Belt[0];
    Belt.RemoveAt(0); Lob(Bomb);
}
void ASpireController::Lob(int32 Bomb)
{
    using namespace SpireItem;
    const FVector2f Hand(X+12*Face,Y-38);
    Throwing=18; Swing=Guard=0;
    Sfx(ESpireSound::Throw,X);
    if(Bomb==Boomer||Bomb==Anvil||Bomb==Duck||Bomb==Pear)
    {
        // These find their own way through the air.
        FSpireFuse F{Hand,Bomb};
        F.Face=Face; F.From=Hand;
        F.Vel=Bomb==Anvil?FVector2f(3.f*Face,-3.4f):Bomb==Duck?FVector2f(6.2f*Face,-5.4f):FVector2f(9.4f*Face,-4.2f);
        Fuses.Add(F);
        return;
    }
    FSpireProp P{Hand,3+Bomb-Bomb0};
    P.State=2; P.Vel=FVector2f((Bomb==Plate?8.f:13.5f)*Face,-3.4f);
    Drops.Add(P);
}
void ASpireController::Boom(FVector2f At,int32 Kind,float Size)
{
    // The bomb's own painted blast; over a whole bomb's biggest one, the look bought for it.
    Flares.Add({At,100+Kind-SpireItem::More,Size});
    if(Profile->Trail&&Size>1.6f) Flares.Add({At,199+Profile->Trail,2.1f,-2});
}
void ASpireController::Burst(const FSpireProp& P)
{
    // A thrown thing has hit something. Bombs join in with whatever the build does with their element.
    using namespace SpireItem;
    const FVector2f At=P.Pos;
    if(P.Type<3)
    {
        if(Has(Spoon)) Blast(At,115,30*BoonScale(),0xff8a3a);
        return;
    }
    const int32 Kind=P.Type-3+Bomb0;
    if(Kind<More&&Profile->Trail) Flares.Add({At,199+Profile->Trail,2.1f,-2});
    const uint32 Tone=SpireItemInfo(Kind).Tone;
    const float Loud2=Has(Spoon)?1.5f:1.f;
    if(Kind<Hole) Flares.Add({At,Kind-Bomb0,3});
    if(Has(Spoon)) Blast(At,115,20*BoonScale(),0xff8a3a);
    auto Each=[&](float Reach,auto Do){ for(FSpireEnemy& E:Enemies) if(E.HP>0&&FMath::Abs(E.X-At.X)<Reach&&(E.Kind==3?Gap(E,At.Y)<Reach:FMath::Abs(E.Y-28-At.Y)<Reach)) Do(E); };
    switch(Kind)
    {
    case Ember: Blast(At,125,26*BoonScale()*Loud2,Tone); Each(125,[&](FSpireEnemy& E){ Burns(E,4); }); break;
    case Frost: Blast(At,140,12*BoonScale()*Loud2,Tone); Each(140,[&](FSpireEnemy& E){ if(!E.Ice&&!E.Thaw) Freezes(E); }); return;
    case Thunder: Fx.Flash(At,260,10,SpireRgb(Tone)); Arc(At,6,26*BoonScale()*Loud2,nullptr); Shake=FMath::Max(Shake,6.f); return;
    case Venom: Fx.Smoke(At,0,14,SpireRgb(0x7ac83a,.8f)); Each(120,[&](FSpireEnemy& E){ Poisons(E,3); }); break;
    default: break;
    }
    const float Ledge=FloorUnder(At.X,At.Y-20);
    if(Kind>=More)
    {
        FSpireFuse F{FVector2f(At.X,Ledge),Kind,0,P.Vel.X<0?-1:1};
        F.From=At;
        if(Kind==Round) { Blast(At,150,46*BoonScale()*Loud2,Tone); Boom(At,Kind,3.3f); Shake=FMath::Max(Shake,10.f); return; }
        if(Kind==Bulb)
        {
            Boom(At,Kind,2.6f); Fx.Flash(At,620,16,SpireRgb(0xffffff)); Sfx(ESpireSound::Cast,At.X,1,1.8f);
            Each(330,[&](FSpireEnemy& E){ E.Stun=FMath::Max(E.Stun,E.Kind==3?45:E.Elite?110:180); E.Wind=0; E.bSeen=true; });
            return;
        }
        if(Kind==Bun)
        {
            Boom(FVector2f(At.X,Ledge-34),Kind,3.f); Fx.Ring({At.X,Ledge-6},30,420,18,SpireRgb(Tone)); Sfx(ESpireSound::BossSlam,At.X,.9f,.8f); Shake=FMath::Max(Shake,11.f);
            Each(210,[&](FSpireEnemy& E){ E.Stun=FMath::Max(E.Stun,E.Kind==3?35:115); E.Wind=0; E.Push=0; Zap(E,14*BoonScale()*Loud2,Tone); });
            return;
        }
        if(Kind==SpireItem::Paint)
        {
            Boom(At,Kind,3.f); Sfx(ESpireSound::Land,At.X,1,.7f);
            for(int32 I=0;I<18;I++) Fx.Sparks(At,0,1,1.2f,SpireRgb(I%3?I%2?0x5affd0:0xff8ac0:0xffe04a));
            Each(180,[&](FSpireEnemy& E){ E.Paint=600; Zap(E,10*BoonScale()*Loud2,Tone); });
            return;
        }
        if(Kind==Corn)
        {
            Blast(At,75,16*BoonScale()*Loud2,Tone); Boom(At,Kind,2.2f);
            for(int32 I=0;I<8;I++)
            {
                FSpireFuse K{At+FVector2f(0,-10),Corn}; K.bPiece=true;
                K.Vel=FVector2f((I-3.5f)*1.5f+FMath::FRandRange(-.3f,.3f),-6.5f-FMath::FRandRange(0.f,2.f)); Fuses.Add(K);
            }
            return;
        }
        if(Kind==Jam)
        {
            float Near=90;
            for(int32 I=0;I<Enemies.Num();I++) { const float D=(FVector2f(Enemies[I].X,Enemies[I].Y-34)-At).Size(); if(Enemies[I].HP>0&&D<Near) { Near=D; F.Host=I; } }
        }
        if(Kind==Tin) { Boom(FVector2f(At.X,Ledge-40),Kind,3.4f); Sfx(ESpireSound::Roll,At.X,1,.6f); }
        if(Kind==Bottle) { Boom(FVector2f(At.X,Ledge-50),Kind,2.8f); Blast(At,80,14*BoonScale()*Loud2,Tone); }
        if(Kind==Plate||Kind==Cake) Sfx(ESpireSound::Clink,At.X,.8f,.8f);
        Fuses.Add(F);
        return;
    }
    Fuses.Add({FVector2f(At.X,Kind==Hole?FMath::Min(At.Y,Ledge-40):Ledge),Kind,0,Face});
}
bool ASpireController::StepFuse(int32 Index)
{
    // One tick of a newer bomb; false once it is spent. Blows can add fuses, so the entry is written back at the end.
    using namespace SpireItem;
    FSpireFuse F=Fuses[Index];
    const float Might=BoonScale()*(Has(Spoon)?1.5f:1.f);
    const uint32 Tone=SpireItemInfo(F.Kind).Tone;
    bool bLive=true;
    auto Touching=[&](float Reach){ for(int32 I=0;I<Enemies.Num();I++) { const FSpireEnemy& E=Enemies[I]; if(E.HP>0&&!E.Down&&!E.bGone&&FMath::Abs(E.X-F.Pos.X)<Reach&&F.Pos.Y<E.Y+10&&F.Pos.Y>E.Y-(E.Kind==3?120:78)) return I; } return -1; };
    auto Fly=[&](float Fall,float Back)
    {
        // Moves, bounces off walls and floors, and says whether it met a floor.
        const float Old=F.Pos.Y;
        F.Vel.Y+=Fall; F.Pos+=F.Vel;
        if(InRock(F.Pos.X,F.Pos.Y)) { F.Pos.X-=F.Vel.X*2; F.Vel.X=-F.Vel.X; F.Face=-F.Face; }
        const float Ledge=FloorUnder(F.Pos.X,Old-1);
        if(F.Vel.Y<=0||F.Pos.Y<Ledge) return false;
        F.Pos.Y=Ledge; F.Vel.Y*=-Back; ++F.Bounces;
        return true;
    };
    auto End=[&](float Reach,float Amount,float Size,float Jolt){ const FVector2f C=F.Pos+FVector2f(0,-22); Blast(C,Reach,Amount*Might,Tone); Boom(C,F.Kind,Size); Shake=FMath::Max(Shake,Jolt); bLive=false; };
    switch(F.Kind)
    {
    case Pear:
        if(Fly(.42f,.62f)) Sfx(ESpireSound::Clink,F.Pos.X,.7f,1.2f);
        if(F.Bounces>2||(F.Time>4&&Touching(26)>=0)||F.Time>240) End(140,42,3,9);
        break;
    case Bundle:
        if(F.Time%13==1)
        {
            const int32 N=F.Time/13;
            const FVector2f C=F.Pos+FVector2f((N==0?-34.f:N==1?34.f:0.f),-24);
            Blast(C,N==2?125.f:100.f,(N==2?28:20)*Might,Tone); Boom(C,F.Kind,N==2?2.8f:1.6f); Shake=FMath::Max(Shake,7.f);
            if(N>=2) bLive=false;
        }
        break;
    case Tin:
        if(F.Time%5==0) Fx.Smoke(F.Pos+FVector2f(FMath::FRandRange(-110.f,110.f),-26),0,1,SpireRgb(F.Time%2?0xc8d4e0:0x9aa8b8,.7f));
        for(FSpireEnemy& E:Enemies)
        {
            if(E.HP<=0) continue;
            const bool bIn=FMath::Abs(E.X-F.Pos.X)<140&&FMath::Abs(E.Y-F.Pos.Y)<120, bHid=FMath::Abs(X-F.Pos.X)<140&&FMath::Abs(Y-F.Pos.Y)<130;
            // The guardian only hesitates; everybody else has nobody to swing at.
            if(E.Kind==3) { if(bHid&&!E.Wind) E.Cool=FMath::Max(E.Cool,6); }
            else if(bIn||(bHid&&FMath::Abs(E.X-X)<520)) { E.Wind=0; E.Cool=FMath::Max(E.Cool,16); }
        }
        if(F.Time>330) bLive=false;
        break;
    case Bottle:
    {
        const float Wide=FMath::Min(170.f,60+F.Time*2.f);
        if(F.Time%2==0) Fx.Sparks(F.Pos+FVector2f(FMath::FRandRange(-Wide,Wide),-4),0,1,.7f,SpireRgb(F.Time%4?0xffb040:0xff6a2a));
        if(F.Time%30==10) for(FSpireEnemy& E:Enemies) if(E.HP>0&&FMath::Abs(E.X-F.Pos.X)<Wide&&FMath::Abs(E.Y-F.Pos.Y)<44) { Zap(E,7*Might,0xffa050); Burns(E,2); }
        if(F.Time>240) bLive=false;
        break;
    }
    case Plate:
        if(F.Time>30&&Touching(44)>=0) End(140,62,3,11);
        else if(F.Time>1500) bLive=false;
        break;
    case Jam:
        if(Enemies.IsValidIndex(F.Host)&&Enemies[F.Host].HP>0) { FSpireEnemy& E=Enemies[F.Host]; F.Pos=FVector2f(E.X,E.Y-(E.Kind==3?46:14)); if(E.Kind!=3) E.Cool=FMath::Max(E.Cool,10); }
        if(F.Time%20==0) Sfx(ESpireSound::Clink,F.Pos.X,.5f,1.f+F.Time*.012f);
        if(F.Time>80) End(115,56,2.7f,9);
        break;
    case Corn:
        if(Fly(.45f,0)||Touching(20)>=0) { Blast(F.Pos+FVector2f(0,-12),62,11*Might,Tone); Boom(F.Pos+FVector2f(0,-12),F.Kind,1); bLive=false; }
        break;
    case Boomer:
    {
        const float K=F.Time/70.f;
        F.Pos=F.From+FVector2f(F.Face*330*FMath::Sin(K*3.1416f),-26*FMath::Sin(K*6.2832f));
        if(F.Time%8==0) { const int32 N=Touching(30); if(N>=0) Zap(Enemies[N],12*Might,Tone); Sfx(ESpireSound::Swing,F.Pos.X,.3f,1.7f); }
        if(F.Time>=56||InRock(F.Pos.X,F.Pos.Y)) End(145,40,3,9);
        break;
    }
    case Boot:
    {
        const float To=F.Pos.X+F.Face*7.4f;
        const float Ledge=FloorUnder(To,F.Pos.Y-10);
        if(F.Time%3==0) Fx.Dust(F.Pos,-F.Face,1,.7f);
        if(F.Time%9==0) Sfx(ESpireSound::Land,F.Pos.X,.3f,1.6f);
        if(InRock(To,F.Pos.Y-12)||Touching(30)>=0||F.Time>150) End(130,46,3,10);
        else { F.Pos.X=To; F.Pos.Y=FMath::Min(Ledge,F.Pos.Y+9); }
        break;
    }
    case Anvil:
        if(F.Bounces==0)
        {
            // The balloon drifts over the nearest foe before it lets go.
            const int32 N=Nearest(F.Pos.X,F.Pos.Y+120,460,-1,true);
            const FVector2f Over=N>=0?FVector2f(Enemies[N].X,Enemies[N].Y-190):FVector2f(F.From.X+F.Face*190,F.From.Y-120);
            F.Pos+=(Over-F.Pos)*.085f;
            if(F.Time>66||(F.Time>24&&N>=0&&FMath::Abs(Over.X-F.Pos.X)<9)) { F.Bounces=1; F.Vel=FVector2f(0,0); Sfx(ESpireSound::Whistle,F.Pos.X,.8f,.8f); }
        }
        else
        {
            const float Old=F.Pos.Y;
            F.Vel.Y+=1.1f; F.Pos.Y+=F.Vel.Y;
            const float Ledge=FloorUnder(F.Pos.X,Old-1);
            const int32 N=Touching(40);
            if(N>=0||F.Pos.Y>=Ledge)
            {
                F.Pos.Y=FMath::Min(F.Pos.Y,Ledge);
                if(N>=0) { Enemies[N].Stun=FMath::Max(Enemies[N].Stun,Enemies[N].Kind==3?40:110); Enemies[N].Wind=0; Zap(Enemies[N],58*Might,Tone); }
                Sfx(ESpireSound::BossSlam,F.Pos.X,.8f,1.3f);
                End(80,22,2.6f,12);
            }
        }
        break;
    case Cake:
        // One candle after another, each a little higher; then everybody makes a wish.
        if(F.Time%26==0) { Sfx(ESpireSound::Clink,F.Pos.X,.9f,.9f+F.Time*.007f); Fx.Smoke(F.Pos+FVector2f(-20.f+F.Time/26*10,-48),0,2,SpireRgb(0xf2ead2,.8f)); }
        if(F.Time>=134) { End(240,95,4.6f,18); Fx.Flash(F.Pos,700,16,SpireRgb(0xffc0e8)); for(int32 I=0;I<30;I++) Fx.Sparks(F.Pos+FVector2f(0,-40),0,1,1.9f,SpireRgb(I%3?I%2?0xff9ad8:0x7dffe0:0xffe04a)); }
        break;
    case Duck:
        if(Fly(.4f,1)) { F.Vel.Y=-7.6f; Sfx(ESpireSound::Alert,F.Pos.X,.35f,2.6f); }
        if(F.Time%6==0) { const int32 N=Touching(26); if(N>=0) { Zap(Enemies[N],11*Might,Tone); F.Vel.X=-F.Vel.X; F.Face=-F.Face; Fx.Ring(F.Pos,8,60,8,SpireRgb(Tone)); } }
        if(F.Bounces>=99||F.Time>780) End(145,48,3,10);
        break;
    default: bLive=false;
    }
    if(!bLive) F.Kind=-1;
    if(Fuses.IsValidIndex(Index)) Fuses[Index]=F;
    return bLive;
}
void ASpireController::PickTrail(int32 Index)
{
    if(Index<0||Index>=SpireTrailCount) return;
    const FSpireBombLook& T=SpireTrailInfo(Index);
    if(!(Profile->Trails>>Index&1))
    {
        if(Profile->Bank<T.Price) return;
        Profile->Bank-=T.Price; Profile->Trails|=1<<Index;
        Sfx(ESpireSound::Buy,Cam+480);
        Profile->Trail=Index+1;
    }
    else Profile->Trail=Profile->Trail==Index+1?0:Index+1;
    Save();
}
const FSpireBombLook& SpireTrailInfo(int32 Index)
{
    static const FSpireBombLook Info[SpireTrailCount]={
        {TEXT("CANDY SMOKE"),TEXT("COMMON"),200,0xb8c8d0},{TEXT("CHALK DUST"),TEXT("COMMON"),200,0xb8c8d0},
        {TEXT("PAPER TRAIL"),TEXT("RARE"),600,0x4aa8ff},{TEXT("KOI RIPPLE"),TEXT("RARE"),600,0x4aa8ff},
        {TEXT("STAINED GLASS"),TEXT("LEGENDARY"),1800,0xffb030},{TEXT("CLOCKBURST"),TEXT("LEGENDARY"),1800,0xffb030},
        {TEXT("MOON GARDEN"),TEXT("MYTHICAL"),4500,0xff5ad0},{TEXT("WHALE SONG"),TEXT("MYTHICAL"),4500,0xff5ad0},
        {TEXT("THE HAND"),TEXT("TITAN"),12000,0xff4a3a}};
    return Info[FMath::Clamp(Index,0,SpireTrailCount-1)];
}
const FSpireFuse* ASpireController::Decoy(float AtX,float AtY) const
{
    for(const FSpireFuse& F:Fuses) if(F.Kind==SpireItem::Chicken&&FMath::Abs(F.Pos.X-AtX)<420&&FMath::Abs(F.Pos.Y-AtY)<120) return &F;
    return nullptr;
}
void ASpireController::StepLoot()
{
    using namespace SpireItem;
    Finds.Append(NewFinds); NewFinds.Reset();
    if(SupperWait) --SupperWait;
    for(FSpireFind& F:Finds)
    {
        ++F.Time;
        const FVector2f D=FVector2f(X,Y-24)-F.Pos;
        const float Far=D.Size();
        if(F.Time>26&&Far<34) { F.bMine=PickUp(F.Item); if(F.bMine) continue; }
        // Money always comes along; with the moth coin, so does the rest.
        const bool bRoom=F.Item<Bomb0?!((F.Item==Potion||F.Item==BigPotion)&&HP>=MaxHealth()):Belt.Num()<BeltMost();
        if(F.Time>26&&bRoom&&Far<(Has(Magnet)?420.f:F.Item<=Purse?120.f:52.f)) { F.Pos+=D*(FMath::Min(Far,11.f)/FMath::Max(Far,1.f)); F.bRest=false; F.Vel=FVector2f(0,0); continue; }
        if(F.bRest) continue;
        const float Old=F.Pos.Y;
        F.Vel.Y+=.42f; F.Pos+=F.Vel;
        if(InRock(F.Pos.X,F.Pos.Y)) { F.Pos.X-=F.Vel.X*2; F.Vel.X*=-.6f; }
        const float Ledge=FloorUnder(F.Pos.X,Old-1);
        if(F.Vel.Y>0&&F.Pos.Y>=Ledge) { F.Pos.Y=Ledge; if(F.Vel.Y<2.4f) F.bRest=true; else { F.Vel.Y*=-.42f; F.Vel.X*=.6f; Sfx(ESpireSound::Clink,F.Pos.X,.25f,1.6f); } }
    }
    Finds.RemoveAll([](const FSpireFind& F){ return F.bMine; });

    for(int32& T:Buff) if(T) --T;
    if(Buff[Quick-Buff0]) Energy=100;
    if(Buff[Cloud-Buff0]&&Ticks%60==0) Arc({X,Y-90},2,16*BoonScale(),nullptr);
    if(Has(Egg)&&++EggWait>=100)
    {
        const int32 N=Nearest(X,Y,330,-1,true);
        if(N>=0&&!Enemies[N].bGone)
        {
            EggWait=0;
            const FVector2f To(Enemies[N].X,Enemies[N].Y-30);
            Fx.Beam({X-26.f*Face,Y-78},To,4,12,SpireRgb(0x9a7aff)); Fx.Sparks(To,0,8,.7f,SpireRgb(0xc8b0ff)); Sfx(ESpireSound::Cast,X,.4f,1.6f);
            Zap(Enemies[N],13*BoonScale(),0xb8a0ff); if(Enemies[N].HP>0) Poisons(Enemies[N],1);
        }
    }
    for(FSpireFlare& F:Flares) ++F.Time;
    Flares.RemoveAll([](const FSpireFlare& F){ return F.Time>=(F.Kind>=200?42:30); });
    // By index: what a bomb fells can set off more.
    for(int32 I=0;I<Fuses.Num();I++)
    {
        ++Fuses[I].Time;
        if(Fuses[I].Kind>=More) { bBombing=true; StepFuse(I); bBombing=false; continue; }
        FSpireFuse& F=Fuses[I];
        const FVector2f At=F.Pos;
        if(F.Kind==Ember)
        {
            if(F.Time%3==0) Fx.Sparks(At+FVector2f(FMath::FRandRange(-60.f,60.f),-4),0,1,.6f,SpireRgb(F.Time%2?0xffb040:0xff7a2a));
            if(F.Time%30==10) for(FSpireEnemy& E:Enemies) if(E.HP>0&&FMath::Abs(E.X-At.X)<72&&Gap(E,At.Y)<44) { Zap(E,8*BoonScale(),0xffa050); Burns(E,2); }
            if(F.Time>210) F.Kind=-1;
        }
        else if(F.Kind==Venom)
        {
            if(F.Time%9==0) Fx.Smoke(At+FVector2f(FMath::FRandRange(-60.f,60.f),-18),0,1,SpireRgb(0x86c83a,.6f));
            if(F.Time%36==10) for(FSpireEnemy& E:Enemies) if(E.HP>0&&FMath::Abs(E.X-At.X)<86&&Gap(E,At.Y)<70) Poisons(E,2);
            if(F.Time>240) F.Kind=-1;
        }
        else if(F.Kind==Hole)
        {
            if(F.Time%5==0) Fx.Ring(At,300.f-F.Time*3,20,16,SpireRgb(0xa070ff,.7f));
            for(FSpireEnemy& E:Enemies) if(E.HP>0&&E.Kind!=3&&FMath::Abs(E.X-At.X)<260&&Gap(E,At.Y)<150) { E.Pull=At.X; E.Stun=FMath::Max(E.Stun,8); E.Wind=0; }
            if(F.Time==60) { F.Kind=-1; Blast(At,170,46*BoonScale(),0xa070ff); Flares.Add({At,4,3.4f}); Shake=12; Freeze=FMath::Max(Freeze,5); }
        }
        else if(F.Kind==Chicken)
        {
            if(F.Time%70==0) F.Face=-F.Face;
            const float To=F.Pos.X+F.Face*1.6f;
            if(!InRock(To,F.Pos.Y)&&FMath::Abs(FloorUnder(To,F.Pos.Y-4)-F.Pos.Y)<2) F.Pos.X=To; else F.Face=-F.Face;
            if(F.Time%40==5) { Sfx(ESpireSound::Alert,At.X,.7f,2.1f); Fx.Ring(At+FVector2f(0,-22),10,150,14,SpireRgb(0xffe08a,.7f)); }
            if(F.Time>300) { F.Kind=-1; Blast(At+FVector2f(0,-20),150,54*BoonScale(),0xffc050); Flares.Add({At+FVector2f(0,-24),5,3.2f}); Fx.Shatter(At+FVector2f(0,-20),0,2); Shake=10; }
        }
    }
    Fuses.RemoveAll([](const FSpireFuse& F){ return F.Kind<0; });
}

void ASpireController::KeepStage()
{
    Stage=FSpireStage();
    Stage.Depth=Depth; Stage.HP=HP; Stage.Loot=Loot; Stage.Kept=Kept; Stage.Toll=Toll; Stage.Patch=Patch; Stage.Whetted=Whetted; Stage.TonicLeft=TonicLeft;
    Stage.Keys=Keys; Stage.Dice=Dice; Stage.Won=Won; Stage.Layers=Layers; Stage.Curios=Curios; Stage.bEncored=bEncored; Stage.bLunch=bLunch; Stage.Chapters=Chapters; Stage.Order=Order; Stage.Belt=Belt;
    for(int32 I=0;I<SpireBoon::Count;I++) Stage.Boons[I]=Boons[I];
    HoldStage();
}
void ASpireController::HoldStage()
{
    const FSpireStage& S=Stage;
    TArray<int32>& H=Profile->Held; H.Reset();
    for(const int32 N:{1,Hero(),Kept,S.Depth,S.HP,S.Loot,S.Kept,S.Toll,S.Patch,S.Whetted,S.TonicLeft,S.Keys,S.Dice,S.Won,S.Layers,int32(S.Curios),int32(S.bEncored),int32(S.bLunch),S.Chapters,Profile->Perks}) H.Add(N);
    for(const uint8 N:S.Boons) H.Add(N);
    H.Add(S.Order.Num()); H.Append(S.Order); H.Add(S.Belt.Num()); H.Append(S.Belt);
    Save();
}
bool ASpireController::ReadHeld(FSpireStage& S) const
{
    if(!Holding()) return false;
    const TArray<int32>& H=Profile->Held;
    int32 At=3;
    auto Next=[&]{ return At<H.Num()?H[At++]:0; };
    for(int32* N:{&S.Depth,&S.HP,&S.Loot,&S.Kept,&S.Toll,&S.Patch,&S.Whetted,&S.TonicLeft,&S.Keys,&S.Dice,&S.Won,&S.Layers}) *N=Next();
    S.Curios=uint32(Next()); S.bEncored=Next()!=0; S.bLunch=Next()!=0; S.Chapters=Next(); Next();
    for(uint8& N:S.Boons) N=uint8(Next());
    for(TArray<int32>* L:{&S.Order,&S.Belt}) { const int32 Many=FMath::Clamp(Next(),0,200); for(int32 I=0;I<Many;I++) L->Add(Next()); }
    return S.Depth>0;
}
void ASpireController::Resume()
{
    FSpireStage S;
    if(!ReadHeld(S)) return;
    const int32 Banked=Profile->Held[2];
    Profile->Hero=FMath::Clamp(Profile->Held[1],0,SpireHero::Count-1); Profile->Perks=Profile->Held[19];
    StartRun(); --Profile->Runs;
    Stage=S; Kept=Banked;
    Continue();
    HoldStage();
}
void ASpireController::Continue()
{
    // Back at the door of this floor with exactly what came through it, so that falling never pays.
    if(!Stage.Depth) { StartRun(); return; }
    const FSpireStage S=Stage;
    Profile->Bank=FMath::Max(0,Profile->Bank+S.Kept-Kept);
    Phase=ESpirePhase::Run; Depth=S.Depth-1; Kept=Loot=S.Loot; Profile->Bank=FMath::Max(0,Profile->Bank);
    ResetBuild();
    for(int32 I=0;I<SpireBoon::Count;I++) Boons[I]=S.Boons[I];
    Order=S.Order; Belt=S.Belt; Curios=S.Curios; bEncored=S.bEncored; bLunch=S.bLunch; Chapters=S.Chapters;
    Whetted=S.Whetted; TonicLeft=S.TonicLeft; Keys=S.Keys; Dice=S.Dice; Won=S.Won; Toll=S.Toll; Patch=S.Patch;
    // At least two thirds of full health: a second try should be a fair one.
    HP=FMath::Max(S.HP,MaxHealth()*2/3);
    NextFloor(); Kept=S.Kept;
    HP=Stage.HP=FMath::Max(S.HP,MaxHealth()*2/3); Drain=float(HP)/MaxHealth();
}
