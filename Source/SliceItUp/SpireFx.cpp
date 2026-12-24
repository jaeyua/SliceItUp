#include "SpireFx.h"
#include "SpirePaint.h"

static float SpireRand(float A,float B) { return FMath::FRandRange(A,B); }

void FSpireFx::Reset()
{
	Bits.Reset(); Decals.Reset(); Beams.Reset();
}

FSpireBit& FSpireFx::Add(ESpireBit Kind,FVector2f At,FVector2f Vel,float Size,int32 Life,FLinearColor Color)
{
	if(Bits.Num()>=1400||(Amount<1&&Kind!=ESpireBit::Ring&&FMath::FRand()>Amount)) return Spare;
	FSpireBit B;
	B.Kind=Kind; B.Pos=At; B.Vel=Vel; B.Size=Size; B.Life=B.Max=Life; B.Color=Color;
	return Bits[Bits.Add(B)];
}

void FSpireFx::Step()
{
	for(FSpireBit& B:Bits)
	{
		--B.Life;
		B.Vel.Y+=B.Gravity;
		B.Vel*=B.Drag;
		B.Size+=B.Grow;
		B.Angle+=B.Spin;
		const float Old=B.Pos.Y;
		B.Pos+=B.Vel;
		if(B.Gravity<=0||B.Vel.Y<=0||!Floor) continue;
		const float Ground=Floor(B.Pos.X,Old-1);
		if(B.Pos.Y<Ground) continue;
		B.Pos.Y=Ground;
		if(B.Kind==ESpireBit::Drop)
		{
			if(B.Art&&Decals.Num()<260) Decals.Add({FVector2f(B.Pos.X,Ground),SpireRand(3,9),0,0,true});
			B.Life=0;
		}
		else
		{
			B.Vel=FVector2f(B.Vel.X*.6f,-B.Vel.Y*.38f);
			B.Spin*=.5f;
			if(FMath::Abs(B.Vel.Y)<.7f) { B.Vel=FVector2f(0,0); B.Gravity=0; B.Spin=0; }
		}
	}
	Bits.RemoveAllSwap([](const FSpireBit& B){ return B.Life<=0; });
	for(FSpireBeam& B:Beams) --B.Life;
	Beams.RemoveAll([](const FSpireBeam& B){ return B.Life<=0; });
	if(Decals.Num()>240) Decals.RemoveAt(0,Decals.Num()-240);
}

void FSpireFx::Flash(FVector2f At,float Size,int32 Life,FLinearColor Color)
{
	Color.A*=Glare;
	Add(ESpireBit::Glow,At,FVector2f(0,0),Size,Life,Color);
}

void FSpireFx::Ring(FVector2f At,float From,float To,int32 Life,FLinearColor Color)
{
	Add(ESpireBit::Ring,At,FVector2f(0,0),From,Life,Color).Grow=(To-From)/Life;
}

void FSpireFx::Beam(FVector2f A,FVector2f B,float Width,int32 Life,FLinearColor Color)
{
	Beams.Add({A,B,Color,Width,Life,Life});
}

void FSpireFx::Sparks(FVector2f At,float Dir,int32 Count,float Power,FLinearColor Color)
{
	for(int32 I=0;I<Count;I++)
	{
		const float A=SpireRand(-1.15f,1.15f)*SpireRand(.3f,1), S=SpireRand(4,15)*Power;
		FSpireBit& B=Add(ESpireBit::Spark,At,FVector2f(FMath::Cos(A)*S*(Dir==0?(I%2?1.f:-1.f):Dir),FMath::Sin(A)*S-1),SpireRand(1.4f,3),int32(SpireRand(9,24)),Color);
		B.Drag=.89f; B.Gravity=.16f;
	}
}

