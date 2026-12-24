#pragma once
#include "CoreMinimal.h"

/** Everything a chest can hold. Curios last for the run, buffs for a while, bombs go on the belt. */
namespace SpireItem
{
    enum
    {
        Coins, Purse, Potion, BigPotion, Key, Whetstone, Die, Tonic,
        Curio0, Minute=Curio0, Map, Bell, Shoe, Magnet, Spoon, Heart, Egg, Umbrella, Star, Mirror, Bill,
        Buff0, Quick=Buff0, Giant, Stone, Supper, Voice, Cloud,
        Bomb0, Ember=Bomb0, Frost, Thunder, Venom, Hole, Chicken,
        More, Round=More, Pear, Bundle, Bulb, Tin, Bottle, Plate, Jam, Corn, Boomer, Boot, Anvil, Bun, Paint, Cake, Duck,
        Count, Curios=Buff0-Curio0, Buffs=Bomb0-Buff0, Bombs=Count-Bomb0
    };
}
struct FSpireItemInfo { const TCHAR* Name; const TCHAR* Text; uint32 Tone; };
const FSpireItemInfo& SpireItemInfo(int32 Item);

/** Something lying about to be walked over. */
struct FSpireFind { FVector2f Pos, Vel; int32 Item; int32 Time=0; bool bRest=false, bMine=false; };
/** What a bomb leaves behind, on its own clock; Kind is the bomb. */
struct FSpireFuse { FVector2f Pos; int32 Kind; int32 Time=0; int32 Face=1;
    FVector2f Vel=FVector2f(0,0), From=FVector2f(0,0);
    /** Who a jar sticks to, how often it has bounced, and whether this is only a piece of the whole. */
    int32 Host=-1, Bounces=0; bool bPiece=false; };
/** A look for bombs, bought with gold kept between runs. It never changes what they do. */
struct FSpireBombLook { const TCHAR* Name; const TCHAR* Tier; int32 Price; uint32 Tone; };
constexpr int32 SpireTrailCount=9;
const FSpireBombLook& SpireTrailInfo(int32 Index);
/** A painted explosion playing out; Kind is its row. */
struct FSpireFlare { FVector2f Pos; int32 Kind; float Size; int32 Time=0; };
/** The run as it was when the player came through the door of this floor. */
struct FSpireStage
{
    int32 Depth=0, HP=0, Loot=0, Kept=0, Toll=0, Patch=0, Whetted=0, TonicLeft=0, Keys=0, Dice=0, Won=0, Layers=0;
    uint32 Curios=0;
    bool bEncored=false, bLunch=false;
    int32 Chapters=0;
    uint8 Boons[64]={};
    TArray<int32> Order, Belt;
};
