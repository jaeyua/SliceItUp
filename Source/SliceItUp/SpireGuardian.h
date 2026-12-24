#pragma once
#include "CoreMinimal.h"

/** What a guardian's move does when it lands. The art packer writes these numbers, so the order matters. */
namespace SpireMoveKind { enum { Slash, Low, Slam, Thrust, Ring, Rain, Orbs, Repeat, Spikes, Wall, Charge, Blink, Beam, Spin, Back }; }

/** One move of one guardian: when it hits, how far its picture reaches, and where that picture is kept. Lengths are in ticks. */
struct FSpireMove
{
	int16 Place, Phase, Kind, Length, Hits;
	int16 At[4];
	int16 Ahead, Behind;
	int16 Clip[3];
};
/** Moves are counted from 1, so that 0 can mean none. */
const FSpireMove& SpireMove(int32 Which);
int32 SpireMoveCount();
