#pragma once
#include "CoreMinimal.h"

// Perks: two small bargains struck before a run, each with something good and something bad about it.
// What each of them does lives in SpirePerks.cpp; the words here say exactly that.

namespace SpirePerk
{
    enum { NightOwl, EarlyBird, PackedLunch, WindowShopper, LightSleeper, HeavyBoots, LooseLaces, SpareKey,
        BigPockets, Metronome, Umbrella, ColdCoffee, LuckySock, OldMap, BorrowedCoat, UnfinishedBook, Count };
    /** How many go into a run. */
    constexpr int32 Most=2;
}
struct FSpirePerkInfo { const TCHAR* Name; const TCHAR* Good; const TCHAR* Cost; };
const FSpirePerkInfo& SpirePerkInfo(int32 Id);
