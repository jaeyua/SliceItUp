#pragma once
#include "CoreMinimal.h"

// Blessings: what a run is built out of. The numbers here are the ones the cards show and the ones the fight uses;
// what each of them does lives in SpireBoons.cpp.

namespace SpireBoon
{
    enum
    {
        PaperCut, DeepStitch, RedHarvest, OpenSeason,
        Kindling, Matchhead, CinderPath, PowderKeg,
        StaticStep, ForkedTongue, Thunderhead, Grounded,
        ColdHands, Brittle, Snowblind, GlassGarden,
        BadMedicine, ThornTea, Contagion, SlowDrip,
        Afterimage, SecondWind, SkipStone, PerfectHour,
        ReturnPost, ThornCoat, PaperArmour, Judgement,
        SmallMercies, FullPlate, LastEmber, SweetTooth,
        RedLine, SundaySun, Teacup, AbsoluteZero, OldRecipe, NobodyHome, HouseWins, SecondAct,
        Cauterise, Superconductor, SwampGas, LightningRod, ColdShoulder, RedTithe, BorrowedTime, PoisonPen,
        Hotfix, Overclock, Cache, ExtraJump, Firewall, Botnet,
        Count
    };
    enum { Bleed, Fire, Storm, Frost, Venom, Swift, Guard, Life, Patch, Families };
    enum { Common, Rare, Epic, Legendary, Fusion, Rarities };
}

struct FSpireBoonInfo
{
    const TCHAR* Name;
    int32 Rarity, Family, Other; // Other is the second family of a fusion, or -1
    int32 Levels;
    /** # stands for A and @ for B at the level shown. */
    const TCHAR* Text;
    float A[3], B[3];
    /** Which of the two grows with the hero's damage and the floor: 1 for A, 2 for B. */
    int32 Grows;
};
const FSpireBoonInfo& SpireBoonInfo(int32 Id);

struct FSpireFamilyInfo { const TCHAR* Name; uint32 Tone; };
const FSpireFamilyInfo& SpireFamilyInfo(int32 Family);
struct FSpireRarityInfo { const TCHAR* Name; uint32 Tone; int32 Price; };
const FSpireRarityInfo& SpireRarityInfo(int32 Rarity);

/** What the merchant sells besides blessings. */
namespace SpireWare { enum { Boon, Potion, BigPotion, Whetstone, Tonic, Dice, Key, Count }; }
struct FSpireWareInfo { const TCHAR* Name; const TCHAR* Text; int32 Price; };
const FSpireWareInfo& SpireWareInfo(int32 Kind);

/** One place on the merchant's counter. */
struct FSpireWare { int32 Kind, Id, Price; bool bSold=false; };
/** Something left behind that acts on its own: a burning patch, a shade about to strike. */
struct FSpireHaunt { FVector2f Pos; int32 Kind, Time; int32 Face=1; };
