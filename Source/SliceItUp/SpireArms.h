#pragma once
#include "CoreMinimal.h"

// Weapons from the shop: a light, a heavy and a special one for every hero but the fashionista, whose daggers
// come from the wardrobe. They trade one strength for another; their looks change nothing. Rules in SpireArms.cpp.

namespace SpireArm
{
    enum { Light, Heavy, Special, Kinds };
    /** What a special weapon's third blow does on top. */
    enum { Fire, Frost, Storm, Venom, Bleed, Shove, Stun, Echo, Luck };
}
const TCHAR* SpireArmName(int32 Hero,int32 Kind);
/** Look 0 is the usual one, 1 to 5 the tiers. */
const TCHAR* SpireArmLook(int32 Hero,int32 Look);
int32 SpireArmPrice(int32 Kind);
int32 SpireArmLookPrice(int32 Look);
int32 SpireArmTrait(int32 Hero);
