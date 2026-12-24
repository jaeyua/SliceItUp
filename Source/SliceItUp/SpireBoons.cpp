#include "SpireBoons.h"
#include "Spire.h"
#include "SpirePaint.h"
#include <initializer_list>

using namespace SpireBoon;

const FSpireBoonInfo& SpireBoonInfo(int32 Id)
{
    static const FSpireBoonInfo Info[Count]={
        {TEXT("PAPERCUT"),Common,Bleed,-1,3,TEXT("YOUR HITS ADD 1 BLEED, UP TO 5. EACH DEALS # DAMAGE A SECOND."),{2,3,4},{0,0,0},1},
        {TEXT("DEEP STITCH"),Common,Bleed,-1,3,TEXT("+#% CRITICAL CHANCE. CRITICAL HITS ADD 2 BLEED."),{12,18,24},{0,0,0},0},
        {TEXT("RED HARVEST"),Rare,Bleed,-1,3,TEXT("BLEEDING FOES BURST WHEN THEY FALL: # DAMAGE AND 2 BLEED TO ALL NEARBY."),{25,40,55},{0,0,0},1},
        {TEXT("OPEN SEASON"),Epic,Bleed,-1,2,TEXT("AGAINST BLEEDING FOES: +#% CRITICAL CHANCE AND +@% CRITICAL DAMAGE."),{20,30,30},{40,70,70},0},

        {TEXT("KINDLING"),Common,Fire,-1,3,TEXT("THE LAST BLOW OF A COMBO BURNS FOR # DAMAGE A SECOND, @ SECONDS LONG."),{5,7,9},{3,4,5},1},
        {TEXT("MATCHHEAD"),Rare,Fire,-1,3,TEXT("CRITICAL HITS EXPLODE FOR # DAMAGE."),{20,30,40},{0,0,0},1},
        {TEXT("CINDER PATH"),Rare,Fire,-1,3,TEXT("ROLLING LEAVES FIRE FOR @ SECONDS. IT DEALS # TWICE A SECOND AND SETS FOES ALIGHT."),{6,9,12},{2,3,3},1},
        {TEXT("POWDER KEG"),Epic,Fire,-1,2,TEXT("BURNING FOES BLOW UP WHEN THEY FALL: # DAMAGE, AND THE FIRE SPREADS."),{40,65,65},{0,0,0},1},

        {TEXT("STATIC STEP"),Common,Storm,-1,3,TEXT("THE FIRST HIT AFTER A ROLL ARCS TO @ MORE FOES FOR # DAMAGE."),{10,14,18},{2,3,4},1},
        {TEXT("FORKED TONGUE"),Rare,Storm,-1,3,TEXT("EVERY 4TH HIT CHAINS LIGHTNING THROUGH @ FOES FOR # DAMAGE."),{14,18,22},{2,3,4},1},
        {TEXT("THUNDERHEAD"),Rare,Storm,-1,3,TEXT("YOUR SKILL CALLS LIGHTNING ON THE @ NEAREST FOES FOR # DAMAGE."),{18,24,30},{3,4,5},1},
        {TEXT("GROUNDED"),Epic,Storm,-1,2,TEXT("SLAMS AND SKIPS SEND OUT A RING OF LIGHTNING FOR # DAMAGE."),{24,38,38},{0,0,0},1},

        {TEXT("COLD HANDS"),Common,Frost,-1,3,TEXT("HITS CHILL AND SLOW. 5 CHILL FREEZES A FOE FOR # SECONDS."),{1.2f,1.5f,1.8f},{0,0,0},0},
        {TEXT("BRITTLE"),Rare,Frost,-1,3,TEXT("FROZEN FOES TAKE #% MORE DAMAGE."),{40,60,80},{0,0,0},0},
        {TEXT("SNOWBLIND"),Rare,Frost,-1,3,TEXT("ROLLING LEAVES A BURST OF FROST: # DAMAGE AND @ CHILL."),{6,9,12},{2,3,4},1},
        {TEXT("GLASS GARDEN"),Epic,Frost,-1,2,TEXT("FROZEN FOES SHATTER WHEN THEY FALL: # DAMAGE AND 2 CHILL TO ALL NEARBY."),{30,50,50},{0,0,0},1},

        {TEXT("BAD MEDICINE"),Common,Venom,-1,3,TEXT("YOUR SKILL ADDS @ POISON TO FOES NEARBY. EACH DEALS # DAMAGE A SECOND."),{1.5f,1.5f,1.5f},{4,6,8},1},
        {TEXT("THORN TEA"),Rare,Venom,-1,3,TEXT("HITS ON POISONED FOES ADD # MORE POISON, UP TO 12."),{1,2,3},{0,0,0},0},
        {TEXT("CONTAGION"),Rare,Venom,-1,3,TEXT("WHEN A POISONED FOE FALLS, ITS POISON JUMPS TO THE # NEAREST."),{1,2,3},{0,0,0},0},
        {TEXT("SLOW DRIP"),Epic,Venom,-1,2,TEXT("POISON WORKS #% FASTER AND HEALS 1 FOR EVERY @ DAMAGE."),{50,80,80},{40,30,30},0},

        {TEXT("AFTERIMAGE"),Common,Swift,-1,3,TEXT("ROLLING LEAVES A SHADE THAT STRIKES FOR # DAMAGE."),{14,20,26},{0,0,0},1},
        {TEXT("SECOND WIND"),Common,Swift,-1,3,TEXT("ROLLS AND PARRIES COST #% LESS ENERGY."),{20,35,50},{0,0,0},0},
        {TEXT("SKIPPING STONE"),Rare,Swift,-1,3,TEXT("EACH SKIP IN A ROW ADDS #% DAMAGE FOR 3 SECONDS, UP TO @%."),{15,20,25},{45,60,75},0},
        {TEXT("PERFECT HOUR"),Epic,Swift,-1,2,TEXT("ROLL THROUGH AN ATTACK TO SLOW FOES FOR # SECONDS AND DOUBLE YOUR NEXT HIT."),{1,1.6f,1.6f},{0,0,0},0},

        {TEXT("RETURN TO SENDER"),Common,Guard,-1,3,TEXT("A PARRY STRIKES BACK AT ALL IN REACH FOR # DAMAGE."),{25,40,55},{0,0,0},1},
        {TEXT("THORN COAT"),Common,Guard,-1,3,TEXT("FOES THAT HIT YOU TAKE # DAMAGE."),{15,25,35},{0,0,0},1},
        {TEXT("PAPER ARMOUR"),Rare,Guard,-1,3,TEXT("A SHIELD TAKES ONE BLOW FOR YOU, THEN MENDS IN # SECONDS."),{16,13,10},{0,0,0},0},
        {TEXT("JUDGEMENT"),Epic,Guard,-1,2,TEXT("FOR # SECONDS AFTER A PARRY, EVERY HIT IS CRITICAL."),{3,4,4},{0,0,0},0},

        {TEXT("SMALL MERCIES"),Common,Life,-1,3,TEXT("DEFEATING A FOE HEALS #."),{1,2,3},{0,0,0},0},
        {TEXT("FULL PLATE"),Common,Life,-1,3,TEXT("+# HEALTH."),{20,40,60},{0,0,0},0},
        {TEXT("LAST EMBER"),Rare,Life,-1,3,TEXT("BELOW 35% HEALTH YOU DEAL #% MORE DAMAGE."),{30,45,60},{0,0,0},0},
        {TEXT("SWEET TOOTH"),Epic,Life,-1,2,TEXT("CRITICAL HITS HEAL #, UP TO 3 TIMES A SECOND."),{1,2,2},{0,0,0},0},

        {TEXT("THE LONG RED LINE"),Legendary,Bleed,-1,1,TEXT("BLEED HAS NO LIMIT AND NEVER STOPS. AT 10 IT BURSTS FOR # DAMAGE."),{70,70,70},{0,0,0},1},
        {TEXT("SUNDAY SUN"),Legendary,Fire,-1,1,TEXT("A SMALL SUN CIRCLES YOU, DEALING # DAMAGE AND SETTING FOES ALIGHT."),{12,12,12},{0,0,0},1},
        {TEXT("STORM IN A TEACUP"),Legendary,Storm,-1,1,TEXT("EVERY 3 SECONDS LIGHTNING FINDS 3 FOES BY ITSELF FOR # DAMAGE."),{28,28,28},{0,0,0},1},
        {TEXT("ABSOLUTE ZERO"),Legendary,Frost,-1,1,TEXT("WHEN ONE FOE FREEZES, EVERYONE NEAR IT FREEZES TOO."),{0,0,0},{0,0,0},0},
        {TEXT("GRANDMOTHER'S RECIPE"),Legendary,Venom,-1,1,TEXT("THE LAST BLOW OF A COMBO DOUBLES THE POISON, UP TO 24."),{0,0,0},{0,0,0},0},
        {TEXT("NOBODY HOME"),Legendary,Swift,-1,1,TEXT("ROLLS GO TWICE AS FAR, AND A SHADE AT EACH END STRIKES FOR # DAMAGE."),{20,20,20},{0,0,0},1},
        {TEXT("THE HOUSE WINS"),Legendary,Guard,-1,1,TEXT("A PARRY STUNS EVERYONE IN SIGHT AND DEALS THEM # DAMAGE."),{45,45,45},{0,0,0},1},
        {TEXT("SECOND ACT"),Legendary,Life,-1,1,TEXT("ONCE A RUN, GET BACK UP WITH HALF YOUR HEALTH."),{0,0,0},{0,0,0},0},

        {TEXT("CAUTERISE"),Fusion,Bleed,Fire,1,TEXT("3 BLEED ON A BURNING FOE GOES OFF AT ONCE FOR # DAMAGE A STACK."),{12,12,12},{0,0,0},1},
        {TEXT("SUPERCONDUCTOR"),Fusion,Storm,Frost,1,TEXT("LIGHTNING STRIKES CHILLED AND FROZEN FOES TWICE."),{0,0,0},{0,0,0},0},
        {TEXT("SWAMP GAS"),Fusion,Venom,Fire,1,TEXT("BURNING, POISONED FOES EXPLODE FOR # DAMAGE FOR EACH POISON."),{7,7,7},{0,0,0},1},
        {TEXT("LIGHTNING ROD"),Fusion,Swift,Storm,1,TEXT("EVERY ROLL CALLS LIGHTNING ON THE 2 NEAREST FOES FOR # DAMAGE."),{16,16,16},{0,0,0},1},
        {TEXT("COLD SHOULDER"),Fusion,Guard,Frost,1,TEXT("A PARRY FREEZES THE ATTACKER AND CHILLS EVERYONE NEAR."),{0,0,0},{0,0,0},0},
        {TEXT("RED TITHE"),Fusion,Life,Bleed,1,TEXT("BLEEDING FOES HEAL YOU # WHEN THEY FALL."),{4,4,4},{0,0,0},0},
        {TEXT("BORROWED TIME"),Fusion,Life,Swift,1,TEXT("ROLLING THROUGH AN ATTACK HEALS #."),{5,5,5},{0,0,0},0},
        {TEXT("POISON PEN"),Fusion,Guard,Venom,1,TEXT("FOES YOU PARRY, OR THAT HIT YOU, TAKE # POISON."),{6,6,6},{0,0,0},0},
        {TEXT("HOTFIX"),Rare,SpireBoon::Patch,-1,1,TEXT("POTIONS AND FOUNTAINS HEAL 40% MORE. FOES GET 6% MORE HEALTH."),{0,0,0},{0,0,0},0},
        {TEXT("OVERCLOCK"),Rare,SpireBoon::Patch,-1,1,TEXT("YOUR SKILL COMES BACK 25% SOONER. FOES GET 6% MORE HEALTH."),{0,0,0},{0,0,0},0},
        {TEXT("GOLD CACHE"),Rare,SpireBoon::Patch,-1,1,TEXT("FOES DROP 40% MORE GOLD. FOES GET 6% MORE HEALTH."),{0,0,0},{0,0,0},0},
        {TEXT("ONE MORE JUMP"),Rare,SpireBoon::Patch,-1,1,TEXT("JUMP ONE MORE TIME IN THE AIR. FOES GET 6% MORE HEALTH."),{0,0,0},{0,0,0},0},
        {TEXT("FIREWALL"),Rare,SpireBoon::Patch,-1,1,TEXT("YOU TAKE 15% LESS DAMAGE. FOES GET 6% MORE HEALTH."),{0,0,0},{0,0,0},0},
        {TEXT("BOTNET"),Rare,SpireBoon::Patch,-1,1,TEXT("EXPLOIT OPENS THREE FOES AT ONCE. FOES GET 6% MORE HEALTH."),{0,0,0},{0,0,0},0}};
    return Info[FMath::Clamp(Id,0,int32(Count)-1)];
}
const FSpireFamilyInfo& SpireFamilyInfo(int32 Family)
{
    static const FSpireFamilyInfo Info[Families]={{TEXT("BLEED"),0xf04a55},{TEXT("FIRE"),0xff8a3a},{TEXT("STORM"),0x7fc8ff},{TEXT("FROST"),0xbfeaff},{TEXT("VENOM"),0x9adf4a},{TEXT("SWIFT"),0x6affd0},{TEXT("GUARD"),0xffd45e},{TEXT("LIFE"),0xff7aa8},{TEXT("PATCH"),0x5ff0c0}};
    return Info[FMath::Clamp(Family,0,int32(Families)-1)];
}
const FSpireRarityInfo& SpireRarityInfo(int32 Rarity)
{
    static const FSpireRarityInfo Info[Rarities]={{TEXT("COMMON"),0xb8c8d0,130},{TEXT("RARE"),0x4aa8ff,220},{TEXT("EPIC"),0xc07aff,360},{TEXT("LEGENDARY"),0xffb030,620},{TEXT("EVOLVED"),0x7dffe0,400}};
    return Info[FMath::Clamp(Rarity,0,int32(Rarities)-1)];
}
const FSpireWareInfo& SpireWareInfo(int32 Kind)
{
    static const FSpireWareInfo Info[SpireWare::Count]={{TEXT(""),TEXT(""),0},
        {TEXT("POTION"),TEXT("HEALS 35% OF YOUR HEALTH"),80},{TEXT("BIG POTION"),TEXT("HEALS 75% OF YOUR HEALTH"),150},
        {TEXT("WHETSTONE"),TEXT("+10% WEAPON DAMAGE FOR THE RUN"),180},{TEXT("TONIC"),TEXT("+30% DAMAGE UNTIL YOU WIN 2 FIGHTS"),100},
        {TEXT("LUCKY DIE"),TEXT("SWAPS THE THREE CARDS ONCE"),70},{TEXT("OLD KEY"),TEXT("OPENS ONE LOCKED DOOR"),110}};
    return Info[FMath::Clamp(Kind,0,int32(SpireWare::Count)-1)];
}

