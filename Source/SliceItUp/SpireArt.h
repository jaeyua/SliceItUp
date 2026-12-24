#pragma once
#include "CoreMinimal.h"
#include "SpireHeroes.h"
#include "SpireGuardian.h"

// All of the game's art is generated in code at startup: characters are posed on a small
// skeleton and rasterised to hard-edged pixel frames, everything else is painted per pixel.

enum class ESpireClip : uint8
{
	Idle, Run, Jump, Fall, Roll, Dash, Dive, Guard, Hurt, SlashA, SlashB, SlashC, Shoot, Throw, Windup, Strike, Cast, Select, Death, Ultimate, Climb, ClimbDown, Hang, Slide, StairsUp, StairsDown, Enter, Emerge, CastB, CastC, Count
};
enum class ESpireSkin : uint8 { Ren, Ione, Verrine, Tessho, Juno, Sable, Thrall, Seer, Bulwark, Warden, Count };
constexpr int32 SpireHeroCount=6;

/** A rectangle in an atlas. Offset is the top-left corner relative to the sprite's origin, in texels. */
struct FSpireFrame
{
	int32 U=0, V=0, W=0, H=0;
	int16 Sheet=-1; // painted sheet it lives in, or -1 for the generated atlas
	FVector2f Offset=FVector2f(0,0);
	/** Drawn just before and just after this one, at the same spot: a weapon's light and the weapon itself. */
	const FSpireFrame* Under=nullptr; const FSpireFrame* Over=nullptr;
	FVector2f Eye=FVector2f(0,0), Neck=FVector2f(0,0), Hand=FVector2f(0,0), Tip=FVector2f(0,0);
};

