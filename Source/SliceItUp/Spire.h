#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "GameFramework/SaveGame.h"
#include "SpireArt.h"
#include "SpireBoons.h"
#include "SpireFx.h"
#include "SpireHeroes.h"
#include "SpirePerks.h"
#include "SpireArms.h"
#include "SpireSound.h"
#include "SpireLoot.h"
#include "SpireLate.h"
#include "Spire.generated.h"

class UTexture2D;
class UAudioComponent;
class USoundWaveProcedural;
class FSpirePainter;

UCLASS()
class USpireSave : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY() int32 Runs=0;
    UPROPERTY() int32 Bank=0;
    UPROPERTY() int32 Health=0;
    UPROPERTY() int32 Power=0;
    UPROPERTY() int32 Hero=0;
    /** One bit per hero and tier for skins owned; three bits per hero for the one worn, 0 being the usual look. */
    UPROPERTY() int32 Owned=0;
    UPROPERTY() int32 Worn=0;
    /** Raised when saved numbers change meaning. */
    UPROPERTY() int32 Version=0;
    UPROPERTY() int32 Deepest=0;
    /** Which place a run starts in. */
    UPROPERTY() int32 Begin=0;
    /** Bomb looks bought, one bit each, and the one in use, 0 being none. */
    UPROPERTY() int32 Trails=0;
    UPROPERTY() int32 Trail=0;
    /** One number per hero: the skins owned as bits, and from the ninth bit up the one worn, 0 being the usual look. */
    UPROPERTY() TArray<int32> Looks;
    /** The outfit put together in the wardrobe: a piece for each of seven categories, then its colour. */
    UPROPERTY() TArray<int32> Wear;
    /** Every setting by number, as in SpireSetting. */
    UPROPERTY() TArray<float> Settings;
    /** The perks picked last, one bit each. */
    UPROPERTY() int32 Perks=0;
    /** One number per hero: weapons owned (3 bits), their looks owned (5 bits each), the one in hand (2 bits, 0 being the usual), the look on each (3 bits each). */
    UPROPERTY() TArray<int32> Arms;
    /** The run to go on with: how it stood at the door of its floor, number by number; empty when there is none. */
    UPROPERTY() TArray<int32> Held;
};

/** The places a run passes through. The first three belong to the Warden, Mother Porcelain and Madam Proxy. */
struct FSpireRealmInfo { const TCHAR* Name; const TCHAR* Rule; const TCHAR* Boss; const TCHAR* Line; uint32 Tone, Edge; };
const FSpireRealmInfo& SpireRealmInfo(int32 Realm);

UCLASS()
class ASpireMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ASpireMode();
};

struct FSpireEnemy
{
    float X,Y;
    int Kind, HP, Max;
    int Face=-1, Wind=0, Cool=25, Stun=0, Flash=0;
    float Push=0;
    // Presentation: previous position, distance walked, follow-through and how much of the bar is still draining.
    float OldX=X, Walk=0, Drain=1;
    int Recover=0, Alert=0;
    bool bSeen=false, bCut=false;
    // Hit once by the hero already.
    bool bWoken=false;
    // The stretch of floor it keeps to, and what hero skills are doing to it.
    float Left=0, Right=99999, Pull=0;
    int Charm=0, Mark=0, MarkTime=0;
    // 1 for Mother Porcelain and her household, 2 for Madam Proxy; both fight differently from the Warden's.
    int Look=0, Turn=0;
    // Marked by Tamsin to pay her debts.
    bool bBid=false;
    // Madam Proxy: ticks left lying down before somebody else's life lifts her, a spell under way and which one.
    int Down=0, Spell=0, Move=0;
    // Hits left before someone she signed is let go.
    int Signed=0;
    // Where its feet belong; Rise is its speed while a fruit holds it or it falls back, bAloft while either lasts.
    float Home=0, Rise=0, Aim=0;
    bool bAloft=false, bBare=false, bTwin=false;
    int Rush=0, Long=30;
    // What the player's blessings have done to it. Bleed, Chill and Venom count stacks, the rest are ticks.
    int Special=0, Elite=0, Ward=0;
    bool bGone=false;
    // A foe going up after the player, or back down: ticks left, where from and to, and the floor it calls its own.
    int Leap=0, Bored=0, Answers=0;
    // A guardian's fight: the move under way and its age, the last two, moves in this string, its phase, and ticks of fury.
    int Act=0, ActAt=0, LastAct=0, OldAct=0, Chain=0, Stage=1, Fury=0, Beat=0;
    // Which side the player was on, and ticks since they slipped past.
    int Side=0, Swap=0;
    // The late guardians: health a tick ago, blows taken, ticks until the second half of a trick, and which way it went.
    int Before=0, Hits=0, Echo=0, Way=0;
    // Ticks a weak spot Jay found stays open, and whether root access turned it.
    int Exploit=0; bool bRooted=false;
    // The marks of a front and a back dagger, in ticks.
    int Front=0, Back=0;
    // Ticks in which its next wind-up is seen coming.
    int Seen=0;
    // Holes in a ticket, and which paper beast went through it last.
    // Harm that waits for time to go on, and ticks left in a lift cage.
    int Held=0, Hoist=0;
    int Scald=0, Punched=0, Shadowed=0, ShadowTime=0;
    float FromX=0, FromY=0, ToX=0, ToY=0, FloorL=0, FloorR=0, FloorY=0;
    bool bPerch=false;
    int Paint=0, Bleed=0, BleedTime=0, Burn=0, Chill=0, ChillTime=0, Ice=0, Thaw=0, Venom=0, VenomTime=0, Gas=0;
};
/** One of the townspeople whose lives Madam Proxy spends. State: 0 bound to her, 1 freed, 2 spent. */
struct FSpireFlock { FVector2f Pos; int Face, Time=0, Seek=-1; };
struct FSpireFolk { float X; int Who; int State=0, Time=0, Thread=2; };
/** Her seal on the ground; the weight lands when Time reaches SealFall. */
struct FSpireSeal { FVector2f Pos; int Time=0; bool bFriendly=false; };
/** Station: one moment of the player, played back three seconds later. */
struct FSpirePast { FVector2f Pos; ESpireClip Clip; float Alpha; int Face, Damage; float Reach; };
/** Station: a blow that lands again. */
struct FSpireLate { FVector2f Pos; float Reach; int Damage, Time, Wait; bool bFriendly; };
/** Hush: a loud moment, frozen. Time counts up; it stands until CrystalLife. */
struct FSpireCrystal { float X, Base, Tall; int Time=0, Art=0; bool bFoe=false, bGone=false; };
/** Orchard: State 0 hanging, 1 cut and pulling, 2 growing back. A thrown one never grows back. */
struct FSpireFruit { FVector2f Pos; int State=0, Time=0; bool bThrown=false; };
/** A solid post standing on the floor; its top can be stood on and its sides kicked off. */
struct FSpirePost { float A, B, Top; };
/** A ghost fighting for the player. */
/** A ragged cut left in the air, and the stroke a skin leaves behind a swing. */
struct FSpireTear { FVector2f A, B; float Wide=10; uint32 Tone=0; int32 Life=1, Long=1, Seed=0; };
/** A drawn effect of the worn skin: which one, where, and whether it goes along with the hero. */
struct FSpireShow { FVector2f At; float Scale=1.5f, Angle=0; int32 Row=0, Face=1, Life=1, Long=1; bool bAlong=false; };
struct FSpireStroke { FVector2f At; float Reach=90; int32 Combo=0, Face=1, Life=1, Long=1; };
/** A splash on the glass, in the colour of whoever it came from. */
struct FSpireStain { FVector2f At; float Size=40; uint32 Tone=0; int32 Life=1, Long=1; };
struct FSpireAlly
{
    FVector2f Pos;
    int Life;
    int Cool=20, Swing=0, Face=1;
    FVector2f Old=Pos;
    // Somebody Wren called back: who it was, and the ticks it still needs to climb out.
    bool bRaised=false, bElite=false;
    int Kind=0, Look=0, Special=0, Rising=0, Full=1;
};
/** A foe that fell where Wren can find it. */
struct FSpireBody { FVector2f Pos; int Kind=0, Look=0, Special=0, Time=0; bool bElite=false; };
/** Something a hero left standing or running: it works by itself until Time is up. */
namespace SpirePlant { enum { Rocket, Chime, Teeth, Spike, Spiked, Heron, Boar, Hare, Wardrobe, Stop, Dust, Partner, Glass, Hail, Fog, Arrow, Ball }; }
struct FSpirePlant { FVector2f Pos=FVector2f(0,0), Old=FVector2f(0,0); int Kind=0, Face=1, Time=0, Long=1, Held=0, Worth=0; FVector2f Vel=FVector2f(0,0); };
/** A hole through the floor of Tier, leading to the storey below. */
struct FSpireShaft { float A,B; int32 Tier; };
/** A lift filling one shaft. Y is the deck; Goal is 0 for the upper floor, 1 for the lower. Ride counts the ticks of a trip with the hero inside. */
/** Something a late place does by itself. Rule is the place it comes from; Turn sets its timing, State how far along it is. */
struct FSpireFixture { float A=0, B=0, Y=0, Home=0, Far=0; int32 Rule=0, Turn=0, State=0, Time=0; };
struct FSpireLift { int32 Shaft=0; float A=0, B=0, Top=0, Low=0, Y=0, OldY=0; int32 Goal=1, Ride=0, Hold=0; };
/** Solid rock filling a storey between two points. */
struct FSpireBlock { float A,B; int32 Tier; };
struct FSpireChest { FVector2f Pos; int32 Gold; int32 Open=0; bool bHigh=false, bRich=false; int32 Tier=-1, Near=0; TArray<int32> Holds; };
/** A stretch of road that closes until everyone sent into it is beaten. State: 0 waiting, 1 under way, 2 won. */
struct FSpireFight
{
    float A, B;
    int32 Waves, Kind; // Kind: 0 usual, 1 led by an elite, 2 the challenge behind a door
    int32 State=0, Wave=0, Time=0;
};
/** Somewhere to step through with the use button. Kind: 0 challenge, 1 locked treasure, 2 secret behind a cracked wall, 3 the way back. */
struct FSpireDoor { FVector2f Pos; float To; int32 Kind; int32 Cracks=0; bool bUsed=false; };
/** A blowhole in the floor, on a clock. */
struct FSpireVent { float X; int32 Phase; };
/** A stretch of the main road that hurts to stand in. */
namespace SpireMire { enum { Lava, Acid, Tide, Tar, Brine, Live }; }
struct FSpireMire { float A=0, B=0; int32 Kind=0, Phase=0; };
/** Something burning, freezing or fizzing on the floor. Element: 0 fire, 1 frost, 2 venom, 3 storm. */
struct FSpirePool { FVector2f Pos; int32 Element, Time=0; };
/** A place where the road splits around a rockfall; Low and High are the shafts to either side, or 0. */
struct FSpireFork { float LowA, LowB, HighA, HighB, Fall; int32 Shut; int32 In[2]={-1,-1}, Out[2]={-1,-1}; };
/** Special foes, from the third place of a run onwards. */
namespace SpireSpecial { enum { None, Understudy, Doorman, Bellringer, Clapper, Kettle, Lamplighter, Collector, Crease, Count }; }
/** What marks out an elite, as bits. */
namespace SpireElite { enum { Swift=1, Warded=2, Splitting=4, Vampiric=8, Volatile=16, Stormy=32 }; }
enum class ESpireShot : uint8 { Orb, Gust, Beast, Case, Wave, Shard, Fruit, Lamp };
struct FSpireShot
{
    FVector2D Pos, Vel;
    bool Friendly;
    int Damage, Life=95;
    ESpireShot Kind=ESpireShot::Orb;
    int Turn=0;
};
struct FSpireText
{
    float X,Y;
    FString Message;
    int Life=40;
    FLinearColor Color=FLinearColor(1,.85f,.45f);
    float Scale=1.5f;
};
/** Something lying around that can be picked up and thrown. */
struct FSpireProp
{
    FVector2f Pos;
    int Type;
    FVector2f Vel=FVector2f(0,0);
    float Angle=0;
    int State=0; // 0 lying, 1 held, 2 flying, 3 falling loose
};
struct FSpireTrail
{
    FVector2f Pos;
    ESpireClip Clip;
    float Alpha;
    int Face, Life;
};
/** An on-screen control; Radius is in layout units and Key is what it stands in for. */
struct FSpireButton
{
    FKey Key;
    FVector2f At;
    float Radius;
    const TCHAR* Name;
    /** Half the size of a square-cornered button; round ones leave it empty and use Radius. */
    FVector2f Half=FVector2f(0,0);
};
struct FSpireFinger
{
    int State=0;
    FKey Key;
    FVector2f From=FVector2f(0,0);
};
/** Player preferences. The phone version has a settings screen for them; elsewhere the defaults apply. */
struct FSpireOptions
{
    float ButtonSize=1, ButtonAlpha=1, DeadZone=1, Shake=1, Glare=1, Speed=1;
    bool bLefty=false, bFixedStick=false, bHoldAttack=false, bNumbers=true, bBlood=true, bMap=true, bTips=true, bFine=true;
    /** 0 story, 1 normal, 2 hard. */
    int32 Challenge=1;
    /** Accessibility: larger attack warnings, and a dimmed backdrop so that fighters stand out. */
    bool bWarn=false, bCalm=false, bRumble=true, bRate=false;
};
/** Everything the settings screen can change. The numbers are saved, so new ones go at the end. */
namespace SpireSetting
{
    enum { Size, See, Dead, Lefty, Fixed, Hold, Music, Sound, Fine, Shake, Glare, Numbers, Blood, Map, Tips, Level, Speed, Quality, Rate, Bright, ShowRate, Warn, Calm, Rumble, Full, Count };
    enum { Slider, Toggle, Pick, Action };
}
struct FSpireSettingInfo { const TCHAR* Name; const TCHAR* Help; int32 Kind; float First, Min, Max, Step; const TCHAR* Names[3]; };
const FSpireSettingInfo& SpireSettingInfo(int32 Id);

