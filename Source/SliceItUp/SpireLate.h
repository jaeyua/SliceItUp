#pragma once
#include "CoreMinimal.h"

/** The ten late places by number, in the order of the road. */
namespace SpireLate { enum { Salt=7, Bells, Tides, Stage, Hive, Edition, Parallax, Carnival, Antlers, Morning, First=Salt, Last=Morning }; }

/**
 * A stretch of an arena that is about to hurt, and then does for a while.
 * Water, Heat and Thorn lie on the floor, so a jump clears them; a Column reaches the ceiling and has to be left or
 * rolled through; a Flash runs along the whole floor for an instant. A false one looks the same but casts no shadow.
 */
namespace SpireOmen { enum { Water, Heat, Thorn, Column, Flash }; }
struct FSpireOmen
{
	float A=0, B=0;
	int32 Kind=0, Wait=0, Life=0, Damage=0, Time=0;
	bool bFalse=false;
};