float ASpireController::BoonScale() const
{
    // Keeps blessings worth having beside a hero whose own damage has been bought up, on floors that get tougher.
    return (1+.1f*Profile->Power+.12f*Steep())*(bBombing&&Perk(SpirePerk::BigPockets)?.92f:1.f);
}
float ASpireController::BoonAt(int32 Id,int32 Level,bool bSecond) const
{
    const FSpireBoonInfo& B=SpireBoonInfo(Id);
    const float N=(bSecond?B.B:B.A)[FMath::Clamp(Level,1,3)-1];
    return B.Grows&(bSecond?2:1)?N*BoonScale():N;
}
FString ASpireController::BoonText(int32 Id,int32 Level) const
{
    FString Out;
    for(const TCHAR* C=SpireBoonInfo(Id).Text;*C;++C)
    {
        if(*C!=TEXT('#')&&*C!=TEXT('@')) { Out.AppendChar(*C); continue; }
        const float N=BoonAt(Id,Level,*C==TEXT('@'));
        const bool bWhole=N>=10||FMath::Abs(N-FMath::RoundToInt(N))<.05f;
        Out+=bWhole?FString::FromInt(FMath::RoundToInt(N)):FString::Printf(TEXT("%.1f"),N);
    }
    return Out;
}
int32 ASpireController::FamilyLevel(int32 Family) const
{
    int32 N=0;
    for(int32 I=0;I<Count;I++) if(Boons[I]&&(SpireBoonInfo(I).Family==Family||SpireBoonInfo(I).Other==Family)) N+=Boons[I];
    return N;
}
bool ASpireController::Usable(int32 Id) const
{
    // Never offers something that has nothing to work on yet.
    auto Any=[this](std::initializer_list<int32> Ids){ for(const int32 I:Ids) if(Boons[I]) return true; return false; };
    const bool bBleeds=Any({PaperCut,DeepStitch}), bBurns=Any({Kindling,CinderPath,SundaySun}), bChills=Any({ColdHands,Snowblind}), bPoisons=Any({BadMedicine,PoisonPen});
    const FSpireBoonInfo& B=SpireBoonInfo(Id);
    if(Boons[Id]>=B.Levels||(B.Family==SpireBoon::Patch)!=bPatching) return false;
    switch(Id)
    {
    case RedHarvest: case OpenSeason: case RedLine: return bBleeds;
    case PowderKeg: return bBurns;
    case Brittle: case GlassGarden: case AbsoluteZero: return bChills;
    case ThornTea: case Contagion: case SlowDrip: case OldRecipe: return bPoisons;
    case Cauterise: return bBleeds&&bBurns;
    case Superconductor: return bChills&&FamilyLevel(SpireBoon::Storm)>1;
    case SwampGas: return bPoisons&&bBurns;
    case RedTithe: return bBleeds&&FamilyLevel(SpireBoon::Life)>1;
    case LightningRod: case ColdShoulder: case BorrowedTime: case PoisonPen: return FamilyLevel(B.Family)>1&&FamilyLevel(B.Other)>1;
    default: break;
    }
    // Legendaries join the deck as the player gets further down than ever before.
    return B.Rarity!=Legendary||Id-RedLine<2+Profile->Deepest;
}
TArray<int32> ASpireController::Deal(int32 Num,int32 Least) const
{
    TArray<int32> Out;
    const float Far=float(FMath::Min(Depth-1,6))+.34f*FMath::Min(Won,9);
    float Odds[Rarities]={FMath::Max(24.f,72-7*Far),26+2.5f*Far,5+2.6f*Far,FMath::Max(0.f,(Far-1.5f)*1.1f),30};
    for(int32 K=0;K<Num;K++)
    {
        // Half the time a card leans on what is already held; the first one always tries to.
        const bool bLean=K==0||FMath::FRand()<.4f;
        float Sum=0;
        TArray<float> Weight;
        Weight.Init(0,Count);
        for(int32 Pass=0;Pass<2&&Sum<=0;Pass++) for(int32 I=0;I<Count;I++)
        {
            const FSpireBoonInfo& B=SpireBoonInfo(I);
            if(Out.Contains(I)||!Usable(I)||(!Pass&&B.Rarity<Least)) continue;
            float W=Odds[B.Rarity]/(B.Rarity==Common?16.f:B.Rarity==Rare?14.f:B.Rarity==Epic?7.f:B.Rarity==Legendary?8.f:2.f);
            if(bLean) W*=1+2.2f*FMath::Min(4,FamilyLevel(B.Family));
            Weight[I]=W; Sum+=W;
        }
        float Roll100=FMath::FRand()*Sum;
        for(int32 I=0;I<Count&&Sum>0;I++) if(Weight[I]>0) { Roll100-=Weight[I]; if(Roll100<=0) { Out.Add(I); break; } }
    }
    return Out;
}
void ASpireController::Offer(int32 Least)
{
    DealCards(Least);
    if(!Cards.Num()) { Loot+=60; Label(X,Y-90,TEXT("+60 GOLD"),0xf5b83a,2.2f); return; }
    bSock=Perk(SpirePerk::LuckySock); Phase=ESpirePhase::Choice; Line=bTouch&&!bPad?-1:1; Shown=Taking=0; Taken=-1;
    Vx=0; Strike=JumpBuffer=0; bDive=false;
    Sfx(ESpireSound::Win,Cam+480,.8f,1.2f);
}
void ASpireController::DealCards(int32 Least)
{
    Cards=Deal(3,Least); CardLeast=Least; CardOpens.Reset();
    // Would taking this one bring an evolved blessing within reach?
    for(const int32 Id:Cards)
    {
        int32 Next=-1;
        TArray<int32> Before;
        for(int32 I=Cauterise;I<Count;I++) if(Usable(I)) Before.Add(I);
        ++Boons[Id];
        for(int32 I=Cauterise;I<Count;I++) if(I!=Id&&Usable(I)&&!Before.Contains(I)) Next=I;
        --Boons[Id];
        CardOpens.Add(Next);
    }
}
TArray<int32> ASpireController::WorksWith(int32 Id) const
{
    // What kind of moment each blessing waits for; two that share one feed each other.
    enum { Crit=1, Rolls=2, Parry=4, Skills=8, Falls=16, Slams=32 };
    static const uint8 On[Count]={0,Crit,Falls,Crit, 0,Crit,Rolls,Falls, Rolls,0,Skills,Slams, 0,0,Rolls,Falls, Skills,0,Falls,0, Rolls,Rolls|Parry,Slams,Rolls, Parry,0,0,Crit|Parry, Falls,0,0,Crit,
        0,0,0,0,0,Rolls,Parry,0, 0,0,0,Rolls,Parry,Falls,Rolls,Parry};
    const FSpireBoonInfo& B=SpireBoonInfo(Id);
    TArray<int32> Out;
    for(const int32 I:Order)
    {
        if(I==Id) continue;
        const FSpireBoonInfo& O=SpireBoonInfo(I);
        if(O.Family==B.Family||O.Family==B.Other||O.Other==B.Family||(On[Id]&On[I])) Out.Add(I);
    }
    return Out;
}
void ASpireController::ResetBuild()
{
    for(uint8& B:Boons) B=0;
    Root=PatchDue=0; bPatching=false;
    Focus=Style=Repeats=StyleTime=0; Rounds=RoundsFull; LastMove=-1; Flocks.Reset();
    Order.Reset(); Cards.Reset(); CardOpens.Reset(); Haunts.Reset(); Wares.Reset();
    StaticTime=MatchWait=SweetWait=BlastWait=ZapWait=DodgeWait=Lull=SkipTime=SkipBonus=Judged=HitCount=ArmourWait=0;
    Belt.Reset(); Curios=0; for(int32& T:Buff) T=0; bUmbrella=bScratched=false; Cheer=SupperWait=EggWait=0;
    Whetted=TonicLeft=Keys=Won=0; Dice=1; Dripped=0; bDouble=bEncored=bLastBlow=false;
}
void ASpireController::UpdateChoice(float DeltaSeconds)
{
    Shown+=DeltaSeconds;
    if(Taken>=0)
    {
        // The chosen card gets its moment, then the fight goes on.
        Taking+=DeltaSeconds;
        if(Taking<.55f) return;
        if(Cards.IsValidIndex(Taken)) Take(Cards[Taken]);
        Phase=ESpirePhase::Run; Safe=FMath::Max(Safe,40); Clock=0;
        Fx.Ring({X,Y-28},20,240,18,SpireRgb(Cards.IsValidIndex(Taken)?SpireFamilyInfo(SpireBoonInfo(Cards[Taken]).Family).Tone:0xf5b83a));
        return;
    }
    // Thumbs are still hammering the attack button when the cards come up.
    if(Shown<.55f) return;
    const FKey Slots[]={EKeys::One,EKeys::Two,EKeys::Three};
    const int32 Turn=int32(KeyPressed(EKeys::D)||KeyPressed(EKeys::Right))-int32(KeyPressed(EKeys::A)||KeyPressed(EKeys::Left));
    int32 Chosen=-1;
    if(Turn) { Line=Line<0?0:(Line+Turn+Cards.Num())%Cards.Num(); Sfx(ESpireSound::Select,Cam+480,.5f,1.3f); }
    for(int32 I=0;I<Cards.Num();I++)
    {
        if(Hover==Slots[I]&&Hover!=HoverWas&&Line!=I) { Line=I; Sfx(ESpireSound::Select,Cam+480,.4f,1.3f); }
        if(!KeyPressed(Slots[I])) continue;
        // On glass the first tap lights a card and the second takes it.
        if(bTouch&&!bPad&&Line!=I) { Line=I; Sfx(ESpireSound::Select,Cam+480,.6f,1.2f); }
        else Chosen=I;
    }
    HoverWas=Hover;
    if(KeyPressed(EKeys::Enter)||KeyPressed(EKeys::SpaceBar)) Chosen=Line;
    if(KeyPressed(EKeys::R)&&Swaps()>0) { if(bSock) bSock=false; else --Dice; DealCards(CardLeast); Shown=0; Line=bTouch&&!bPad?-1:1; Sfx(ESpireSound::Buy,Cam+480,1,1.3f); return; }
    if(KeyPressed(EKeys::G)) { Loot+=SkipGold(); bPatching=false; Taken=Cards.Num(); Taking=.2f; Sfx(ESpireSound::Buy,Cam+480); return; }
    if(!Cards.IsValidIndex(Chosen)) return;
    Line=Taken=Chosen; Taking=0;
    const int32 Grade=SpireBoonInfo(Cards[Chosen]).Rarity;
    Sfx(Grade>=Epic?ESpireSound::Verdict:ESpireSound::Pickup,Cam+480,1.1f,Grade>=Epic?1.3f:1.f); Sfx(ESpireSound::Buy,Cam+480,.8f,.9f+.1f*Grade);
}
void ASpireController::Take(int32 Id)
{
    Boons[Id]=FMath::Min(int32(Boons[Id])+1,SpireBoonInfo(Id).Levels); bPatching=false;
    if(Id==FullPlate) { HP+=20; Drain=float(HP)/MaxHealth(); }
    if(Id==PaperArmour) ArmourWait=0;
    if(!Order.Contains(Id)) Order.Add(Id);
}
void ASpireController::Heal(int32 Amount)
{
    const int32 N=FMath::Min(Amount,MaxHealth()-HP);
    if(N<=0||HP<=0) return;
    HP+=N; Drain=FMath::Max(Drain,float(HP)/MaxHealth());
    Label(X,Y-74,FString::Printf(TEXT("+%d"),N),0x7dffa0,1.8f);
}
int32 ASpireController::RollCost() const { return FMath::RoundToInt(35*(1-Boon(SecondWind)*.01f)); }
int32 ASpireController::GuardCost() const { return FMath::RoundToInt(20*(1-Boon(SecondWind)*.01f)); }