void FSpireFx::Impact(FVector2f At,float Dir,float Power,FLinearColor Tint)
{
	Flash(At,150*Power,7,SpireRgb(0xffd9a0,.75f));
	Flash(At,54*Power,5,SpireRgb(0xffffff));
	for(int32 I=0;I<2;I++)
	{
		FSpireBit& B=Add(ESpireBit::Star,At,FVector2f(0,0),(I?95.f:165.f)*Power,I?11:8,I?Tint:SpireRgb(0xfff4d8));
		B.Angle=SpireRand(-.5f,.5f)+I*.78f; B.Grow=-3;
	}
	// Jagged burst thrown out along the blow.
	const int32 Spikes=int32(9*Power);
	for(int32 I=0;I<Spikes;I++)
	{
		FSpireBit& B=Add(ESpireBit::Spike,At,FVector2f(0,0),SpireRand(26,64)*Power,int32(SpireRand(5,10)),SpireRgb(I%3?0xff3a3a:0xffa25a));
		B.Angle=(I%4?SpireRand(-1.f,1.f):SpireRand(-3.1f,3.1f))+(Dir<0?PI:0);
	}
	Sparks(At,Dir,int32(16*Power),Power,SpireRgb(0xffd27a));
	Sparks(At,-Dir,int32(5*Power),Power*.6f,Tint);
	for(int32 I=0;I<int32(3*Power);I++)
	{
		FSpireBit& B=Add(ESpireBit::Star,At+FVector2f(SpireRand(-14,14),SpireRand(-20,14)),FVector2f(Dir*SpireRand(2,9),SpireRand(-5,2)),SpireRand(26,52),int32(SpireRand(14,30)),SpireRgb(0xffb45a));
		B.Drag=.88f; B.Angle=SpireRand(0,.8f); B.Grow=-1;
	}
}

void FSpireFx::Blood(FVector2f At,float Dir,float Power)
{
	if(!bBlood) { Sparks(At,Dir,int32(8*Power),.7f,SpireRgb(0xfff0c0)); return; }
	for(int32 I=0;I<int32(24*Power);I++)
	{
		const float A=SpireRand(-1.f,.55f), S=SpireRand(2,13)*FMath::Min(1.5f,Power);
		FSpireBit& B=Add(ESpireBit::Drop,At+FVector2f(SpireRand(-7,7),SpireRand(-12,10)),FVector2f(FMath::Cos(A)*S*Dir,FMath::Sin(A)*S),SpireRand(1.5f,4.8f),int32(SpireRand(26,60)),SpireRgb(I%4==0?0xff4a48:I%3?0xb3172e:0x7a0f26));
		B.Gravity=.34f; B.Drag=.975f; B.Art=I%5==0;
	}
	for(int32 I=0;I<int32(3*Power);I++)
	{
		FSpireBit& B=Add(ESpireBit::Smoke,At,FVector2f(Dir*SpireRand(1,5),SpireRand(-1.6f,.4f)),SpireRand(34,68)*Power,int32(SpireRand(14,30)),SpireRgb(0x8c1430,.6f));
		B.Drag=.9f; B.Grow=1.5f; B.Angle=SpireRand(0,6);
	}
	// The wall behind catches the rest.
	if(FMath::FRand()<.45f*Power)
		Decals.Add({At+FVector2f(Dir*SpireRand(18,70),SpireRand(-34,8)),SpireRand(.9f,1.5f)*FMath::Min(1.4f,.7f+Power*.35f),SpireRand(-.5f,.5f),FMath::RandHelper(6),false});
}