enum class ESpirePhase { Hub, Run, Fallen, Won, Pause, Choice, Trade };

UCLASS()
class ASpireController : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void PlayerTick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    UPROPERTY() TObjectPtr<USpireSave> Profile;
    ESpirePhase Phase=ESpirePhase::Hub;
    TArray<FSpireEnemy> Enemies;
    TArray<FVector> Platforms;
    TArray<FSpireShot> Shots;
    TArray<FSpireText> Labels;
    int32 Patches() const;
    /** Heroes of one class in order, and where the menus put them and the class tabs. */
    TArray<int32> Roster(int32 Class) const;
    void NextHero(int32 Way);
    FVector2f ClassTab(int32 I) const { return Screen==GalleryPage&&!bShop?FVector2f(404.f+I*118,44):FVector2f(389.f+I*121,500); }
    const FVector2f TalePage=FVector2f(788,134), TaleHalf=FVector2f(126,26);
    static float RosterX(int32 I) { return 365.f+I*76; }
    static FKey ClassKey(int32 I) { const FKey K[]={EKeys::F1,EKeys::F2,EKeys::F3,EKeys::F4,EKeys::F5}; return K[I]; }
    /** The middle of a skin card, and half its width: five fit where four did. */
    float SkinX(int32 I) const { const int32 N=SpireLooks(Hero()); return 480+(I-(N-1)*.5f)*(N>5?154:N>4?182:214); }
    float SkinHalf() const { return SpireLooks(Hero())>5?72.f:SpireLooks(Hero())>4?86.f:97.f; }
    // Jay: ticks of root access left, what the last boss still owes, and whether the cards on the table are patches.
    static constexpr int32 RootLength=360, ExploitLength=420;
    // The musician's beat (0 to 1 between two beats) and waiting notes, the lifter's plates, the unmasked one's open wings, and what is being carried.
    static constexpr int32 NotesFull=5, PlatesFull=3, CarryFull=5, CarryLength=600, BraceLength=40, SeenLength=360, DemonLength=720, PrestoLength=540;
    float Pulse=0, Tempo=120, LastHeard=-1;
    int32 Notes=0, Plates=0, Carried=0, CarryTime=0, Bracing=0, Demon=0, DemonHP=0, Presto=0;
    bool bInTime=false, bSolo=false, bForms=false, bOrgan=false;
    bool OnBeat() const;
    void KeepTime(); void StepFour(); void ResetFour(); bool FourSkill(); void FourUltimate(bool bSecond); void FourLanded(FSpireEnemy& E,int32 Damage);
    /** Changes the numbers of one swing by what the hero is holding or feeling. */
    void Temper(FSpireHeroInfo& Me,bool bLast);
    // The organist: pistols that reach, blood, bats, and ten seconds of a great instrument.
    struct FBat { FVector2f Pos, Old, Vel; int32 Life=0, Time=0; bool bFull=false, bPlain=false; };
    static constexpr int32 BloodFull=6, RecitalLength=600, ReachFar=430, ReachNear=270;
    TArray<FBat> Bats;
    int32 Vial=0, BloodTime=0, Recital=0, Mended=0; bool bShooting=false;
    FVector2f Barrel=FVector2f(0,0), Sighted=FVector2f(0,0); float OrganX=0;
    void Volley(const FSpireHeroInfo& Me,bool bLast); bool Chorus(); void Perform(); void Recite(); void StepOrgan(); void ResetOrgan(); void OrganLanded(FSpireEnemy& E); void Drawn(int32 Num);
    int32 Bear(int32 Damage);
    float Pace() const;
    /** Tick of the ultimate on which a blow lands. */
    int32 BlowAt(bool bSecond) const;
    int32 Root=0, PatchDue=0;
    // The ten newcomers: another shape and its great move, a wound spring and the spin it buys, the next puppet, elites beaten, a ring of moths.
    static constexpr int32 DevilLength=1200, GreatLength=36, WoundFull=8, CourtLength=420;
    int32 Devil=0, Great=0, Wound=0, Spin=0, Puppet=0, PaperOut=0, Beaten=0, Court=0, MothWait=0;
    bool bCandle=false;
    TArray<FSpirePlant> Plants;
    // The nine who came last. Stopped: ticks during which only the hero moves; bosses wake up sooner.
    static constexpr int32 StopLength=180, StopBoss=120, HoistLength=46, BetLength=480, LeanLength=28, CounterLength=110, BoostLength=150, RallyLength=480, RallyFull=5, SlipFull=5, GuestStep=20;
    int32 Stopped=0, GuestDo=0, GuestTime=0, GuestFull=1, GuestIn=0, Bet=0, BetHits=0, Luck=0, Weather=0, Lean=0, Counter=0, Slipped=0, Boost=0, Rally=0, RallyTime=0, LastBlow=-1;
    bool bLit=false, bHeads=false, bGuestNear=false;
    static bool Hosts(int32 Who);
    bool Halted(const FSpireEnemy& E) const;
    static constexpr int32 FuryLength=420;
    /** How far a height is from a foe's body. Guardians are tall, so a blow from a ledge beside one reaches it. */
    static float Gap(const FSpireEnemy& E,float At) { return At>E.Y?At-E.Y:FMath::Max(0.f,E.Y-At-(E.Kind==3?130.f:0.f)); }
    void Draw(TArray<int32>& Out,int32 Num,bool bRich) const; void FillChest(FSpireChest& C); void SpillThese(FVector2f At,const TArray<int32>& Out);
    static constexpr int32 ChestPop=20;
    int32 ActTick(const FSpireEnemy& E,int32 Tick) const;
    int32 PickMove(const FSpireEnemy& E,float DX) const;
    void BeginMove(FSpireEnemy& E,int32 Which,float DX); void NextStage(FSpireEnemy& E); void LandMove(FSpireEnemy& E,const struct FSpireMove& M,int32 Hit01);
    bool InReach(const FSpireEnemy& E,float Ahead,float Behind,float Up) const; bool StepGuardian(FSpireEnemy& E,float DX,float DY);
    FSpirePlant* Planted(int32 Kind);
    void GuestActs(int32 Row,int32 Length); void TemperGuests(FSpireHeroInfo& Me,bool bLast); void GuestLanded(FSpireEnemy& E,int32 Damage); bool GuestSkill(); void GuestUltimate(int32 Blow); void GuestFrame();
    void RollBall(FVector2f At,FVector2f Way,int32 Worth,int32 Time); void SlipAway(FSpireEnemy* E); void Resume(bool bBosses); void StepGuests(); void StepGuestPlant(FSpirePlant& S); void ResetGuests(bool bRun);
    TArray<FSpireBody> Bodies;
    static bool Turns(int32 Who);
    // The sawhand: which form, the cutscene into the next, the wax running off, what is left of Overdrive, and how bloody it has got.
    static constexpr int32 CutLead=24, CutLength2=174, CutLength3=264, RipLength=20, MeltLength2=48, MeltLength3=66, RawLength=1200, RawMost=1500, GoreFull=24, PetLength=30;
    int32 SawForm=0, SawCut=0, SawTo=0, Melt=0, MeltFrom=0, Raw=0, Gore=0, SawFed=0, SawDo=0, Grind=0, PetOut=0, PetWait=0, PetFace=1, Rip=0;
    bool bRush=false;
    TArray<FSpireShow> Shows;
    /** Mythical and titan weapons have drawn effects of their own. */
    bool Showpiece() const;
    void Show(int32 Row,FVector2f At,int32 Way,int32 Time,float Scale,float Angle=0,bool bAlong=false);
    FVector2f HookTo, PetAt, PetWas;
    TArray<FSpireStain> SawStains;
    TArray<FSpireTear> Tears;
    TArray<FSpireStroke> Strokes;
    float SwingReach=90;
    void Tear(FVector2f From,FVector2f To,float Wide,uint32 Tone); void FlairCut(bool bLast); void FlairHit(const FSpireEnemy& E); void FlairKill(const FSpireEnemy& E); void FlairDash(); void StepFlair();
    int32 GoreLevel() const { return FMath::Min(3,Gore/6); }
    void TemperSaw(FSpireHeroInfo& Me,bool bLast); int32 BearSaw(int32 Damage) const; void SawLanded(FSpireEnemy& E,int32 Damage); void SawFell(const FSpireEnemy& E);
    void SawBleed(FVector2f At,float Dir,float Power,uint32 Tone); bool SawSkill(); void SawWave(bool bLast); void SawUltimate(); void SawFrame(); void SawInto(int32 Form); void SawBack(); bool StepSawCut(); void StepSaw(); void ResetSaw(bool bRun);
    void Plant(int32 Kind,FVector2f At,int32 Way,int32 Time);
    int32 Around(FVector2f At,float Wide,float Tall,int32 Damage,float Power,int32 Stun=0);
    void TemperNine(FSpireHeroInfo& Me,bool bLast);
    int32 BearNine(int32 Damage);
    void NineLanded(FSpireEnemy& E,int32 Damage); void NineFell(const FSpireEnemy& E);
    int32 RaiseDead(int32 Most);
    bool NineSkill(); void NineUltimate(int32 Blow); void NineFrame(); void StepNine(); void StepPlants(); void ResetNine(bool bRun);
    // The fashionista: ticks left to aim, rounds in the pistol, style and what earned it last.
    static constexpr int32 FocusLength=120, RoundsFull=6, StyleFull=5, MarkLength=360, FlockLength=50;
    int32 Focus=0, Rounds=RoundsFull, Style=0, LastMove=-1, Repeats=0, StyleTime=0;
    TArray<FSpireFlock> Flocks;
    uint32 MarkTone(bool bBack) const;
    uint32 FlockTone() const;
    bool bPatching=false;
    TArray<FSpireProp> Props, Drops;
    TArray<FSpireTrail> Trails;
    TArray<FVector2f> Scarf, ScarfOld;
    FSpireFx Fx;
    float X=110,Y=442,V=0,Push=0,Energy=100,Gate=0,Cam=0,Clock=0;
    int HP=100,Face=1,Loot=0,Jumps=2,Grace=6,Roll=0,Guard=0,Safe=0;
    int Bolt=0,Nova=0,Combo=0,Chain=0,Cool=0,Swing=0,Freeze=0,JumpBuffer=0,Strike=0;
    int Dash=0,Hurting=0,Throwing=0,SwingMax=1,Ticks=0,Slow=0,RunTicks=0;
    bool bDive=false,bGround=true;
    float Vx=0,Walk=0,OldX=110,OldY=442,OldCam=0,Shake=0,Punch=0,Drain=1,DashFrom=0;
    FVector2f ShakeAt=FVector2f(0,0);
    // Storeys: -1 rooftops, 0 hall, 1 caves.
    static constexpr float Floor0=442, Storey=520, Headroom=188, SeenStep=96;
    static float FloorOf(int32 Tier);
    static constexpr int32 LeapCrouch=18, LeapLength=46, SlitWarn=36, SlitOpen=90, SlitOut=54, SlitSlash=36;
    static int32 TierAt(float AtY);
    TArray<FSpireShaft> Shafts;
    TArray<FSpireLift> Lifts;
    // The chain being climbed, by its X, or 0; Letting go keeps the hands off it for a moment.
    float OnChain=0;
    /** On a chain: 1 climbing up, -1 climbing down, 0 hanging still; Slip counts how long down has been held. */
    int32 Grip=0, Slip=0;
    static constexpr int32 SlideAfter=20;
    int32 LetGo=0;
    static constexpr float ChainInset=22;
    /** The chain within reach of a point, or 0. */
    float ChainAt(float AtX,float AtY,float Reach) const;
    bool Climb(int32 Dir,bool bUp,bool bDown);
    /** A trip: the door shuts, the cage is there, the door opens. */
    static constexpr int32 LiftShut=12, LiftMove=9, LiftOpen=16;
    /** The lift within reach of the hero, or -1. It comes by itself when it is on the other floor. */
    int32 LiftHere() const;
    /** What stands in one stretch of a storey: tall, small, small and broken, hanging, for the deep. */
    bool SceneryAt(int32 Slot,int32 Tier,float& At,int32& Piece) const;
    void StepScenery();
    // The rules of the late places.
    TArray<FSpireFixture> Fixtures;
    static constexpr float StretchLong=820;
    TArray<float> Stretches; // Where a floor keeps room for them.
    int32 Crust=0, Still=0, RideOn=-1;
    bool bInky=false;
    void BuildFixtures();
    void StepFixtures();
    void LandOnFixtures(float Old);
    bool Standable(const FSpireFixture& F) const;
    bool SetUp(const FSpireFixture& F) const;
    int32 HeatAt(const FSpireFixture& F) const;
    bool Hot(const FSpireFixture& F) const;
    float InkHigh() const;
    /** True while the ink hides the hero from anyone who has not seen them yet. */
    bool Inked() const;
    /** A crust of salt takes part of a blow. */
    bool Crusted();

    TArray<int32> Broken;
    int32 RunSeed=0;
    void RideLift(int32 Index);
    /** True while the hero is inside a lift on its way. */
    bool StepLifts(int32 Dir,bool bUp,bool bDown);
    TArray<FSpireBlock> Blocks;
    TArray<FSpireChest> Chests;
    TArray<FSpireAlly> Allies;
    /** Map squares walked, per storey. */
    TArray<uint8> Seen[3];
    // The road: sealed fights, doors into side rooms, and what stands along the way.
    TArray<FSpireFight> Fights;
    TArray<FSpireDoor> Doors;
    TArray<FSpireVent> Vents;
    TArray<FSpirePool> Pools;
    // Damaging pools, the stones across the wide ones, and the widest gap left between two footholds.
    static constexpr float StoneGap=112;
    TArray<FSpireMire> Swamps;
    // Arenas of the late places: what is about to hurt, and ticks the floor keeps turning.
    TArray<FSpireOmen> Omens; int32 Carousel=0, CarouselWay=1;
    bool IsLate(const FSpireEnemy& E) const; void Arena(const FSpireEnemy& E,float& L,float& R) const;
    void AddOmen(int32 Kind,float A,float B,int32 Wait,int32 Life,int32 Damage,bool bFalse=false); void StepOmens();
    void LateDominoes(const FSpireEnemy& E,int32 Many); void LateFlood(const FSpireEnemy& E); void LateCurtains(const FSpireEnemy& E,int32 Many,int32 Kind); void LatePages(const FSpireEnemy& E); void LateCarousel(const FSpireEnemy& E); void LateFloorLight(const FSpireEnemy& E);
    bool BarsLate(const FSpireEnemy& E,const FSpireMove& M) const; void TurnLate(FSpireEnemy& E); void BeginLate(FSpireEnemy& E,const FSpireMove& M); bool LandLate(FSpireEnemy& E,const FSpireMove& M,int32 Hit01);
    void StepLateRules(FSpireEnemy& E); bool StepLateKeeper(FSpireEnemy& E,float DX,float DY); bool StepWild(FSpireEnemy& E,float DX,float DY); void LateSpawn(FSpireEnemy& E) const; bool Rooted(const FSpireEnemy& E) const;
    TArray<FSpirePost> Stones;
    int32 Mired=0, SplashTick=-999, SplashKind=0; FVector2f SplashAt;
    bool Mires() const; const FSpireMire* MireAt(float At,float Margin) const; bool MireFits(float A,float B,bool bWide) const;
    void BuildMires(); void ClearMires(); void StepMires(); void Splash(FVector2f At,int32 Kind,int32 Many);
    TArray<FSpireFork> Forks;
    /** Which storeys this map has: 1 the upper one, 2 the lower one. */
    int32 Layers=3, LayersWas=0;
    /** Where the merchant and the fountain stand, or 0. Greet runs while the merchant moves. */
    float Stall=0, Fountain=0;
    int32 Greet=0, Sold=0, Fading=0;
    bool bDrunk=false;
    /** The room the player is in, for the camera; the whole road most of the time. */
    float RoomA=0, RoomB=0;
    static constexpr int32 VentLoop=210, VentWarn=100, VentBlow=150;
    int32 VentAt(const FSpireVent& W) const { return (Ticks+W.Phase)%VentLoop; }
    /** How far foes notice the player: the whole arena once its gates are shut. */
    float Sight(float Usual) const { return Fighting()?1400.f:Inked()?Usual*.2f:Usual; }
    const FSpireFight* Fighting() const { for(const FSpireFight& F:Fights) if(F.State==1) return &F; return nullptr; }
    /** What the use button would do here: 0 nothing, 1 merchant, 2 fountain, 3 and up a door. */
    int32 Usable() const;
    void Reward(bool bElite);
    // What chests spill, what is carried and what is still working.
    TArray<FSpireFind> Finds, NewFinds;
    TArray<FSpireFuse> Fuses;
    TArray<FSpireFlare> Flares;
    TArray<int32> Belt;
    static constexpr int32 BuffLength=1500;
    int32 BeltMost() const { return Perk(SpirePerk::BigPockets)?5:3; }
    int32 Buff[SpireItem::Buffs]={};
    uint32 Curios=0;
    bool Has(int32 Item) const { return (Curios>>(Item-SpireItem::Curio0))&1u; }
    bool bUmbrella=false, bScratched=false;
    int32 Cheer=0, SupperWait=0, EggWait=0;
    void Spill(FVector2f At,int32 Num,bool bRich);
    int32 RollItem(bool bRich) const;
    bool PickUp(int32 Item);
    void StepLoot();
    void Lob(int32 Bomb);
    /** The next bomb from the belt, or the call that sets off a duck already out. */
    void ThrowBomb();
    void Boom(FVector2f At,int32 Kind,float Size);
    bool StepFuse(int32 Index);
    void PickTrail(int32 Index);
    void Burst(const FSpireProp& P);
    /** The noisy chicken foes would rather hit, or null. */
    const FSpireFuse* Decoy(float AtX,float AtY) const;
    // Coming back to the start of the floor, and the walk out through its gate.
    FSpireStage Stage;
    void KeepStage();
    /** A run is held between visits as plain numbers; the third is the gold it has banked so far. */
    void HoldStage(); bool ReadHeld(FSpireStage& S) const; void Resume();
    bool Holding() const { return Profile->Held.Num()>78&&Profile->Held[0]==1; }
    int32 HeldFloor() const { return Holding()?Profile->Held[3]:0; }
    void Continue();
    void UpdateFallen();
    static FVector2f FallenRow(int32 I) { return FVector2f(480,268.f+I*66); }
    // Between floors: into the gate, up or down a stair, and out on the other side. Each counts down in ticks.
    static constexpr int32 EnterLength=50, LeaveLength=EnterLength+22, StairLength=118, EmergeLength=54;
    int32 Stair=0, Emerge=0, Loading=0, Opened=0, Entered=0, Title=0;
    /** How much of what the next picture needs has arrived; the display keeps it up to date. */
    mutable float Loaded=1;
    bool Passing();
    void HurryAlong();
    void ToHub();
    /** 1 up, -1 down, 0 straight from gate to gate. */
    int32 StairWay() const;
    int32 Leaving=0;
    float RoomLow() const { return RoomA+18; }
    float RoomHigh() const { return RoomA>0?RoomB:Gate; }
    float CamGoal(float At) const;
    const FSpireShaft* ShaftAt(float AtX,int32 Tier,float Margin) const;
    bool InRock(float AtX,float AtY) const;
    float CamY=0,OldCamY=0;
    FVector2f WellAt=FVector2f(0,0);
    int Well=0,Storm=0,Charge=0,Casting=0;
    // Tamsin's shot winding up and the health her debts have cost; Bastian's guard recovering and whose move he borrows.
    static constexpr int AimLength=18, QuiltLength=720;
    int Aim=0, Toll=0, Quilt=0, Patch=0;
    void TuckIn(float Ahead);
    void Bang();
    bool Settle();
    const TCHAR* SkillName() const;
    // Cinematic moments: ticks left of an ultimate and of the Warden's entrance.
    static constexpr int UltLength=78, IntroLength=150;
    int Ulting=0,Intro=0;
    bool bMet=false;
    /** A guardian whose fight has begun, and the player is not off in a side room: its health and its music are due. */
    bool Facing(const FSpireEnemy& E) const { return E.Kind==3&&E.bSeen&&bMet&&RoomA<=0; }
    int Ending=0;
    // Floors go on until the player falls; Kept is the part of Loot already in the bank.
    int Depth=1, Kept=0, Arrive=0;
    static constexpr int ArriveLength=70;
    static int UpgradeCost(int Level) { return 60+40*Level; }
    void NextFloor();
    /** Where along the road each place lies; old and new take turns. */
    static int32 RealmAt(int32 Stop) { const int32 Road[]={SpireRealm::Halls,SpireRealm::Station,SpireRealm::Nursery,SpireRealm::Hush,SpireRealm::Hills,SpireRealm::Orchard,SpireRealm::Laundry};
        const int32 At=((Stop%SpireRealm::Stops)+SpireRealm::Stops)%SpireRealm::Stops; return At<7?Road[At]:At; }
    int32 Realm() const { return Phase==ESpirePhase::Hub?Title:RealmAt(Depth-1+Start); }
    int32 Start=0;
    /** Places with painted scenery outdoors, rather than halls. */
    bool Painted() const { return Realm()!=SpireRealm::Halls; }
    /** Painted the usual way: all but the Halls, and the hills, which have a sheet of their own. */
    bool Scened() const { return Realm()==SpireRealm::Nursery||Realm()>=SpireRealm::Station; }
    /** One storey under an open sky: the hills and everywhere found since. */
    bool bOpen=false;
    // Station.
    static constexpr int32 PastLength=180, LateLength=180, TrainWarn=80;
    TArray<FSpirePast> Past;
    int32 PastAt=0, Train=0, TrainWay=1;
    float TrainX=0;
    bool bOnEcho=false;
    FVector2f EchoWas=FVector2f(0,0);
    int32 EchoDamage=0, Leap=0;
    float EchoReach=0;
    const FSpirePast* Echo() const { return Past.Num()>=PastLength?&Past[PastAt]:nullptr; }
    TArray<FSpireLate> Lates;
    // Hush.
    static constexpr int32 CrystalLife=240, CrystalRise=8;
    static constexpr float CrystalHalf=44;
    TArray<FSpireCrystal> Crystals;
    TArray<FSpireShot> Splinters;
    float CrystalTop(const FSpireCrystal& C) const { return C.Base-C.Tall*FMath::Min(1.f,float(C.Time)/CrystalRise); }
    // Orchard.
    static constexpr float FruitPull=235;
    static constexpr int32 FruitLife=240, FruitGrow=300;
    TArray<FSpireFruit> Fruits;
    bool bFloating=false;
    // Laundry: whose shadow the player wears, by enemy kind plus one.
    int32 Shade=0;
    TArray<FVector> Lines;
    TArray<FSpirePost> Posts;
    // Moves everyone has: skipping off the floor in a roll, and kicking off walls.
    float Rush=0;
    int32 Skips=0, WallTime=0, WallSide=0, BestSkip=0;
    /** Madam Proxy's floor is one long hillside under an open sky. */
    bool bHills=false;
    TArray<FSpireFolk> Folk;
    TArray<FSpireSeal> Seals;
    static constexpr int DownLength=150, RiseLength=77, SpellLength=68, SealFall=49, SealLength=79;
    int32 Bound() const { int32 N=0; for(const FSpireFolk& F:Folk) N+=F.State==0; return N; }
    TArray<FSpireEnemy> Arrivals;
    bool bShop=false;
    /** The gallery shows a hero's story, or how they fight. */
    bool bMoves=false;
    // The two large buttons under the skins; the hero page has its start button in the same size.
    static inline const FVector2f BackAt{318,466}, PlayAt{642,466}, MenuHalf{142,28};
    // The build: how often each blessing has been taken, and in which order.
    uint8 Boons[SpireBoon::Count]={};
    TArray<int32> Order;
    TArray<FSpireHaunt> Haunts;
    int32 StaticTime=0, MatchWait=0, SweetWait=0, BlastWait=0, ZapWait=0, DodgeWait=0, SkipTime=0, SkipBonus=0, Judged=0, HitCount=0, ArmourWait=0;
    /** Ticks for which foes move at a third of their speed. */
    int32 Lull=0;
    int32 Whetted=0, TonicLeft=0, Keys=0, Dice=1, Won=0;
    float Dripped=0;
    bool bDouble=false, bEncored=false, bLastBlow=false;
    float Boon(int32 Id) const { return Boons[Id]?BoonAt(Id,Boons[Id],false):0.f; }
    float BoonAt(int32 Id,int32 Level,bool bSecond) const;
    float BoonScale() const;
    FString BoonText(int32 Id,int32 Level) const;
    int32 FamilyLevel(int32 Family) const;
    TArray<int32> WorksWith(int32 Id) const;
    FVector2f SunAt() const;
    // The three cards: what is on them, what each would lead to, how long they have been up and which was taken.
    TArray<int32> Cards, CardOpens;
    int32 CardLeast=0, Taken=-1;
    float Shown=0, Taking=0;
    int32 SkipGold() const { return 30+10*Depth; }
    static FVector2f CardAt(int32 Slot) { return FVector2f(196.f+Slot*284,256); }
    // Weapons from the shop. Kind counts 0 light, 1 heavy, 2 special; a look is 0 for the usual one, 1 to 5 for the tiers.
    int32 ArmOf(int32 Who) const { return Who==SpireHero::Fashion||Who>=SpireHero::Late?-1:(Profile->Arms[Who]>>18&3)-1; }
    int32 ArmLookOf(int32 Who,int32 Kind) const { return FMath::Min(Profile->Arms[Who]>>(20+3*Kind)&7,SpireTierCount); }
    bool OwnsArm(int32 Who,int32 Kind) const { return Profile->Arms[Who]>>Kind&1; }
    bool OwnsArmLook(int32 Who,int32 Kind,int32 Tier) const { return !Tier||(Profile->Arms[Who]>>(2+5*Kind+Tier)&1); }
    /** The shop's third page: three weapons, then six looks for the lit one. Refusal says why nothing was bought. */
    int32 ArmPick=0, ArmLook=0, ArmRefused=0;
    static FVector2f ArmAt(int32 I) { return I<3?FVector2f(395.f+I*218,164):FVector2f(343.f+(I-3)*107,326); }
    static FVector2f ArmHalf(int32 I) { return I<3?FVector2f(105,78):FVector2f(51,74); }
    void ShowArm(int32 I);
    void PickArm(int32 I);
    /** True from a swing's first frame until its blows have landed. */
    bool bArmed=false;
    void TemperArm(FSpireHeroInfo& Me);
    int32 ArmMight(int32 Bonus) const;
    void ArmLanded(FSpireEnemy& E,int32 Damage);
    // Perks: the two of this run as bits, and what is left of them. Chapters counts guardians beaten, CoatFloor the first merchant's floor.
    int32 PerkMask=0, Chapters=0, CoatFloor=0, Beats=0;
    bool bLunch=false, bSpareRoll=true, bKeyUsed=false, bSlept=false, bBeat=false, bBombing=false, bSock=false;
    bool Perk(int32 Id) const { return PerkMask>>Id&1; }
    int32 PerkHealth(int32 Whole) const;
    float PerkMight(FSpireEnemy& E);
    int32 PerkPrice(int32 Price);
    int32 PerkPotion(int32 Amount) const { return Perk(SpirePerk::PackedLunch)?Amount*9/10:Amount; }
    int32 PerkChest(int32 Amount) const { return Perk(SpirePerk::SpareKey)?FMath::RoundToInt(Amount*.85f):Amount; }
    int32 PerkFoeGold(int32 Amount) const { return Perk(SpirePerk::WindowShopper)?FMath::RoundToInt(Amount*.92f):Amount; }
    int32 PerkWait(int32 Wait,bool bUltimate) const { return Perk(SpirePerk::ColdCoffee)?Wait*(bUltimate?82:110)/100:Wait; }
    /** Ticks in which the next swing still belongs to the combo. */
    int32 PerkChain(int32 Window) const { return Perk(SpirePerk::Metronome)?Window*85/100:Window; }
    float PerkSlam() const { return Perk(SpirePerk::HeavyBoots)?1.35f:1.f; }
    float PerkStride() const { return Perk(SpirePerk::HeavyBoots)?.92f:1.f; }
    int32 PerkPool(int32 Damage) const { return Perk(SpirePerk::Umbrella)?(Damage+1)/2:Damage; }
    int32 PerkVent(int32 Damage) const { return Perk(SpirePerk::Umbrella)?FMath::RoundToInt(Damage*1.2f):Damage; }
    int32 PerkBear(int32 Damage) const { return Perk(SpirePerk::LooseLaces)?FMath::RoundToInt(Damage*1.08f):Damage; }
    bool PerkRoll() const { return Perk(SpirePerk::LooseLaces)&&bSpareRoll; }
    /** Opens a locked door without a key, once a floor. */
    bool PerkKey();
    bool PerkKeyLeft() const { return Perk(SpirePerk::SpareKey)&&!bKeyUsed; }
    int32 Swaps() const { return Dice+(bSock?1:0); }
    // The page where they are picked: what is picked, the lit cell (the last is the start button) and the one being read about.
    bool bPerks=false;
    int32 PerkDraft[SpirePerk::Most]={-1,-1}, PerkLine=0, PerkSeen=0;
    static inline const FVector2f PerkGo{763,470}, PerkGoHalf{150,28};
    static FVector2f PerkAt(int32 I);
    static FKey PerkKeyOf(int32 I);
    int32 PerksPicked() const;
    void AskPerks();
    static constexpr float CardW=264, CardH=348;
    void Offer(int32 Least);
    TArray<FSpireWare> Wares;
    static FVector2f WareAt(int32 Slot) { return Slot<3?FVector2f(222.f+Slot*172,214):FVector2f(178.f+(Slot-3)*156,428); }
    static constexpr float WareW=160, WareH=236, GoodW=148, GoodH=96;
    int32 Refused=0;
    FSpireOptions Options;
    void SetVolume(float Music,float Effects) { if(Mixer) Mixer->Volume(Music,Effects); }
    int32 Hero() const { return FMath::Clamp(Profile->Hero,0,int32(SpireHero::Count)-1); }
    int32 WornSkin(int32 Who) const { return FMath::Min(Profile->Looks[Who]>>8&15,SpireLooks(Who)); }
    bool OwnsSkin(int32 Who,int32 Tier) const { return Profile->Looks[Who]>>Tier&1; }
    void StartRun();
    int32 MaxHealth() const;
    void Step();
    void Hit(FSpireEnemy& Enemy,int Damage,bool Pierce=false,float Power=1);
    void Hurt(int Damage,FSpireEnemy* Enemy);
    bool Locked() const;
    void Save();
    int Held() const;
    /** Prop the player would pick up right now, or -1. */
    int Reachable() const;
    void Pose(ESpireClip& Clip,float& Alpha) const;
    /** Keyboard and touch together. */
    bool KeyDown(const FKey& Key) const;
    bool KeyPressed(const FKey& Key) const;
    TArray<FSpireButton> TouchButtons(float Extra) const;
    TArray<FSpireButton> FightButtons(float Extra) const;
    FVector2f StickHome(float Extra) const;
    /** True once the player has touched the screen. */
    bool bTouch=false, bStick=false, bLow=false, bHigh=false;
    // The last input came from a controller; Hover is the menu choice under the mouse, Pick the shop's under the controller.
    bool bPad=false;
    FKey Hover, HoverWas;
    int32 Pick=0;
    /** The item shop has two pages: skins, then bomb looks. */
    int32 ShopPage=0;
    static FKey TrailKey(int32 I) { const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine}; return Keys[I]; }
    static FVector2f TrailAt(int32 I) { return FVector2f(152.f+I%5*164,I<5?196.f:350.f); }
    static FVector2f ShopTab(int32 I) { return FVector2f(478.f+I*124,44); }
    enum { ShopSkins, ShopBombs, ShopArms, ShopPages };
    static FKey ShopKey(int32 I) { const FKey Keys[]={EKeys::H,EKeys::G,EKeys::F}; return Keys[I]; }
    int32 ShopMany() const { return ShopPage==ShopArms?(Hero()==SpireHero::Fashion||Hero()>=SpireHero::Late?1:9):ShopPage?SpireTrailCount:SpireLooks(Hero()); }
    /** The pause screen: which page is open and which line is lit. */
    enum { PauseMain, PauseHelp, PauseLeave };
    enum { DoResume, DoHelp, DoSettings, DoLeave, PauseRows };
    /** The screens between runs. The item shop lies over whichever opened it. */
    enum { FrontPage, SelectPage, GalleryPage, StylePage };
    // The wardrobe: open category, what is being tried on, and how long to say that it was kept.
    int32 Rack=0, Saved=0, Draft[14]={};
    static inline const FVector2f WearRandom{92,480}, WearSave{256,480}, StyleAt{858,268}, StyleHalf{70,22};
    /** Part 0 is a category, 1 a piece, 2 a colour. */
    static FKey WearKey(int32 Part,int32 I);
    FVector2f WearAt(int32 Part,int32 I) const;
    int32 WearMany(int32 Part) const;
    void OpenWardrobe();
    void UpdateWardrobe();
    /** What to stack, back to front, or nothing for the usual look. */
    FString WearSpec() const;
    uint32 BladeMark(bool bBack) const;
    uint32 ClothTone() const;
    enum { ToPlay, ToGallery, ToShop, ToSettings, ToResume, FrontRows };
    int32 Screen=FrontPage, Look=0;
    // A run to go on with takes the first place; the others move down and closer together.
    FVector2f FrontRow(int32 Row) const { return Holding()?FVector2f(184,248.f+(Row==ToResume?0:Row+1)*60):FVector2f(184,252.f+Row*66); }
    static inline const FVector2f BackTop{98,44}, BackHalf{70,25};
    /** Settings: the open tab or -1, the lit row, the row being dragged, and whether a reset waits for a yes. */
    int32 SetTab=-1, SetLine=0, Drag=-1, Asking=0;
    float Set[SpireSetting::Count];
    /** Settings this device has no use for, one bit each. */
    uint32 Missing=1u<<SpireSetting::Quality|1u<<SpireSetting::Full;
    enum { RestoreControls=100, RestoreAll };
    TArray<int32> SetRows(int32 Tab) const;
    static FVector2f SetTabAt(int32 I) { return FVector2f(126,120.f+I*66); }
    static FVector2f SetRowAt(int32 I) { return FVector2f(462,116.f+I*56); }
    static constexpr float TrackFrom=462, TrackWide=136;
    void Choose(int32 Id,float Value,bool bKeep=true);
    /** Where the finger or mouse is, in picture units. */
    FVector2f Pointer=FVector2f(-1,-1);
    bool bPointer=false, bPointerWas=false;
    int32 Page=PauseMain, Line=0;
    static FVector2f PauseRow(int32 Row) { return FVector2f(480,220.f+Row*62); }
    FVector2f MouseWas=FVector2f(-1,-1);
    FVector2f StickAt=FVector2f(0,0), StickTo=FVector2f(0,0);
    /** How far we are between two simulation steps, for smooth motion above 60 fps. */
    float Between() const { return Phase==ESpirePhase::Run?FMath::Clamp(Clock*60,0.f,1.f):1.f; }