class FSpireArt
{
public:
	static constexpr int32 PixelSize=2048;
	static constexpr int32 SoftSize=512;
	static constexpr int32 SheetW=2048;
	static constexpr int32 SheetH=1024;
	/** Forty hero looks, five to a hero, then the porcelain set, Madam Proxy, her hills, and scenery and foes for four more places. */
	static constexpr int32 LateCount=17+11+9+3; // Lifts, scenery, foes and gates that came last.
	static constexpr int32 GuardCount=58;
	/** Outside the list: weapon pictures come and go in twelve slots, and the perks have one of their own. */
	static constexpr int32 Listed=LateCount+GuardCount+5+60+(SpireHero::Late-SpireHero::First)*SpireTierCount+(SpireHero::Late-SpireHero::First)+60, FlockSheet=Listed-4, GraveSheet=Listed-5, DevilSheet=Listed-60, GuardSheet=DevilSheet-GuardCount, CofferSheet=GuardSheet-5, LiftSheet=CofferSheet-LateCount, LandSheet=LiftSheet+17, WildSheet=LandSheet+11, LateGateSheet=WildSheet+9, GuestSheet=Listed-42, PoolSheet=Listed-6, GarbSheet=Listed-3, WearSheet=Listed-2, GiantSheet=59, NewSheet=60, BombSheet=57, TrailSheet=58, GateSheet=55, SpecialSheet=52, LampSheet=53, RoomSheet=54, UiSheet=51, DollSheet=40, ProxySheet=41, HillSheet=42, SceneSheet=43, FoeSheet=47, ArmSheet=Listed, ArmSlots=12, PerkSheet=ArmSheet+ArmSlots, FaceSheet=PerkSheet+1, CardSheet=FaceSheet+1, SawSheet=CardSheet+2, PetSheet=SawSheet+70, OrganSheet=PetSheet+1, SheetCount=OrganSheet+12;
	bool bLoaded[SheetCount]={};
	/** The outfit from the wardrobe, once it is stacked: one of two sheets, or -1. */
	int32 Wear=-1, WearFirst=0;
	/** The bought weapon to put in a hero's hands: whose and in which look, its three weapons counted through, and the slots its two sheets are in. */
	struct FArmed { int32 Who=-1, Look=0, Weapon=0, Bare=-1, Arm=-1, Arc=-1, Piece=0; };
	FArmed Armed;
	const FSpireFrame& WithArm(const FSpireFrame& Body,int32 Frame) const;
	mutable FSpireFrame Holding[64][3];
	mutable int32 HoldingAt=0;
	/** The gallery's big picture: which of its two sheets is in, and whose look that is. */
	int32 Card=-1, CardLook=-1;
	/** Twelve frames of one look, large. Null while it is on its way. */
	const FSpireFrame* Portrait(int32 Who,int32 Look,float Alpha) const;
	/** One look's face, 96 texels square, standing on its bottom edge. Null while they are on their way. */
	const FSpireFrame* Face(int32 Who,int32 Look) const;
	/** Where a hero's look is kept. The first eight have five looks each and come first; later heroes have six. */
	static int32 LookSheet(int32 Who,int32 Look) { return Who==SpireHero::Organist?OrganSheet+FMath::Clamp(Look,0,5)*2:Who>=SpireHero::Late?SawSheet+FMath::Clamp(Look,0,6)*10:Who<SpireHero::First?Who*5+Look:NewSheet+(Who-SpireHero::First)*(SpireTierCount+1)+Look; }
	/** The sawhand has three bodies to a look; SawForm says which one Hero draws. His third takes two sheets. */
	int32 SawForm=0, SawFrom=0;
	const FSpireFrame* Saw(int32 Form,int32 Look,ESpireClip Clip,float Alpha) const;
	const FSpireFrame* Pet(int32 Look,int32 Row,float Alpha) const;
	/** The organist has a sheet for the body and one for the ultimate. Past the usual clips: a bat in greys, and the organ alone, standing and as its lid falls. */
	enum { OrganBat=25, OrganAlone=26, OrganIcons=27 };
	int32 OrganFrom=0;
	const FSpireFrame* Organ(int32 Look,int32 Row,float Alpha) const;
	/** What comes on top of the three bodies. Null while its sheet is on its way. */
	enum ESawAdd { AddRip2, AddRip3, AddMelt2, AddMelt3, AddSlash, AddHit, AddKill, AddDash, AddUlt=AddDash+3, AddReel };
	const FSpireFrame* SawAdd(int32 Look,int32 Row,float Alpha) const;
	/** A showpiece weapon's own slash, hit and kill, while one is in hand and its sheet is here. */
	enum EArc { ArcSlash=100, ArcHit, ArcKill };
	const FSpireFrame* Arc(int32 Row,float Alpha) const;
	/** Attack, skill and ultimate for each form, then the way back. */
	const FSpireFrame* SawIcon(int32 Index) const;
	/** The fashionista's dash: four frames of a crow, twenty of butterflies, in greys. */
	const FSpireFrame* Flock(bool bCrow,float Alpha) const;
	/** Another shape: idle, run, hurt, windup, strike, special, death. Three heroes have one, in six looks each. */
	static int32 DevilOf(int32 Who,int32 Look) { return DevilSheet+(Who==SpireHero::Gil?0:Who==SpireHero::Saffi?6:12)+Look; }
	const FSpireFrame* DevilForm(int32 Who,int32 Look,int32 Row,float Alpha) const;
	/** A guardian: one of ten looks by phase, or one of its moves. */
	/** A chest of one of five kinds: idle, knocking, bursting open, open. */
	const FSpireFrame* Coffer(int32 Kind,int32 Row,float Alpha) const;
	const FSpireFrame* Guard(int32 Place,int32 Row,float Alpha) const;
	const FSpireFrame* GuardMove(const FSpireMove& M,float Alpha) const;
	/** The sheets one guardian needs, from the first up to but not including the last. */
	static void GuardSheets(int32 Place,int32& From,int32& To);
	/** Climbing out of the ground, or falling back into it, in greys. */
	/** Tiles for the six liquids: 0 surface, 32 body, 64 and 96 their light, 128 banks, 130 splash, 140 stones. */
	const FSpireFrame* Pool(int32 Kind,int32 Piece) const { return bLoaded[PoolSheet]?&Painted[SheetFirstOf(PoolSheet)+FMath::Clamp(Kind,0,5)*158+Piece]:nullptr; }
	static int32 SheetFirstOf(int32 Index);
	/** The guest of one of six heroes, in the look its host wears: idle, arrive, leave, jab, flurry, heavy, skill. */
	static int32 GuestOf(int32 Who,int32 Look) { return GuestSheet+(Who-SpireHero::Marlowe)*6+Look; }
	const FSpireFrame* Guest(int32 Who,int32 Look,int32 Row,float Alpha) const;
	const FSpireFrame* Grave(bool bCrumble,float Alpha) const;
	const FSpireFrame* Giant(ESpireClip Clip,float Alpha) const;
	static FString SheetName(int32 Index);
	/** Screen units (of the 960x540 layout) covered by one texel of pixel art. */
	static constexpr float Texel=1.5f;

	TArray<FColor> Pixel;	// point sampled
	TArray<FColor> Soft;	// bilinear: glows, smoke, flares

	void Bake();
	const FSpireFrame& Actor(ESpireSkin Skin,ESpireClip Clip,float Alpha) const;