void FSpireFx::Spray(FVector2f At,float Dir,float Power,FLinearColor Color)
{
	if(!bBlood) { Sparks(At,Dir,int32(8*Power),.7f,Color); return; }
	for(int32 I=0;I<int32(22*Power);I++)
	{
		const float A=SpireRand(-1.2f,.5f), S=SpireRand(3,14)*FMath::Min(1.6f,.6f+Power*.5f), Dark=I%3?.62f:1.f;
		FSpireBit& B=Add(ESpireBit::Drop,At+FVector2f(SpireRand(-8,8),SpireRand(-12,10)),FVector2f(FMath::Cos(A)*S*Dir,FMath::Sin(A)*S),SpireRand(1.6f,5.2f),int32(SpireRand(28,66)),FLinearColor(Color.R*Dark,Color.G*Dark,Color.B*Dark,1));
		B.Gravity=.34f; B.Drag=.975f;
	}
	for(int32 I=0;I<int32(2*Power);I++)
	{
		FSpireBit& B=Add(ESpireBit::Smoke,At,FVector2f(Dir*SpireRand(1,5),SpireRand(-1.6f,.4f)),SpireRand(30,60)*FMath::Min(1.5f,Power),int32(SpireRand(14,30)),FLinearColor(Color.R*.6f,Color.G*.6f,Color.B*.6f,.5f));
		B.Drag=.9f; B.Grow=1.5f; B.Angle=SpireRand(0,6);
	}
}
void FSpireFx::Kill(FVector2f At,float Dir,bool bBig)
{
	const float P=bBig?2.1f:1.25f;
	Impact(At,Dir,P,SpireRgb(0xff5a4a));
	Blood(At,Dir,P*2);
	Blood(At,-Dir,P*.7f);
	if(bBlood) for(int32 I=0;I<(bBig?3:2);I++)
		Decals.Add({At+FVector2f(Dir*SpireRand(-10,85),SpireRand(-55,4)),SpireRand(1.3f,2.1f)*(bBig?1.4f:1),SpireRand(-.6f,.6f),FMath::RandHelper(6),false});
	if(bBlood) for(int32 I=0;I<(bBig?34:13);I++)
	{
		FSpireBit& B=Add(ESpireBit::Gib,At+FVector2f(SpireRand(-10,10),SpireRand(-24,14)),FVector2f(Dir*SpireRand(-2,9),SpireRand(-11,-2)),FSpireArt::Texel,int32(SpireRand(150,320)),SpireRgb(0xffffff));
		B.Gravity=.42f; B.Drag=.988f; B.Spin=SpireRand(-.4f,.4f); B.Angle=SpireRand(0,6); B.Art=FMath::RandHelper(6);
	}
	Ring(At,30,bBig?520.f:210.f,bBig?26:15,SpireRgb(0xffc48a,.8f));
}

void FSpireFx::Shatter(FVector2f At,float Dir,int32 Prop)
{
	const uint32 Tone[]={0x7af0d0,0xf0935a,0xdcf4ff};
	for(int32 I=0;I<16;I++)
	{
		FSpireBit& B=Add(ESpireBit::Shard,At,FVector2f(Dir*SpireRand(-5,6),SpireRand(-8,1)),SpireRand(2,5.5f),int32(SpireRand(30,80)),SpireRgb(Tone[Prop%3]));
		B.Gravity=.36f; B.Spin=SpireRand(-.4f,.4f);
	}
	Sparks(At,0,10,.7f,SpireRgb(Tone[Prop%3]));
	Ring(At,14,110,12,SpireRgb(Tone[Prop%3],.8f));
}

void FSpireFx::Dust(FVector2f At,float Dir,int32 Count,float Power)
{
	for(int32 I=0;I<Count;I++)
	{
		const float Side=Dir==0?(I%2?1.f:-1.f):Dir;
		FSpireBit& B=Add(ESpireBit::Smoke,At+FVector2f(SpireRand(-6,6),-3),FVector2f(Side*SpireRand(.4f,3.2f)*Power,SpireRand(-1.1f,-.1f)),SpireRand(14,30)*Power,int32(SpireRand(14,32)),SpireRgb(0x7fa8a0,.32f));
		B.Drag=.9f; B.Grow=.7f; B.Angle=SpireRand(0,6); B.Spin=SpireRand(-.03f,.03f);
	}
}

void FSpireFx::Smoke(FVector2f At,float Dir,int32 Count,FLinearColor Color)
{
	for(int32 I=0;I<Count;I++)
	{
		FSpireBit& B=Add(ESpireBit::Smoke,At+FVector2f(SpireRand(-10,10),SpireRand(-10,10)),FVector2f(Dir*SpireRand(.4f,2.4f),SpireRand(-.8f,.3f)),SpireRand(18,38),FMath::RandRange(16,30),Color);
		B.Grow=.9f; B.Drag=.93f;
	}
}
