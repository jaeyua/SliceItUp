#pragma once
#include "CoreMinimal.h"
#include "Templates/Function.h"

enum class ESpireBit : uint8 { Spark, Drop, Gib, Shard, Smoke, Glow, Star, Spike, Ring };

struct FSpireBit
{
	FVector2f Pos, Vel;
	FLinearColor Color;
	float Size=1, Grow=0, Gravity=0, Drag=1, Angle=0, Spin=0;
	int32 Life=1, Max=1, Art=0;
	ESpireBit Kind=ESpireBit::Spark;
};
struct FSpireDecal { FVector2f Pos; float Size, Angle; int32 Art; bool bFloor; };
struct FSpireBeam { FVector2f A, B; FLinearColor Color; float Width; int32 Life, Max; };

/** Everything that is only there to be looked at: hits, blood, dust, beams and afterimages. */
class FSpireFx
{
public:
	TArray<FSpireBit> Bits;
	TArray<FSpireDecal> Decals;
	TArray<FSpireBeam> Beams;

	/** Height of the surface under a point; particles bounce on it and blood stains it. */
	TFunction<float(float X,float Y)> Floor;

	/** Share of particles to keep, strength of bright flashes, and whether anyone bleeds. */
	float Amount=1, Glare=1;
	bool bBlood=true;

	void Reset();
	void Step();

	void Impact(FVector2f At,float Dir,float Power,FLinearColor Tint);
	void Blood(FVector2f At,float Dir,float Power);
	/** The same in any colour, for foes that are not red inside. */
	void Spray(FVector2f At,float Dir,float Power,FLinearColor Color);
	void Kill(FVector2f At,float Dir,bool bBig);
	void Shatter(FVector2f At,float Dir,int32 Prop);
	void Dust(FVector2f At,float Dir,int32 Count,float Power=1);
	void Ring(FVector2f At,float From,float To,int32 Life,FLinearColor Color);
	void Sparks(FVector2f At,float Dir,int32 Count,float Power,FLinearColor Color);
	void Flash(FVector2f At,float Size,int32 Life,FLinearColor Color);
	void Smoke(FVector2f At,float Dir,int32 Count,FLinearColor Color);
	void Beam(FVector2f A,FVector2f B,float Width,int32 Life,FLinearColor Color);

	/** One loose piece of whatever a skin throws around. */
	void Mote(ESpireBit Kind,FVector2f At,FVector2f Vel,float Size,int32 Life,FLinearColor Color,float Gravity=0,float Spin=0,float Grow=0);
	void Drip(FVector2f At,FLinearColor Color);

private:
	FSpireBit& Add(ESpireBit Kind,FVector2f At,FVector2f Vel,float Size,int32 Life,FLinearColor Color);
	FSpireBit Spare;
};