	/** Look 0 is the usual one, 1 to 4 the shop's. Falls back to what is loaded, then to the generated figure. */
	const FSpireFrame& Hero(int32 Who,int32 Look,ESpireClip Clip,float Alpha) const;
	const FSpireFrame& Doll(int32 Kind,ESpireClip Clip,float Alpha) const;
	/** Rows: idle, run, hurt, windup, strike, death, verdict, sign, revive. */
	const FSpireFrame& Proxy(int32 Row,float Alpha) const;
	const FSpireFrame& Seal(float Alpha) const;
	/** Who is baker, widow or child; State is bound, freed or fallen. */
	const FSpireFrame& Folk(int32 Who,int32 State,float Alpha) const;
	enum { HillSky, HillFar, HillMid, HillFront, HillGround, HillTable };
	const FSpireFrame& Hill(int32 Part) const;
	/** Place counts from 0, the station. Null while the sheet is on its way or has no such piece. */
	enum { SceneSky, SceneFar, SceneMid, SceneFront, SceneGround, SceneTable, SceneMidGlow, SceneGroundGlow, SceneProp };
	const FSpireFrame* Scene(int32 Place,int32 Part) const;
	/** Which scenery a place has: 0 to 3 the station to the laundry, 4 the nursery, 5 and on the late places; -1 for none. */
	static int32 SceneOf(int32 Realm) { return Realm==SpireRealm::Nursery?4:Realm>=SpireRealm::Saltworks?Realm-2:Realm>=SpireRealm::Station?Realm-SpireRealm::Station:-1; }
	static int32 SceneSheetOf(int32 Place) { return Place<4?SceneSheet+Place:LandSheet+Place-4; }
	/** Standing about in the nursery, the hills and the late places: tall, small, small and broken, hanging, for the deep; and their light. */
	const FSpireFrame* Standing(int32 Realm,int32 Piece,bool bLight) const;
	static int32 GateSheetOf(int32 Realm) { return Realm<SpireRealm::Saltworks?GateSheet+Realm/4:LateGateSheet+(Realm-SpireRealm::Saltworks)/4; }
	/** A lift, part 0 behind the rider, 1 in front, 2 the frame over the upper floor. Rows: idle, go, ride, arrive. */
	const FSpireFrame* Lift(int32 Realm,int32 Part,int32 Row,float Alpha) const;
	/** Rows: idle, run, hurt, windup, strike, death, special. */
	const FSpireFrame* Native(int32 Place,int32 Kind,int32 Row,float Alpha) const;

	/** Interface pieces, centred on their middle; null until the sheet is in. */
	enum { UiBoon, UiCard, UiCardGlow, UiAction, UiMenu, UiItem, UiKit, UiClass };
	enum { Blade, Blunt, Brush, Jump, Dodge, Parry, Grab, Throw, SkillOf, UltimateOf=16, PauseSign=24, MapSign, ShadowSign, UseSign };
	enum { Gameplay, Controls, Graphics, Audio, Access, Advanced, Resume, Help, Settings, Home, Coin, Dice, Back, Check, Lock };
	enum { RingUp, RingPressed, RingReady, RingEmpty, RingMain, Panel, PanelGold, Tooltip, Button, ButtonHover, ButtonPressed, ButtonDanger, Tab, TabOn, Slot, SlotOn, Bar, Track, ToggleOff, ToggleOn, Knob, KnobOn, Drop, Cursor };
	const FSpireFrame* Ui(int32 Group,int32 Index) const;
	static int32 KitInset(int32 Index);
	/** Who counts special foes from 0, the last four being the lamplighters; rows as for Native. */
	const FSpireFrame* Special(int32 Who,int32 Row,float Alpha) const;
	const FSpireFrame* Trader(int32 Row,float Alpha) const;
	/** The gate of a place: Idle from 0 to 1 while it waits, or below 0 for how far it stands open. */
	const FSpireFrame* Portal(int32 Realm,float Idle,float Open) const;
	/** Chest finds stand on their bottom edge; room pieces too. */
	/** Sixteen bombs: picture, turning in flight, blast, buff aura, bought trail, bought blast. */
	enum { BombSign, BombFlight, BombBlast, BuffAura, ShopTrail, ShopBlast };
	const FSpireFrame* Bomb(int32 Part,int32 Row,float Alpha) const;
	enum { RoomFind, RoomPiece, RoomLight, RoomMark, RoomBrew, RoomChicken };
	/** One explosion per bomb, then a red and a dusty one. */
	const FSpireFrame* Burst(int32 Kind,float Alpha) const;
	enum { FountainFull, FountainUsed, ChallengeShut, ChallengeOpen, TreasureShut, TreasureOpen, WallWhole, WallBroken, GateShut, GateOpen, AltarFull, AltarUsed, ChestShut, ChestOpen, Candles, Signpost };
	const FSpireFrame* Room(int32 Group,int32 Index) const;
	TArray<FSpireFrame> Walls, Spires, Clouds, Splats, Leaves, Gibs, Props, Icons, Glyphs;
	FSpireFrame Ceiling, Ground, Slab, SlabEnd, Chain, Lamp, Scaffold, Beam, Gate, Banner, White;

	FSpireFrame Glow, Star, Puff, Streak, Fog, Ring, Disc, Hoop, SoftWhite;

private:
	struct FClip { int32 First=0, Num=0; };
	FClip Clips[int32(ESpireSkin::Count)][int32(ESpireClip::Count)];
	TArray<FSpireFrame> Frames, Painted;
	int32 ShelfX=1, ShelfY=1, ShelfH=0;

	friend struct FSpireBaker;
};