private:
    bool Usable(int32 Id) const;
    TArray<int32> Deal(int32 Num,int32 Least) const;
    void DealCards(int32 Least);
    void Take(int32 Id);
    void ResetBuild();
    void UpdateChoice(float DeltaSeconds);
    void UpdatePerks();
    void PickPerk(int32 Id);
    void StartPerks();
    void PerkFirst();
    void PerkFloor();
    void StepPerks();
    void UpdatePointer();
    void UpdateSettings();
    void UpdateHub(float DeltaSeconds);
    void Nudge(int32 Id,int32 By);
    float ShakeWas=0;
    void Heal(int32 Amount);
    int32 RollCost() const;
    int32 GuardCost() const;
    int32 Empower(FSpireEnemy& E,int32 Damage,bool& bCrit);
    void Zap(FSpireEnemy& E,float Amount,uint32 Tone);
    void Blast(FVector2f At,float Reach,float Amount,uint32 Tone,const FSpireEnemy* Not=nullptr);
    void Arc(FVector2f From,int32 Num,float Amount,const FSpireEnemy* Not);
    void Bleeds(FSpireEnemy& E,int32 Num);
    void Burns(FSpireEnemy& E,int32 Seconds);
    void Poisons(FSpireEnemy& E,int32 Num);
    void Chills(FSpireEnemy& E,int32 Num);
    void Freezes(FSpireEnemy& E);
    void BoonHit(FSpireEnemy& E,bool bCrit);
    void BoonFell(FSpireEnemy& E);
    void BoonRoll();
    void BoonParry(FSpireEnemy* E);
    bool BoonHurt(FSpireEnemy* E);
    void BoonSkill();
    void Dodged();
    bool Encore();
    void StepBoons();
    void Grab();
    void BuildLevel();
    /** The storeys around one rockfall, starting at From; returns where the road goes on. */
    float BuildFork(float From,int32 Which);
    void Scatter(float A,float B,int32 Tier);
    void Dress(float At,bool bShelf);
    void Fill(FSpireFight& F);
    void Toughen(FSpireEnemy& E) const;
    /** Floors climbed as far as strength goes: past the seventh each one counts for less, or the last would kill at a touch. */
    float Steep() const { return FMath::Min(Depth,7)-1+FMath::Max(0,Depth-7)*.4f; }
    int32 Bite() const { return FMath::Min(Depth,8); }
    void Raise(int32 Special,float At,float Ledge,float Left,float Right);
    void StepRooms();
    void StepFight(FSpireFight& F);
    bool Use();
    void Stock();
    void UpdateTrade(float DeltaSeconds);
    void Buy(int32 Slot);
    bool StepSpecial(FSpireEnemy& E,float DX,float DY);
    void EliteFell(FSpireEnemy& E);
    /** Cuts the thread of anyone bound within reach of a swing. */
    void CutThreads(float From,float To);
    /** Her turn: true while she is busy with something only she does. */
    bool StepProxy(FSpireEnemy& E,float DX);
    void StepContracts();
    /** What the place itself does, before and after everyone moves. */
    void StepRealm();
    /** Moves the player with whatever they stand on or float in. */
    void CarryPlayer();
    /** Lands the player on echoes, crystals and washing lines. */
    void LandOnRealm(float Old,float& Fall);
    /** Something loud happened: Kind 0 a slam, 1 a finishing blow. */
    void Loud(int32 Kind);
    void RaiseCrystal(float At,float Base,float Tall,bool bFoe);
    /** A swing, dash or shot passing through scenery that answers to it. */
    bool Sweep(FVector2f At,float HalfX,float HalfY,int32 Way);
    void Smash(FSpireCrystal& C,int32 Way,bool bFoe);
    void CutFruit(FSpireFruit& F);
    void CutShadow(FSpireEnemy& E);
    bool WearShadow();
    void AddLate(FVector2f At,float Reach,int32 Damage,int32 Wait,bool bFriendly);
    /** The fighters of the newer places; true when it has moved this one. */
    bool StepNative(FSpireEnemy& E,float DX,float DY);
    void Blow(FSpireEnemy& E,float AtX,float Reach,int32 Damage,bool bBig);
    void PatchMove();
    void Spawn(int32 Kind,float At,float Ledge,int32 Tier,float Half);
    void Span(int32 Tier,float At,float& Left,float& Right) const;
    void Collide();
    void StepLevel();
    void StepPowers();
    void Skill();
    void Ultimate();
    void Unleash();
    /** Holds the fight still for an ultimate or the Warden's entrance; true while it lasts. */
    bool Cinematic();
    void Landed(FSpireEnemy& E,int32 Damage);
    void RaiseGhost(FVector2f At);
    void Paint(float Dir,float Lead);
    void Bolted(FVector2f From,FVector2f To);
    int32 Nearest(float FromX,float FromY,float Range,int32 Skip,bool bFoesOnly) const;
    void PickSkin(int32 Tier);
    bool RunExploit();
    void Breach(FSpireEnemy& E);
    void StepRoot();
    void PocketShot(); void FinalCut(); void StepFashion(); void Styled(int32 Move);
    void Spend(FSpireEnemy& E,bool bAlone);
    bool bGunshot=false;
    bool bEcho=false;
    void StepProps();
    void StepScarf();
    void StepEffects();
    void Label(float LX,float LY,const FString& Message,uint32 Color,float Scale=1.5f);
    float FloorUnder(float PX,float PY) const;
    /** How long the player has been standing off the floor, where a swing from below cannot reach. */
    int32 Perched=0;
    void StepPerched();
    bool StepLeap(FSpireEnemy& E,float DX,float DY,bool bMayRise);
    void AnswerPerch(FSpireEnemy& E);
    bool Ledge(float PX,float PY,float& Left,float& Right) const;
    void KeepInFight(float At,float& Left,float& Right) const;
    void UpdateTouch();
    TArray<FKey> TouchNow, TouchBefore;
    static constexpr int32 PadButtons=17;
    FKey PadHeld[PadButtons];
    bool PadWas[PadButtons]={};
    void UpdatePad();
    void UpdateMouse();
    void UpdatePause();
    void Leave();
    const FSpireButton* ButtonAt(const TArray<FSpireButton>& Buttons,FVector2f At) const;
    FSpireFinger Fingers[8];
    void StartSound();
    void UpdateMusic();
    float Heat=0;
    /** Plays a sound at a place in the level, with a little pitch variation. */
    void Sfx(ESpireSound Sound,float AtX,float Volume=1,float Pitch=1);
    UPROPERTY() TObjectPtr<USoundWaveProcedural> Stream;
    UPROPERTY() TObjectPtr<UAudioComponent> Speaker;
    TSharedPtr<FSpireMixer,ESPMode::ThreadSafe> Mixer;
    bool bMuted=false;
};