int32 ASpireController::Empower(FSpireEnemy& E,int32 Damage,bool& bCrit)
{
    // The hero's own blows: everything that makes them hit harder comes together here.
    float More=1+.1f*Whetted;
    if(TonicLeft) More+=.3f;
    if(HP<MaxHealth()*.35f) More+=Boon(LastEmber)*.01f;
    if(SkipTime) More+=SkipBonus*.01f;
    if(E.Ice) More+=Boon(Brittle)*.01f;
    float Chance=5+Boon(DeepStitch)+(bArmed&&ArmOf(Hero())==SpireArm::Light?8:0), Extra=1.6f;
    if(E.Bleed) { Chance+=Boon(OpenSeason); Extra+=BoonAt(OpenSeason,Boons[OpenSeason],true)*(Boons[OpenSeason]?.01f:0.f); }
    bCrit=Judged>0||bBeat||FMath::FRand()*100<Chance;
    if(bCrit) More*=Extra;
    if(bDouble) { More*=2; bDouble=false; bCrit=true; Label(E.X,E.Y-112,TEXT("PERFECT"),0x6affd0,2.2f); }
    return FMath::RoundToInt(Damage*More*PerkMight(E));
}
void ASpireController::Zap(FSpireEnemy& E,float Amount,uint32 Tone)
{
    // Damage from anything but the hero's own hand: no pause, no shove, and it sets nothing else off.
    if(E.HP<=0||E.Down||E.Signed||E.Charm||E.bGone) return;
    const int32 D=FMath::Max(1,FMath::RoundToInt(Amount*(E.Ice?1+Boon(Brittle)*.01f:1.f)*(E.Paint?E.Kind==3?1.15f:1.3f:1.f)));
    E.bSeen=true; E.Flash=FMath::Max(E.Flash,3);
    if(Options.bNumbers) Label(E.X,E.Y-(E.Kind==3?116.f:66.f),FString::FromInt(D),Tone,1.5f);
    if(D<E.HP) { E.HP-=D; return; }
    const bool bWas=bEcho;
    bEcho=true; E.HP=1; Hit(E,1,true,.6f); bEcho=bWas;
}
void ASpireController::Blast(FVector2f At,float Reach,float Amount,uint32 Tone,const FSpireEnemy* Not)
{
    Fx.Ring(At,14,Reach*2,14,SpireRgb(Tone)); Fx.Flash(At,Reach*1.7f,9,SpireRgb(Tone,.8f)); Fx.Sparks(At,0,16,1.1f,SpireRgb(Tone));
    Shake=FMath::Max(Shake,5.f);
    if(!BlastWait) { Sfx(ESpireSound::Smash,At.X,.7f,.8f); BlastWait=5; }
    for(FSpireEnemy& E:Enemies) if(&E!=Not&&E.HP>0&&FMath::Abs(E.X-At.X)<Reach&&(E.Kind==3?Gap(E,At.Y)<Reach:FMath::Abs(E.Y-26-At.Y)<Reach)) Zap(E,Amount,Tone);
}
void ASpireController::Arc(FVector2f From,int32 Num,float Amount,const FSpireEnemy* Not)
{
    TArray<int32> Done;
    for(int32 K=0;K<Num;K++)
    {
        int32 Best=-1; float Near=340;
        for(int32 I=0;I<Enemies.Num();I++)
        {
            const FSpireEnemy& E=Enemies[I];
            const float D=FMath::Abs(E.X-From.X)+FMath::Abs(E.Y-30-From.Y);
            if(&E==Not||E.HP<=0||E.Charm||Done.Contains(I)||D>=Near) continue;
            Near=D; Best=I;
        }
        if(Best<0) break;
        Done.Add(Best);
        FSpireEnemy& E=Enemies[Best];
        const FVector2f To(E.X,E.Y-(E.Kind==3?60:30));
        const bool bTwice=Boons[Superconductor]&&(E.Chill||E.Ice);
        Bolted(From,To); Zap(E,Amount,0x9ad8ff);
        if(bTwice) { Fx.Ring(To,10,90,10,SpireRgb(0xd8f4ff)); Zap(E,Amount,0xd8f4ff); }
        From=To;
    }
    if(Done.Num()&&!ZapWait) { Sfx(ESpireSound::Zap,From.X,.6f,1.15f); ZapWait=6; }
}
void ASpireController::Bleeds(FSpireEnemy& E,int32 Num)
{
    if(E.HP<=0||E.Signed) return;
    E.Bleed=Boons[RedLine]?E.Bleed+Num:FMath::Min(5,E.Bleed+Num); E.BleedTime=240;
    Fx.Blood({E.X,E.Y-30},float(Face),.22f);
    if(Boons[Cauterise]&&E.Burn&&E.Bleed>=3)
    {
        const float D=Boon(Cauterise)*E.Bleed;
        E.Bleed=0; E.Burn=0;
        Label(E.X,E.Y-104,TEXT("CAUTERISED"),0xff9a6a,1.9f);
        Blast({E.X,E.Y-28},70,D*.5f,0xff6a4a,&E); Zap(E,D,0xff7a4a);
    }
    else if(Boons[RedLine]&&E.Bleed>=10)
    {
        E.Bleed=3;
        Label(E.X,E.Y-104,TEXT("RED LINE"),0xff5a66,2.2f);
        Blast({E.X,E.Y-28},120,Boon(RedLine),0xff3a4a);
    }
}
void ASpireController::Burns(FSpireEnemy& E,int32 Seconds)
{
    if(E.HP<=0||E.Signed) return;
    E.Burn=FMath::Max(E.Burn,Seconds*60);
    if(Boons[SwampGas]&&E.Venom&&!E.Gas)
    {
        const float D=Boon(SwampGas)*E.Venom;
        E.Gas=75; E.Venom/=2;
        Label(E.X,E.Y-104,TEXT("SWAMP GAS"),0xc8f04a,1.9f);
        Blast({E.X,E.Y-28},120,D,0xb8e83a);
    }
}
void ASpireController::Poisons(FSpireEnemy& E,int32 Num)
{
    if(E.HP<=0||E.Signed||Num<=0) return;
    E.Venom=FMath::Min(Boons[OldRecipe]?24:12,E.Venom+Num); E.VenomTime=360;
    if(E.Burn&&Boons[SwampGas]) Burns(E,1);
}
void ASpireController::Chills(FSpireEnemy& E,int32 Num)
{
    if(E.HP<=0||E.Signed||E.Ice||E.Thaw) return;
    E.Chill+=Num; E.ChillTime=200;
    if(E.Chill<(E.Kind==3?12:5)) return;
    Freezes(E);
    if(!Boons[AbsoluteZero]) return;
    Fx.Ring({E.X,E.Y-28},20,380,20,SpireRgb(0xd8f4ff));
    for(FSpireEnemy& O:Enemies) if(&O!=&E&&O.HP>0&&!O.Ice&&!O.Thaw&&FMath::Abs(O.X-E.X)<190&&FMath::Abs(O.Y-E.Y)<120) Freezes(O);
}
void ASpireController::Freezes(FSpireEnemy& E)
{
    // Guardians shrug it off sooner, and nobody can be held without a rest in between.
    const float Seconds=Boons[ColdHands]?Boon(ColdHands):1.2f;
    E.Chill=0; E.Ice=FMath::RoundToInt(Seconds*(E.Kind==3?26:60)); E.Thaw=E.Ice+(E.Kind==3?300:90);
    E.Stun=FMath::Max(E.Stun,E.Ice); E.Wind=E.Rush=0;
    Fx.Ring({E.X,E.Y-28},90,14,12,SpireRgb(0xd8f4ff)); Fx.Sparks({E.X,E.Y-30},0,12,.7f,SpireRgb(0xe8faff));
    Label(E.X,E.Y-96,TEXT("FROZEN"),0xbfeaff,1.7f);
    Sfx(ESpireSound::Freeze,E.X,.6f,1.2f);
}
void ASpireController::BoonHit(FSpireEnemy& E,bool bCrit)
{
    // Follows each of the hero's own hits.
    const FVector2f At(E.X,E.Y-30);
    if(Boons[PaperCut]) Bleeds(E,1);
    if(bCrit&&Boons[DeepStitch]) Bleeds(E,2);
    if(bCrit&&Boons[Matchhead]&&!MatchWait) { MatchWait=16; Blast(At,85,Boon(Matchhead),0xff9a3a); }
    if(bCrit&&Boons[SweetTooth]&&!SweetWait) { SweetWait=20; Heal(int32(Boon(SweetTooth))); }
    if(bLastBlow)
    {
        if(Boons[Kindling]) { Burns(E,int32(BoonAt(Kindling,Boons[Kindling],true))); Fx.Flash(At,110,9,SpireRgb(0xff8a3a)); }
        if(Boons[OldRecipe]&&E.Venom) { Poisons(E,E.Venom); Fx.Ring(At,14,90,12,SpireRgb(0x9adf4a)); }
    }
    if(Boons[ColdHands]) Chills(E,1);
    if(Boons[ThornTea]&&E.Venom) Poisons(E,int32(Boon(ThornTea)));
    if(Boons[StaticStep]&&StaticTime) { StaticTime=0; Arc(At,int32(BoonAt(StaticStep,Boons[StaticStep],true)),Boon(StaticStep),&E); }
    if(Boons[ForkedTongue]&&++HitCount>=4) { HitCount=0; Arc({X,Y-30},int32(BoonAt(ForkedTongue,Boons[ForkedTongue],true)),Boon(ForkedTongue),nullptr); }
}
void ASpireController::BoonFell(FSpireEnemy& E)
{
    // Follows anyone falling, whatever felled them. What it sets off can fell others in turn.
    const FVector2f At(E.X,E.Y-28);
    if(Boons[SmallMercies]) Heal(int32(Boon(SmallMercies)));
    if(E.Bleed)
    {
        if(Boons[RedTithe]) Heal(int32(Boon(RedTithe)));
        if(Boons[RedHarvest])
        {
            Blast(At,115,Boon(RedHarvest),0xff4a55);
            for(FSpireEnemy& O:Enemies) if(O.HP>0&&FMath::Abs(O.X-E.X)<115&&FMath::Abs(O.Y-E.Y)<80) Bleeds(O,2);
        }
    }
    if(E.Burn&&Boons[PowderKeg])
    {
        Blast(At,135,Boon(PowderKeg),0xff8a3a);
        for(FSpireEnemy& O:Enemies) if(O.HP>0&&FMath::Abs(O.X-E.X)<135&&FMath::Abs(O.Y-E.Y)<90) Burns(O,3);
    }
    if(E.Ice&&Boons[GlassGarden])
    {
        Sfx(ESpireSound::Smash,E.X,.9f,1.3f);
        Blast(At,150,Boon(GlassGarden),0xd8f4ff);
        for(FSpireEnemy& O:Enemies) if(O.HP>0&&FMath::Abs(O.X-E.X)<150&&FMath::Abs(O.Y-E.Y)<90) Chills(O,2);
    }
    if(E.Venom&&Boons[Contagion])
    {
        TArray<int32> Done;
        for(int32 K=0;K<int32(Boon(Contagion));K++)
        {
            int32 Best=-1; float Near=420;
            for(int32 I=0;I<Enemies.Num();I++)
            {
                const float D=FMath::Abs(Enemies[I].X-E.X)+FMath::Abs(Enemies[I].Y-E.Y);
                if(Enemies[I].HP>0&&&Enemies[I]!=&E&&!Done.Contains(I)&&D<Near) { Near=D; Best=I; }
            }
            if(Best<0) break;
            Done.Add(Best); Poisons(Enemies[Best],E.Venom);
            Fx.Beam(At,{Enemies[Best].X,Enemies[Best].Y-28},4,14,SpireRgb(0x9adf4a));
        }
    }
}
void ASpireController::BoonRoll()
{
    if(Boons[StaticStep]) StaticTime=90;
    if(Boons[CinderPath]) for(int32 I=0;I<3;I++) Haunts.Add({FVector2f(X+Face*(10.f+I*44),FloorUnder(X+Face*(10.f+I*44),Y-6)),0,-I*5});
    if(Boons[Snowblind])
    {
        const FVector2f At(X,Y-24);
        Blast(At,95,Boon(Snowblind),0xd0f0ff);
        for(FSpireEnemy& E:Enemies) if(E.HP>0&&FMath::Abs(E.X-X)<95&&Gap(E,Y)<80) Chills(E,int32(BoonAt(Snowblind,Boons[Snowblind],true)));
    }
    if(Boons[Afterimage]||Boons[NobodyHome]) Haunts.Add({FVector2f(X,Y),1,0,Face});
    if(Boons[NobodyHome]) { Rush=Face*8.f; Haunts.Add({FVector2f(X+Face*190.f,Y),1,-10,-Face}); Fx.Smoke({X,Y-26},0,10,SpireRgb(0x1a3a38,.9f)); }
    if(Boons[LightningRod]) Arc({X,Y-60},2,Boon(LightningRod),nullptr);
}
void ASpireController::BoonParry(FSpireEnemy* E)
{
    const FVector2f At(X,Y-28);
    if(Boons[Judgement]) { Judged=int32(Boon(Judgement)*60); Fx.Ring(At,20,220,18,SpireRgb(0xffd45e)); Label(X,Y-98,TEXT("JUDGEMENT"),0xffd45e,2.2f); }
    if(Boons[ReturnPost]) Blast(At,120,Boon(ReturnPost),0xffd45e);
    if(E&&Boons[PoisonPen]) Poisons(*E,int32(Boon(PoisonPen)));
    if(Boons[ColdShoulder])
    {
        if(E&&!E->Ice) Freezes(*E);
        for(FSpireEnemy& O:Enemies) if(O.HP>0&&FMath::Abs(O.X-X)<170&&Gap(O,Y)<90) Chills(O,2);
    }
    if(Boons[HouseWins])
    {
        Fx.Ring(At,30,900,26,SpireRgb(0xffe08a)); Shake=12;
        for(FSpireEnemy& O:Enemies) if(O.HP>0&&FMath::Abs(O.X-X)<480&&Gap(O,Y)<200) { O.Wind=0; O.Stun=FMath::Max(O.Stun,O.Kind==3?24:80); Zap(O,Boon(HouseWins),0xffd45e); }
    }
}
bool ASpireController::BoonHurt(FSpireEnemy* E)
{
    // An attack has reached the hero: true when it goes no further.
    if(E)
    {
        if(Boons[ThornCoat]) { Fx.Sparks({E->X,E->Y-30},0,12,.9f,SpireRgb(0xffe6a0)); Zap(*E,Boon(ThornCoat),0xffd45e); }
        if(Boons[PoisonPen]) Poisons(*E,int32(Boon(PoisonPen)));
    }
    if(!Boons[PaperArmour]||ArmourWait) return false;
    ArmourWait=int32(Boon(PaperArmour)*60); Safe=40; Freeze=5; Shake=5;
    Label(X,Y-84,TEXT("ARMOUR"),0xffe6b0,2.1f);
    Fx.Shatter({X,Y-34},float(-Face),2); Fx.Ring({X,Y-30},30,130,12,SpireRgb(0xfff0d0)); Sfx(ESpireSound::Shatter,X,.7f,1.5f);
    return true;
}
void ASpireController::Dodged()
{
    // Called when an attack passes through a roll.
    if(DodgeWait) return;
    DodgeWait=50; Energy=FMath::Min(100.f,Energy+12);
    Fx.Ring({X,Y-28},24,150,14,SpireRgb(0x6affd0));
    if(Boons[BorrowedTime]) Heal(int32(Boon(BorrowedTime)));
    if(!Boons[PerfectHour]) return;
    Lull=int32(Boon(PerfectHour)*60); bDouble=true; Punch=.04f;
    Label(X,Y-92,TEXT("PERFECT HOUR"),0x6affd0,2.4f);
    Sfx(ESpireSound::Toll,X,.7f,1.6f);
}
void ASpireController::BoonSkill()
{
    if(Boons[Thunderhead]) Arc({X,Y-160},int32(BoonAt(Thunderhead,Boons[Thunderhead],true)),Boon(Thunderhead),nullptr);
    if(Boons[BadMedicine])
    {
        Fx.Smoke({X,Y-24},0,16,SpireRgb(0x7ac83a,.8f)); Fx.Ring({X,Y-24},20,520,20,SpireRgb(0x9adf4a));
        for(FSpireEnemy& E:Enemies) if(E.HP>0&&FMath::Abs(E.X-X)<270&&Gap(E,Y)<120) Poisons(E,int32(BoonAt(BadMedicine,Boons[BadMedicine],true)));
    }
}
bool ASpireController::Encore()
{
    if(!Boons[SecondAct]||bEncored) return false;
    bEncored=true; HP=MaxHealth()/2; Drain=float(HP)/MaxHealth(); Safe=120; Freeze=16; Slow=30;
    Label(X,Y-96,TEXT("SECOND ACT"),0xff7aa8,3);
    Fx.Ring({X,Y-28},20,420,28,SpireRgb(0xff7aa8)); Fx.Flash({X,Y-28},380,18,SpireRgb(0xff9ac0)); Fx.Sparks({X,Y-28},0,40,1.4f,SpireRgb(0xffd8e8));
    Sfx(ESpireSound::Renew,X,1.2f);
    for(FSpireEnemy& E:Enemies) if(FMath::Abs(E.X-X)<260&&Gap(E,Y)<140) { E.Wind=0; E.Stun=FMath::Max(E.Stun,E.Kind==3?30:90); E.Push=E.X>X?9.f:-9.f; }
    return true;
}
void ASpireController::StepBoons()
{
    for(int32* Timer:{&StaticTime,&MatchWait,&SweetWait,&BlastWait,&ZapWait,&DodgeWait,&Lull,&SkipTime,&Judged}) if(*Timer>0) --*Timer;
    if(ArmourWait&&!--ArmourWait) { Fx.Ring({X,Y-30},90,30,14,SpireRgb(0xfff0d0)); Sfx(ESpireSound::Pickup,X,.6f,1.4f); }
    const bool bPulse=Ticks%30==0;
    const float Cut=Boons[PaperCut]?Boon(PaperCut):2*BoonScale();
    const float Drip=BoonAt(BadMedicine,1,false)*(1+Boon(SlowDrip)*.01f);
    const float Heat2=Boons[Kindling]?Boon(Kindling):5*BoonScale();
    for(FSpireEnemy& E:Enemies)
    {
        if(E.HP<=0) continue;
        if(E.Gas) --E.Gas;
        if(E.Thaw) --E.Thaw;
        if(E.Ice&&!--E.Ice) Fx.Shatter({E.X,E.Y-26},1,2);
        if(E.ChillTime&&!--E.ChillTime) E.Chill=0;
        if(E.BleedTime&&!Boons[RedLine]&&!--E.BleedTime) E.Bleed=0;
        if(E.VenomTime&&!--E.VenomTime) E.Venom=0;
        if(E.Burn) --E.Burn;
        // Small signs of what is at work, a few at a time.
        const FVector2f At(E.X+FMath::FRandRange(-12.f,12.f),E.Y-FMath::FRandRange(10.f,E.Kind==3?90.f:46.f));
        if(E.Burn&&Ticks%5==0) Fx.Sparks(At,0,1,.5f,SpireRgb(0xffa040));
        if(E.Venom&&Ticks%14==0) Fx.Smoke(At,0,1,SpireRgb(0x86c83a,.55f));
        if(E.Bleed&&Ticks%18==0) Fx.Sparks(At,0,1,.3f,SpireRgb(0xe02a3a));
        if(!bPulse) continue;
        const float B=E.Bleed*Cut*.5f, F=E.Burn?Heat2*.5f:0.f, Sick=E.Venom*Drip*.5f;
        if(Boons[SlowDrip]&&Sick>0) { Dripped+=Sick; const float Per=BoonAt(SlowDrip,Boons[SlowDrip],true); if(Dripped>=Per) { Dripped-=Per; Heal(1); } }
        if(B+F+Sick>0) Zap(E,B+F+Sick,B>=F&&B>=Sick?0xff6a70:F>=Sick?0xffa050:0xa8e05a);
    }
    for(int32 I=0;I<Haunts.Num();I++)
    {
        FSpireHaunt& H=Haunts[I];
        ++H.Time;
        if(H.Kind==0)
        {
            if(H.Time>0&&H.Time%4==0) Fx.Sparks(H.Pos+FVector2f(FMath::FRandRange(-20.f,20.f),-6),0,1,.45f,SpireRgb(I%2?0xffb040:0xff7a2a));
            if(H.Time>0&&H.Time%30==5) for(FSpireEnemy& E:Enemies) if(E.HP>0&&FMath::Abs(E.X-H.Pos.X)<36&&FMath::Abs(E.Y-H.Pos.Y)<34) { Zap(E,Boon(CinderPath),0xffa050); Burns(E,2); }
            if(H.Time>int32(BoonAt(CinderPath,FMath::Max<int32>(1,Boons[CinderPath]),true)*60)) H.Kind=-1;
        }
        else if(H.Time==24)
        {
            const float D=FMath::Max(Boon(Afterimage),Boon(NobodyHome));
            Fx.Beam(H.Pos+FVector2f(-46,-46),H.Pos+FVector2f(46,-14),6,12,SpireRgb(0x6affd0)); Sfx(ESpireSound::Shade,H.Pos.X,.5f,1.3f);
            for(FSpireEnemy& E:Enemies) if(E.HP>0&&FMath::Abs(E.X-H.Pos.X)<78&&FMath::Abs(E.Y-H.Pos.Y)<64) Zap(E,D,0x8affdc);
        }
        else if(H.Time>40) H.Kind=-1;
    }
    Haunts.RemoveAll([](const FSpireHaunt& H){ return H.Kind<0; });
    if(Haunts.Num()>18) Haunts.RemoveAt(0);
    if(Boons[Teacup]&&Ticks%180==0) Arc({X,Y-130},3,Boon(Teacup),nullptr);
    if(Boons[SundaySun])
    {
        const FVector2f S=SunAt();
        if(Ticks%6==0) Fx.Sparks(S,0,1,.4f,SpireRgb(0xffd060));
        if(Ticks%24==0) for(FSpireEnemy& E:Enemies) if(E.HP>0&&FMath::Abs(E.X-S.X)<52&&FMath::Abs(E.Y-26-S.Y)<60) { Zap(E,Boon(SundaySun),0xffc050); Burns(E,2); }
    }
}
FVector2f ASpireController::SunAt() const { return FVector2f(X+FMath::Cos(Ticks*.055f)*84,Y-34+FMath::Sin(Ticks*.055f)*26); }