UCLASS()
class ASpireHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
private:
    UPROPERTY() TObjectPtr<UTexture2D> PixelTexture;
    UPROPERTY() TObjectPtr<UTexture2D> SoftTexture;
    UPROPERTY() TObjectPtr<UTexture2D> SoftAddTexture;
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> SheetTextures;
    const FTexture* SheetResources[FSpireArt::SheetCount]={};
    /** Loads a painted sheet the first time something needs it. */
    void Want(int32 Sheet);
    /** The slot a weapon picture is in, or -1 while it is on its way. The one not looked at for longest makes room. */
    int32 WantArm(const FString& Name);
    FString ArmNamed[FSpireArt::ArmSlots];
    int32 ArmSeen[FSpireArt::ArmSlots]={}, ArmTurn=0, ArmIcons=-1;
    void DressArm(const ASpireController& A);
    void DrawArmIcon(FSpirePainter& P,int32 Kind,int32 ArmLook,FVector2f At,float Size,float Alpha=1);
    void DrawArms(FSpirePainter& P,const ASpireController& A,float Time);
    bool Fetch(int32 Sheet,const FString& Name);
    /** Frees sheets nobody asked for in a while. */
    void Forget();
    int32 SheetSeen[FSpireArt::SheetCount]={}, SheetRead=-1;
    /** Hangs the big picture of one look in the gallery. */
    void Hang(int32 Who,int32 Look,float Time);
    int32 CardAsked=-1, CardNext=-1;
    float CardSince=0;
    FString CardFile;
    void DrawFace(FSpirePainter& P,int32 Who,int32 Look,FVector2f At,FVector2f Size,float Scale,FLinearColor Color);
    FSpireArt Art;
    // Feedback that belongs to the picture alone: button presses, screens swapping, the camera behind the menus.
    float Press[10]={}, Burst[10]={}, HubCam=4000, HubTime=0, Rate=60, Swap=0, TabSlide=0;
    bool Cooling[10]={};
    int32 LastPage=-1;
    void DrawKit(FSpirePainter& P,int32 Piece,float X,float Y,float W,float H,uint32 Tint=0xffffff,float Alpha=1);
    void DrawSign(FSpirePainter& P,int32 Group,int32 Index,FVector2f At,float Size,uint32 Tint=0xffffff,float Alpha=1);
    void DrawClassTabs(FSpirePainter& P,const ASpireController& A);
    void DrawRoster(FSpirePainter& P,const ASpireController& A,float Y,float Time);
    void DrawPower(FSpirePainter& P,int32 Who,bool bUltimate,FVector2f At,float Size,uint32 Tint,float Alpha=1);
    void DrawBack(FSpirePainter& P,const ASpireController& A,const TCHAR* Title,bool bLit);
    float DrawWrapped(FSpirePainter& P,const FString& Words,float X,float Y,float Wide,float Scale,uint32 Tone,float Gap);
    void DrawFrontPage(FSpirePainter& P,const ASpireController& A,float Time);
    const FSpireFrame& Risen(const FSpireAlly& G,ESpireClip Do,float Alpha) const;
    void DrawRisen(FSpirePainter& P,const ASpireController& A,const FSpireAlly& G,FVector2f At,float Time);
    static float HoistUp(const FSpireEnemy& E);
    void DrawGuest(FSpirePainter& P,const ASpireController& A,FVector2f At,float Alpha,float Time); void DrawGuestThings(FSpirePainter& P,const ASpireController& A,FVector2f At,float Time);
    void DrawHalted(FSpirePainter& P,const ASpireController& A,const FSpireEnemy& E,const FSpireFrame& F,FVector2f At,float Size,float Time);
    void DrawGuestPlant(FSpirePainter& P,const ASpireController& A,const FSpirePlant& S,FVector2f At,float Time);
    void DrawGuestStatus(FSpirePainter& P,const ASpireController& A,float Time);
    bool DrawGuestPower(FSpirePainter& P,int32 Who,bool bUltimate,FVector2f At,float S,uint32 Tint,float Alpha);
    void DrawMires(FSpirePainter& P,const ASpireController& A,float Cam,float Time); void DrawStones(FSpirePainter& P,const ASpireController& A,float Cam,float Time);
    void DrawPlants(FSpirePainter& P,const ASpireController& A,float Time);
    void DrawFlair(FSpirePainter& P,const ASpireController& A,float Time);
    void DrawChainLoop(FSpirePainter& P,FVector2f At,float Wide,float Tall,float Turn,int32 Teeth,uint32 Tone,float Alpha);
    void DrawSaw(FSpirePainter& P,const ASpireController& A,FVector2f At,const FSpireFrame& F,float Time); bool DrawSawIcon(FSpirePainter& P,const ASpireController& A,int32 Index,FVector2f At,float S,bool bDim,float Alpha); void SawBars(FSpirePainter& P,const ASpireController& A,float In); void DrawSawFront(FSpirePainter& P,const ASpireController& A,float Time); void DrawSawStatus(FSpirePainter& P,const ASpireController& A,float Time);
    bool DrawSawPower(FSpirePainter& P,int32 Who,bool bUltimate,FVector2f At,float S,uint32 Tint,float Alpha);
    bool DrawDevil(FSpirePainter& P,const ASpireController& A,FVector2f At,ESpireClip Clip,float Alpha,FLinearColor Tint,float Time);
    void DrawNine(FSpirePainter& P,const ASpireController& A,FVector2f At,float Time);
    void DrawNineStatus(FSpirePainter& P,const ASpireController& A,float Time);
    bool DrawNinePower(FSpirePainter& P,int32 Who,bool bUltimate,FVector2f At,float S,uint32 Tint,float Alpha);
    void DrawOrgan(FSpirePainter& P,const ASpireController& A,FVector2f At,float T,float Time); void DrawOrganBehind(FSpirePainter& P,const ASpireController& A,FVector2f At,float Time);
    void DrawOrganStatus(FSpirePainter& P,const ASpireController& A,float Time);
    bool DrawOrganPower(FSpirePainter& P,int32 Who,bool bUltimate,FVector2f At,float S,uint32 Tint,float Alpha);
    void DrawFour(FSpirePainter& P,const ASpireController& A,FVector2f At,float Time);
    void DrawFourStatus(FSpirePainter& P,const ASpireController& A,float Time);
    bool DrawFourPower(FSpirePainter& P,int32 Who,bool bUltimate,FVector2f At,float S,uint32 Tint,float Alpha);
    void DrawWardrobe(FSpirePainter& P,const ASpireController& A,float Time);
    void DrawGarb(FSpirePainter& P,int32 RackAt,int32 Piece,int32 Colour,FVector2f At,float Size);
    void DressUp(const ASpireController& A);
    FString WearAsked;
    int32 WearNext=-1;
    void DrawGallery(FSpirePainter& P,const ASpireController& A,float Time);
    void DrawSettings(FSpirePainter& P,const ASpireController& A,float Time);
    bool Prepare();
    void DrawSky(FSpirePainter& P,float Cam,float Time);
    FVector2f Jolt=FVector2f(0,0);
    float Closeness=1;
    void DrawHall(FSpirePainter& P,const ASpireController& A,float Cam,float Time,int32 Tier);
    void DrawLift(FSpirePainter& P,const ASpireController& A,const FSpireLift& L,const FSpireShaft& S,float Time);
    void DrawWorld(FSpirePainter& P,const ASpireController& A,float Cam,float Time);
    void DrawFixtures(FSpirePainter& P,const ASpireController& A,float Cam,float Time);
    void DrawScenery(FSpirePainter& P,const ASpireController& A,float Cam);
    void DrawLedge(FSpirePainter& P,const FSpireFrame& Top,float X,float Y,float W);
    void DrawCage(FSpirePainter& P,const ASpireController& A,const FSpireLift& L,bool bFront,float Time);
    void DrawRock(FSpirePainter& P,const ASpireController& A,float Cam,int32 Tier);
    void DrawMap(FSpirePainter& P,const ASpireController& A,float Time);
    void DrawHeroes(FSpirePainter& P,const ASpireController& A,float Time);
    void DrawTrails(FSpirePainter& P,const ASpireController& A,float Time);
    void DrawShop(FSpirePainter& P,const ASpireController& A,float Time);
    void DrawHills(FSpirePainter& P,const ASpireController& A,float Cam,float Time,bool bDistant);
    void DrawRealm(FSpirePainter& P,const ASpireController& A,float Cam,float Time,bool bDistant);
    void DrawRealmGround(FSpirePainter& P,const ASpireController& A,float Cam,int32 Tier);
    void DrawPosts(FSpirePainter& P,const ASpireController& A);
    void DrawRealmFront(FSpirePainter& P,const ASpireController& A,float Cam,float Time);
    void DrawRealmThings(FSpirePainter& P,const ASpireController& A,float Cam,float Time);
    void DrawRealmFoe(FSpirePainter& P,const ASpireController& A,const FSpireEnemy& E,FVector2f At,float Time);
    bool DrawRealmShot(FSpirePainter& P,const ASpireController& A,const FSpireShot& S,FVector2f At);
    void DrawFolk(FSpirePainter& P,const ASpireController& A,float Time);
    void DrawThreat(FSpirePainter& P,const ASpireController& A,const FSpireEnemy& E,FVector2f At);
    void DrawActors(FSpirePainter& P,const ASpireController& A,float Time);
    const TCHAR* Tip(int32 Seed) const;
    void DrawPortal(FSpirePainter& P,FVector2f At,int32 Realm,float Open,float Time,float Scale);
    void DrawGates(FSpirePainter& P,const ASpireController& A,float Time);
    void DrawStairwell(FSpirePainter& P,const ASpireController& A,float Time);
    void DrawLoading(FSpirePainter& P,const ASpireController& A,float Time);
    void DrawPassage(FSpirePainter& P,const ASpireController& A,float Time);
    void DrawEffects(FSpirePainter& P,const ASpireController& A);
    void DrawFront(FSpirePainter& P,const ASpireController& A,float Cam,float Time);
    void DrawPain(FSpirePainter& P,const ASpireController& A,float Cam,float Time);
    void DrawSlots(FSpirePainter& P,const ASpireController& A);
    void DrawStatus(FSpirePainter& P,const ASpireController& A,float Time);
    void DrawTouch(FSpirePainter& P,const ASpireController& A);
    void DrawMenu(FSpirePainter& P,const ASpireController& A,float Time);
    void DrawItem(FSpirePainter& P,int32 Item,FVector2f At,float Size,float Alpha=1);
    void DrawWare(FSpirePainter& P,int32 Kind,FVector2f At,float Size,float Alpha=1);
    void DrawFinds(FSpirePainter& P,const ASpireController& A,float Time);
    void DrawCarried(FSpirePainter& P,const ASpireController& A,float Time);
    void DrawFallen(FSpirePainter& P,const ASpireController& A,float Time);
    void DrawTrade(FSpirePainter& P,const ASpireController& A,float Time);
    void DrawRooms(FSpirePainter& P,const ASpireController& A,float Cam,float Time);
    void DrawRoomFronts(FSpirePainter& P,const ASpireController& A,float Cam,float Time);
    void DrawLates(FSpirePainter& P,const ASpireController& A);
    void DrawOmens(FSpirePainter& P,const ASpireController& A,float Time);
    void DrawElite(FSpirePainter& P,const FSpireEnemy& E,const FSpireFrame& F,FVector2f At,float Head,float Size,float Time);
    void DrawSpecial(FSpirePainter& P,const ASpireController& A,const FSpireEnemy& E,FVector2f At,float Time);
    void DrawButton(FSpirePainter& P,FVector2f At,FVector2f Half,const FString& Name,uint32 Tone,bool bLit,bool bCan,float Scale=1.7f);
    void DrawBoonIcon(FSpirePainter& P,int32 Id,FVector2f At,float Size,float Alpha,float Time);
    void DrawCard(FSpirePainter& P,const ASpireController& A,int32 Id,int32 Level,int32 Opens,FVector2f At,float Size,float Alpha,bool bLit,float Time);
    void DrawCards(FSpirePainter& P,const ASpireController& A,float Time);
    void DrawBuild(FSpirePainter& P,const ASpireController& A,float Time);
    void DrawPerk(FSpirePainter& P,int32 Id,FVector2f At,float Size,float Alpha=1);
    void DrawPerks(FSpirePainter& P,const ASpireController& A,float Time);
    void DrawPerksHeld(FSpirePainter& P,const ASpireController& A);
    void DrawAfflicted(FSpirePainter& P,const FSpireEnemy& E,const FSpireFrame& F,FVector2f At,float Head,float Size,float Time);
    void DrawHaunts(FSpirePainter& P,const ASpireController& A,float Time);
    /** Text broken into lines of at most Wide units; numbers stand out. Returns the height used. */
    float DrawWrapped(FSpirePainter& P,const FString& S,float X,float Y,float Wide,float Scale,uint32 Tone,uint32 Digits,float Alpha,float Align);
    void DrawPause(FSpirePainter& P,const ASpireController& A,float Time);
    void DrawHelp(FSpirePainter& P,const ASpireController& A);
    /** A menu line: lit when chosen or under the mouse. */
    void DrawChoice(FSpirePainter& P,FVector2f At,FVector2f Half,const TCHAR* Name,const FString& Hint,bool bLit,uint32 Tone,float Time);
};
