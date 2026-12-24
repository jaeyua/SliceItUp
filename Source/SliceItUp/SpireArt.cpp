#include "SpireArt.h"

namespace SpireBake
{
	struct FRamp { uint32 Tone[5]; };

	// Dark to light.
	const FRamp Coat   ={{0x101a33,0x1b2f52,0x2a4a78,0x3f72a3,0x7fc0d8}};
	const FRamp CoatIn ={{0x0e2c33,0x14505a,0x1c7f80,0x32b8a4,0x8bf5d4}};
	const FRamp Leather={{0x24141c,0x43232a,0x6d3a35,0x9a5c42,0xd49a63}};
	const FRamp Steel  ={{0x3b4a68,0x6f89a8,0xa9c6d8,0xe2f4f6,0xffffff}};
	const FRamp Brass  ={{0x4a2413,0x8a4a17,0xc9801f,0xf5b83a,0xffe99a}};
	const FRamp Flesh  ={{0x2c1526,0x5b2538,0x93404a,0xc96f62,0xf2ab8a}};
	const FRamp Bone   ={{0x43324a,0x7d6470,0xb89d90,0xe5d3b3,0xfff6dc}};
	const FRamp Blood  ={{0x2a0718,0x5a0c22,0x96142b,0xd32a35,0xff6a56}};
	const FRamp Robe   ={{0x1b1038,0x34205e,0x553592,0x8456c8,0xc79bff}};
	const FRamp Iron   ={{0x151824,0x2a3040,0x474f62,0x737f90,0xb4c2c8}};
	const FRamp Rust   ={{0x24101a,0x4a1c22,0x7d3126,0xb5552f,0xf09450}};
	const FRamp Wood   ={{0x170f16,0x2c1a1f,0x4a2b28,0x6e4231,0x9c6844}};
	const FRamp Stone  ={{0x0b1420,0x14222f,0x1f3441,0x2f4a55,0x4c6e74}};
	const FRamp Slate  ={{0x101820,0x1e2b33,0x36484d,0x58706c,0x8fa694}};
	const FRamp Moss   ={{0x061216,0x0a2022,0x0f3531,0x1a5a4b,0x37937a}};

	FColor Hex(uint32 C,int32 A=255) { return FColor(uint8(C>>16),uint8(C>>8),uint8(C),uint8(A)); }
	FColor Scale(FColor C,float S)
	{
		return FColor(uint8(FMath::Clamp(C.R*S,0.f,255.f)),uint8(FMath::Clamp(C.G*S,0.f,255.f)),uint8(FMath::Clamp(C.B*S,0.f,255.f)),C.A);
	}
	FColor Mix(FColor A,FColor B,float T)
	{
		return FColor(uint8(FMath::Lerp(float(A.R),float(B.R),T)),uint8(FMath::Lerp(float(A.G),float(B.G),T)),uint8(FMath::Lerp(float(A.B),float(B.B),T)),A.A);
	}

	float Hash(int32 X,int32 Y,int32 Seed=0)
	{
		uint32 N=uint32(X)*374761393u+uint32(Y)*668265263u+uint32(Seed)*2246822519u;
		N=(N^(N>>13))*1274126177u;
		N^=N>>16;
		return float(N&0xffffu)/65535.f;
	}
	/** Smooth value noise; repeats every Period cells horizontally and vertically. */
	float Noise(float X,float Y,int32 Seed,int32 Period=4096)
	{
		const int32 IX=FMath::FloorToInt(X), IY=FMath::FloorToInt(Y);
		float FX=X-IX, FY=Y-IY;
		FX=FX*FX*(3-2*FX); FY=FY*FY*(3-2*FY);
		auto At=[&](int32 U,int32 V){ return Hash(((U%Period)+Period)%Period,((V%Period)+Period)%Period,Seed); };
		return FMath::Lerp(FMath::Lerp(At(IX,IY),At(IX+1,IY),FX),FMath::Lerp(At(IX,IY+1),At(IX+1,IY+1),FX),FY);
	}
	float Fractal(float X,float Y,int32 Seed,int32 Period=4096)
	{
		return Noise(X,Y,Seed,Period)*.5f+Noise(X*2,Y*2,Seed+1,Period*2)*.3f+Noise(X*4,Y*4,Seed+2,Period*4)*.2f;
	}

	struct FBakeImage
	{
		int32 W,H;
		TArray<FColor> Px;
		FBakeImage(int32 InW,int32 InH):W(InW),H(InH) { Px.Init(FColor(0,0,0,0),W*H); }
		bool Has(int32 X,int32 Y) const { return X>=0&&Y>=0&&X<W&&Y<H; }
		FColor Get(int32 X,int32 Y) const { return Has(X,Y)?Px[Y*W+X]:FColor(0,0,0,0); }
		void Set(int32 X,int32 Y,FColor C) { if(Has(X,Y)) Px[Y*W+X]=C; }
		void Box(int32 X,int32 Y,int32 BW,int32 BH,FColor C) { for(int32 J=0;J<BH;J++) for(int32 I=0;I<BW;I++) Set(X+I,Y+J,C); }

		/** Fills a shape described by a signed test over its bounds. */
		template<class F> void Fill(float X0,float Y0,float X1,float Y1,F&& Shade)
		{
			for(int32 Y=FMath::Max(0,FMath::FloorToInt(Y0));Y<=FMath::Min(H-1,FMath::CeilToInt(Y1));Y++)
				for(int32 X=FMath::Max(0,FMath::FloorToInt(X0));X<=FMath::Min(W-1,FMath::CeilToInt(X1));X++)
					Shade(X,Y,FVector2f(X+.5f,Y+.5f));
		}
		/** A rounded limb lit from the upper front. */
		void Limb(FVector2f A,FVector2f B,float RA,float RB,const FRamp& R,int32 Bias=0)
		{
			const float RM=FMath::Max(RA,RB);
			const FVector2f D=B-A;
			const float L2=FMath::Max(.001f,D.X*D.X+D.Y*D.Y);
			Fill(FMath::Min(A.X,B.X)-RM,FMath::Min(A.Y,B.Y)-RM,FMath::Max(A.X,B.X)+RM,FMath::Max(A.Y,B.Y)+RM,
				[&](int32 X,int32 Y,FVector2f P)
				{
					const float T=FMath::Clamp(((P.X-A.X)*D.X+(P.Y-A.Y)*D.Y)/L2,0.f,1.f);
					const float Rad=FMath::Lerp(RA,RB,T);
					const FVector2f N=(P-(A+D*T))/FMath::Max(.01f,Rad);
					const float Len=N.X*N.X+N.Y*N.Y;
					if(Len>1) return;
					const float Light=N.X*.42f-N.Y*.62f+FMath::Sqrt(1-Len)*.5f;
					Set(X,Y,Hex(R.Tone[FMath::Clamp(FMath::FloorToInt((Light*.5f+.42f)*5)+Bias,0,4)]));
				});
		}
		void Disc(FVector2f C,float R,const FRamp& Ramp,int32 Bias=0) { Limb(C,C+FVector2f(.01f,0),R,R,Ramp,Bias); }
		/** Flat polygon with a lit upper edge and a shaded lower one. */
		void Poly(const TArray<FVector2f>& P,const FRamp& R,int32 Tone)
		{
			FVector2f Lo=P[0],Hi=P[0];
			for(const FVector2f& Q:P) { Lo.X=FMath::Min(Lo.X,Q.X); Lo.Y=FMath::Min(Lo.Y,Q.Y); Hi.X=FMath::Max(Hi.X,Q.X); Hi.Y=FMath::Max(Hi.Y,Q.Y); }
			auto Inside=[&](FVector2f Q)
			{
				bool bIn=false;
				for(int32 I=0,J=P.Num()-1;I<P.Num();J=I++)
					if((P[I].Y>Q.Y)!=(P[J].Y>Q.Y)&&Q.X<(P[J].X-P[I].X)*(Q.Y-P[I].Y)/(P[J].Y-P[I].Y)+P[I].X) bIn=!bIn;
				return bIn;
			};
			Fill(Lo.X,Lo.Y,Hi.X,Hi.Y,[&](int32 X,int32 Y,FVector2f Q)
			{
				if(!Inside(Q)) return;
				int32 T=Tone;
				if(!Inside(Q+FVector2f(0,-1))||!Inside(Q+FVector2f(1,0))) T++;
				else if(!Inside(Q+FVector2f(0,2))||!Inside(Q+FVector2f(-2,0))) T--;
				Set(X,Y,Hex(R.Tone[FMath::Clamp(T,0,4)]));
			});
		}
		/** Cool top rim plus a dark one-pixel outline, so figures read against busy walls. */
		void Finish()
		{
			const FBakeImage Src=*this;
			for(int32 Y=0;Y<H;Y++) for(int32 X=0;X<W;X++)
			{
				const FColor C=Src.Get(X,Y);
				if(C.A)
				{
					if(!Src.Get(X,Y-1).A) Set(X,Y,Mix(C,Hex(0x9ff3e4),.34f));
				}
				else if(Src.Get(X-1,Y).A||Src.Get(X+1,Y).A||Src.Get(X,Y-1).A||Src.Get(X,Y+1).A) Set(X,Y,Hex(0x060a16,235));
			}
		}
	};

	// Hero cloth: coat, lining and legs for each, plus the materials only they carry.
	const FRamp Paper={{0x6a5a4e,0x9a8a78,0xcfc0a8,0xefe4cc,0xfffaf0}}, Leaf={{0x173a2a,0x24603c,0x3a9152,0x6cc46a,0xb8f09a}};
	const FRamp Spark={{0x1c4a8a,0x2f8ad0,0x5cd0ff,0xb4f2ff,0xffffff}}, Inky={{0x0b0a18,0x17142e,0x2a2350,0x4a3d86,0x8a78d0}};
	const FRamp Skin1={{0x5a2f2a,0x8f5442,0xc9845f,0xe9b088,0xffd8b4}}, Skin2={{0x2a1716,0x4a2a24,0x744434,0x9c6448,0xc48a64}};
	struct FLook { FRamp Coat, Lining, Legs, Hair, Face; uint32 Eye; };
	const FLook Looks[]={
		// Ren, lantern keeper: ash wool, ember lining.
		{{{0x1a1614,0x332a26,0x54463e,0x7d6a5c,0xa8927e}},{{0x4a1408,0x8a2a0c,0xd0561a,0xff9238,0xffcf7a}},{{0x14161c,0x22262f,0x363d49,0x505a68,0x748090}},{{0x3a2410,0x6a441c,0xa87630,0xd8a850,0xf4d88c}},Skin2,0xffb050},
		// Ione, star navigator: deep navy with brass, copper braid.
		{{{0x0c1430,0x16245a,0x244090,0x3f6cc8,0x84b0f0}},{{0x5a3a10,0x946420,0xd09a38,0xf4cc6c,0xfff0b8}},{{0x1a1a2a,0x2c2c44,0x444664,0x646a8c,0x9098b8}},{{0x4a1a0c,0x842e12,0xc4521e,0xec8040,0xffb880}},Skin1,0xbfe4ff},
		// Verrine, conductor: bottle-green tails, ivory waistcoat.
		{{{0x08201c,0x0f3a32,0x19604f,0x2f927a,0x6cd0b0}},{{0x7a6a54,0xa89878,0xd4c8a4,0xf0e8cc,0xffffff}},{{0x141218,0x26222e,0x3c3648,0x585068,0x807894}},{{0x0a2e30,0x105254,0x1c8480,0x44bcae,0x98ecd8}},Skin1,0xffe08a},
		// Tessho, fan duelist: paper white over leaf green.
		{{{0x5a5248,0x8c8270,0xc4b89e,0xe8dfc8,0xffffff}},{{0x173a2a,0x24603c,0x3a9152,0x6cc46a,0xb8f09a}},{{0x18302a,0x244a3c,0x386c54,0x549474,0x84c09c}},{{0x141414,0x24221f,0x3a3630,0x5a544a,0x8a8272}},Skin1,0x9af07a},
		// Juno, storm courier: plum flight jacket, sky scarf.
		{{{0x2a0c2c,0x4c1850,0x7c2c7c,0xb04eaa,0xe48cd8}},{{0x1c4a8a,0x2f8ad0,0x5cd0ff,0xb4f2ff,0xffffff}},{{0x1c2430,0x2e3c4e,0x465a72,0x66809c,0x98b4cc}},{{0x103a5a,0x1a628c,0x30a0cc,0x70d8f0,0xc4f8ff}},Skin2,0xa8f4ff},
		// Sable, ink painter: rose smock spattered with ink.
		{{{0x4a1428,0x7c2440,0xb43e5e,0xe06c84,0xffaeb8}},{{0x0b0a18,0x17142e,0x2a2350,0x4a3d86,0x8a78d0}},{{0x16141e,0x282434,0x3e384e,0x5c5470,0x847a9c}},{{0x0b0a18,0x17142e,0x2a2350,0x4a3d86,0x8a78d0}},Skin2,0xe0c8ff},
	};

	/** Joint angles in degrees: 0 hangs down, 90 points forward, 180 up. */
	struct FPose
	{
		float T=0, Lean=0, Head=0, AF1=0, AF2=0, AB1=0, AB2=0, LF1=0, LF2=0, LB1=0, LB2=0, Weapon=0, Lift=0, Cloth=0, Spin=0;
	};
	FPose Blend(const FPose& A,const FPose& B,float K)
	{
		FPose R;
		const float* PA=&A.T; const float* PB=&B.T; float* PR=&R.T;
		for(int32 I=0;I<int32(sizeof(FPose)/sizeof(float));I++) PR[I]=FMath::Lerp(PA[I],PB[I],K);
		return R;
	}

	struct FBody
	{
		int32 CanvasW=132, CanvasH=104;
		float Thigh=9, Shin=9.5f, Torso=13, Arm=7, Fore=7, HeadR=4.6f, Limb=2.3f, Chest=4.6f, Waist=3.2f;
	};
	const FBody Bodies[]={
		{}, {132,104, 9.6f,10,13.5f,7,7,4.5f,2.0f,4.2f,2.8f}, {132,104, 9.6f,10,14,7,7,4.4f,2.0f,4.2f,2.8f}, {132,104, 9.4f,9.8f,13.5f,7.4f,7.4f,4.6f,2.4f,5.2f,3.8f}, {132,104, 8.4f,9,12,7,7.4f,4.7f,2.3f,4.6f,3.2f}, {132,104, 9,9.5f,13,7,7,4.6f,2.1f,4.4f,3.4f},	// heroes
		{132,104, 8,9,13,9,10,4.4f,2.1f,5.0f,3.2f},		// thrall: long arms, hunched
		{132,104, 9,9,15,7,7,4.6f,2.0f,4.4f,4.0f},		// seer: robed
		{132,104, 8,8,14,7,7,4.6f,3.3f,6.8f,5.2f},		// bulwark: broad
		{220,176, 15,16,25,14,14,7.2f,5.0f,11.5f,8.0f},	// warden
	};

	FPose RunPose(float Phase,float Stride,float Lean)
	{
		const float A=Phase*2*PI;
		auto Leg=[&](float Q,float& Up,float& Low)
		{
			Up=10+Stride*FMath::Sin(Q);
			Low=Up-12-68*FMath::Square(FMath::Max(0.f,FMath::Cos(Q)));
		};
		FPose P;
		Leg(A,P.LF1,P.LF2);
		Leg(A+PI,P.LB1,P.LB2);
		P.Lean=Lean; P.Head=8;
		P.AF1=-42*FMath::Sin(A)-6; P.AF2=P.AF1+62;
		P.AB1=42*FMath::Sin(A)-6; P.AB2=P.AB1+62;
		P.Weapon=-68+10*FMath::Sin(A);
		P.Lift=2.4f*FMath::Abs(FMath::Cos(A));
		P.Cloth=-62+9*FMath::Sin(2*A);
		return P;
	}

	FPose KeyPose(const TArray<FPose>& Keys,float T)
	{
		for(int32 I=1;I<Keys.Num();I++)
			if(T<=Keys[I].T)
			{
				float K=(T-Keys[I-1].T)/FMath::Max(.001f,Keys[I].T-Keys[I-1].T);
				K=1-FMath::Square(1-K);
				return Blend(Keys[I-1],Keys[I],K);
			}
		return Keys.Last();
	}

	FPose GetPose(ESpireSkin Skin,ESpireClip Clip,float T)
	{
		const bool bHero=int32(Skin)<SpireHeroCount;
		const bool bAxe=Skin==ESpireSkin::Sable;
		const float Breath=FMath::Sin(T*2*PI);
		//              T   Lean Head AF1  AF2  AB1  AB2  LF1  LF2  LB1  LB2  Wpn Lift Cloth Spin
		FPose Rest=   { 0,   8,   4,  18,  62, -24,  20,  26,  -2, -20, -34,  64,  0, -16, 0};
		if(bAxe) Rest={ 0,   8,   4,  30, 100,  10,  84,  26,  -2, -20, -34, 205,  0, -16, 0};
		if(Skin==ESpireSkin::Thrall)  Rest={0,34,-14, 12, 48,-10, 30,38,-14,-14,-42, 60,0,-20,0};
		if(Skin==ESpireSkin::Seer)    Rest={0, 6,  2, 48,112, 14, 60,10,  0,-10,-14,178,0,-18,0};
		if(Skin==ESpireSkin::Bulwark) Rest={0,10,  2, 26, 78, 40, 92,24, -2,-22,-32,150,0,-12,0};
		if(Skin==ESpireSkin::Warden)  Rest={0,16,  0, 26, 58,-18, 22,28, -6,-24,-38, 28,0,-20,0};

		switch(Clip)
		{
		case ESpireClip::Idle:
			Rest.Lean+=Breath*2; Rest.AF1+=Breath*3; Rest.AB1-=Breath*3; Rest.Weapon+=Breath*3; Rest.Cloth+=Breath*6;
			Rest.LF2-=2+Breath*3; Rest.LF1+=2+Breath*2;
			return Rest;
		case ESpireClip::Run:
		{
			FPose P=bHero?RunPose(T,52,24):RunPose(T,Skin==ESpireSkin::Thrall?44.f:28.f,Rest.Lean+6);
			if(bAxe) P.Weapon=-110;
			if(!bHero)
			{
				P.Weapon=Rest.Weapon; P.Cloth=-34;
				if(Skin!=ESpireSkin::Thrall) { P.AF1=Rest.AF1; P.AF2=Rest.AF2; P.AB1=Rest.AB1; P.AB2=Rest.AB2; }
			}
			return P;
		}
		case ESpireClip::Jump: return {0,14,-6,-30,40,120,150, 78,-8,-12,-62,-60,0,8,0};
		case ESpireClip::Fall: return {0, 4,14,110,140,-100,-130, 42,-10,-26,-50,40,0,-128+Breath*8,0};
		case ESpireClip::Roll: return {0,64,40,70,130,60,120,118,-6,100,-30,-40,2,-40,-400*T};
		case ESpireClip::Dash: return {0,52,-30,96,92,-70,-90, 74,14,-58,-78,92,0,-84,0};
		case ESpireClip::Dive: return {0,18,30,150,30,140,40, 60,-60,40,-80,14,0,-150,-360*T};
		case ESpireClip::Guard: return {0,-6,6,84,150,60,110,34,-6,-30,-46,186,0,-10,0};
		case ESpireClip::Hurt: return {0,-24,-20,60,96,-50,-80,34,4,-2,-26,-20,0,30,0};
		case ESpireClip::Shoot:
			return KeyPose({{0,-6,4,92,90,40,100,34,-4,-28,-40,180,0,-14,0},{.25f,-12,0,92,90,-50,86,38,-4,-34,-44,180,0,20,0},{1,4,4,60,80,-20,20,28,-2,-22,-34,165,0,-14,0}},T);
		case ESpireClip::Throw:
			return KeyPose({{0,-12,0,190,215,60,90,30,-4,-34,-48,-30,0,-10,0},{.25f,30,6,96,92,-60,-40,56,2,-40,-60,60,0,-60,0},{.55f,34,8,40,30,-60,-30,56,2,-40,-60,30,0,-40,0},{1,8,4,18,62,-24,20,26,-2,-20,-34,64,0,-16,0}},T);
		case ESpireClip::SlashA:
			if(bAxe) return KeyPose({{0,-14,-8,186,210,170,200,30,-4,-34,-52,236,0,20,0},{.2f,34,10,76,70,70,66,60,4,-44,-66,72,0,-70,0},{.6f,40,12,44,34,40,34,62,4,-46,-66,26,0,-40,0},{1,8,4,30,100,10,84,26,-2,-20,-34,205,0,-16,0}},T);
			return KeyPose({{0,-4,-4,170,205,-20,40,30,-4,-30,-46,232,0,10,0},{.18f,26,6,96,92,-50,-30,56,2,-42,-62,88,0,-64,0},{.55f,30,8,34,20,-56,-30,56,2,-42,-62,12,0,-44,0},{1,8,4,18,62,-24,20,26,-2,-20,-34,64,0,-16,0}},T);
		case ESpireClip::SlashB:
			if(bAxe) return KeyPose({{0,30,8,10,0,0,-10,50,0,-40,-58,-60,0,-40,0},{.2f,10,-4,92,96,80,90,52,2,-40,-60,96,0,-70,0},{.6f,-10,-10,160,176,150,170,40,0,-34,-52,190,0,-90,0},{1,8,4,30,100,10,84,26,-2,-20,-34,205,0,-16,0}},T);
			return KeyPose({{0,28,8,-10,-20,20,60,50,0,-40,-58,-70,0,-30,0},{.18f,16,0,84,88,-40,-60,52,2,-40,-60,92,0,-70,0},{.55f,-4,-10,150,168,-40,-70,44,0,-36,-54,176,0,-96,0},{1,8,4,18,62,-24,20,26,-2,-20,-34,64,0,-16,0}},T);
		case ESpireClip::SlashC:
			return KeyPose({{0,-18,-10,176,196,160,190,24,-8,-28,-50,214,3,30,0},{.2f,44,14,84,78,60,70,72,6,-50,-72,80,0,-110,0},{.65f,50,16,52,40,30,30,74,6,-52,-72,36,0,-60,0},{1,8,4,bAxe?30.f:18.f,bAxe?100.f:62.f,-24,20,26,-2,-20,-34,bAxe?205.f:64.f,0,-16,0}},T);
		case ESpireClip::Windup:
		{
			FPose P=Rest;
			P.T=1; P.Lean=Rest.Lean-24; P.Head=-8; P.AF1=168; P.AF2=206; P.Weapon=228; P.AB1=-40; P.AB2=0; P.LB1=-34; P.LB2=-50; P.LF1=24;
			if(Skin==ESpireSkin::Thrall) { P.AB1=150; P.AB2=190; }
			if(Skin==ESpireSkin::Seer) { P.AF1=120; P.AF2=160; P.Weapon=182; P.AB1=110; P.AB2=150; }
			if(Skin==ESpireSkin::Bulwark) { P.AB1=20; P.AB2=70; }
			Rest.T=0;
			FPose Q=KeyPose({Rest,P},FMath::Min(1.f,T*1.6f));
			Q.Lean+=T>.6f?FMath::Sin(T*60)*1.5f:0;
			return Q;
		}
		case ESpireClip::Strike:
		{
			FPose A=Rest, B=Rest, C=Rest;
			A.T=0; A.Lean=Rest.Lean+26; A.AF1=86; A.AF2=80; A.Weapon=76; A.AB1=60; A.AB2=60; A.LF1=58; A.LF2=2; A.LB1=-44; A.LB2=-64; A.Cloth=-70;
			B=A; B.T=.5f; B.AF1=48; B.AF2=34; B.Weapon=30; B.AB1=30; B.AB2=20;
			if(Skin==ESpireSkin::Seer) { A.Weapon=110; B.Weapon=130; A.Lean=B.Lean=18; }
			C.T=1;
			return KeyPose({A,B,C},T);
		}
		default: return Rest;
		}
	}

	FVector2f Dir(float Degrees)
	{
		const float R=FMath::DegreesToRadians(Degrees);
		return FVector2f(FMath::Sin(R),FMath::Cos(R));
	}

	void DrawWeapon(FBakeImage& I,ESpireSkin Skin,FVector2f Hand,FVector2f D,FSpireFrame& Out)
	{
		const FVector2f N(D.Y,-D.X);
		auto At=[&](float Along,float Side){ return Hand+D*Along+N*Side; };
		switch(Skin)
		{
		case ESpireSkin::Ren:
			// Hook-sickle; the off hand gets its own in DrawActor.
			I.Limb(At(-4,0),At(9,0),1.1f,1.1f,Wood,1);
			I.Poly({At(8,-1.5f),At(15,-2),At(21,2),At(22,9),At(18,15),At(18.5f,8),At(15,3),At(8,2)},Steel,2);
			I.Disc(At(8,0),1.8f,Rust,2);
			Out.Tip=At(20,10);
			break;
		case ESpireSkin::Ione:
		{
			FVector2f Last=At(5+8,0);
			for(int32 K=1;K<=16;K++)
			{
				const float A=K/16.f*2*PI;
				const FVector2f Next=At(5+8*FMath::Cos(A),8*FMath::Sin(A));
				I.Limb(Last,Next,1.1f,1.1f,Brass,K<9?2:0);
				Last=Next;
			}
			Out.Tip=At(13,0);
			break;
		}
		case ESpireSkin::Verrine:
			I.Limb(At(-3,0),At(1,0),1.5f,1.2f,Wood,1);
			I.Limb(At(1,0),At(19,0),.9f,.6f,Bone,2);
			Out.Tip=At(19,0);
			break;
		case ESpireSkin::Tessho:
			// A folding fan as tall as its owner's torso.
			for(int32 K=-3;K<=3;K++)
			{
				const float A0=(K-.5f)*.27f, A1=(K+.5f)*.27f;
				I.Poly({At(4,0),At(26*FMath::Cos(A0),26*FMath::Sin(A0)),At(28*FMath::Cos((A0+A1)/2),28*FMath::Sin((A0+A1)/2)),At(26*FMath::Cos(A1),26*FMath::Sin(A1))},K%2?Paper:Leaf,K%2?2:1);
			}
			I.Limb(At(-3,0),At(6,0),1.5f,1.5f,Leather);
			Out.Tip=At(27,0);
			break;
		case ESpireSkin::Juno:
			I.Limb(At(-1,0),At(5,0),4.0f,4.6f,Iron,1);
			I.Limb(At(-3,-3),At(-3,3),1.5f,1.5f,Brass,2);
			I.Disc(At(5,0),1.8f,Spark,2);
			Out.Tip=At(8,0);
			break;
		case ESpireSkin::Sable:
			I.Limb(At(-14,0),At(22,0),1.2f,1.2f,Rust,1);
			I.Limb(At(20,0),At(24,0),2.2f,2.4f,Brass);
			I.Poly({At(24,-3),At(30,-4.4f),At(39,.8f),At(30,3.8f),At(24,3)},Inky,2);
			Out.Tip=At(37,0);
			break;
		case ESpireSkin::Seer:
			I.Limb(At(-20,0),At(17,0),1.1f,1.1f,Wood,1);
			I.Limb(At(17,-3.5f),At(23,-4),1.2f,.7f,Brass);
			I.Limb(At(17,3.5f),At(23,4),1.2f,.7f,Brass);
			I.Limb(At(17,-3.5f),At(17,3.5f),1.2f,1.2f,Brass);
			I.Disc(At(22,0),2.8f,Robe,2);
			Out.Tip=At(22,0);
			break;
		case ESpireSkin::Bulwark:
			I.Limb(At(-4,0),At(17,0),1.3f,1.3f,Wood,1);
			I.Disc(At(19,0),4.4f,Iron,1);
			I.Limb(At(19,-7),At(19,7),1.f,1.f,Iron,1);
			I.Limb(At(19,0),At(26,0),1.2f,.6f,Iron,1);
			Out.Tip=At(22,0);
			break;
		case ESpireSkin::Warden:
			I.Limb(At(-9,0),At(3,0),1.8f,1.8f,Leather);
			I.Poly({At(5,-4),At(36,-5.5f),At(50,-3.5f),At(57,0),At(50,3.5f),At(36,5.5f),At(5,4)},Steel,1);
			I.Limb(At(7,0),At(47,0),1.1f,.8f,Blood,2);
			I.Limb(At(4,-9),At(4,9),2.2f,2.2f,Brass);
			I.Disc(At(-10,0),2.8f,Brass);
			Out.Tip=At(54,0);
			break;
		default: break;
		}
	}

	FSpireFrame DrawActor(FBakeImage& I,ESpireSkin Skin,const FPose& P)
	{
		FSpireFrame Out;
		const FBody& B=Bodies[int32(Skin)];
		const bool bHero=int32(Skin)<SpireHeroCount, bBig=Skin==ESpireSkin::Warden;
		const float Ground=I.H-22, CX=I.W*.5f;

		// Plant the lowest foot, then hang everything else off the hip.
		const FVector2f KneeF=Dir(P.LF1)*B.Thigh, FootF=KneeF+Dir(P.LF2)*B.Shin;
		const FVector2f KneeB=Dir(P.LB1)*B.Thigh, FootB=KneeB+Dir(P.LB2)*B.Shin;
		const FVector2f Hip(CX,Ground-B.Limb-FMath::Max(FootF.Y,FootB.Y)-P.Lift);
		const FVector2f Pivot=Hip+FVector2f(0,-B.Torso*.35f);
		const float SR=FMath::DegreesToRadians(P.Spin), SC=FMath::Cos(SR), SS=FMath::Sin(SR);
		auto M=[&](FVector2f Q){ Q-=Pivot; return Pivot+FVector2f(Q.X*SC+Q.Y*SS,-Q.X*SS+Q.Y*SC); };
		auto MD=[&](float Deg){ return Dir(Deg+P.Spin); };

		const FVector2f Up=Dir(180-P.Lean);
		const FVector2f Neck=Hip+Up*B.Torso;
		const FVector2f Shoulder=Hip+Up*(B.Torso*.84f);
		const FVector2f Front(-Up.Y,Up.X);
		const FVector2f Skull=Neck+Dir(180-P.Lean*.4f-P.Head)*(B.HeadR*1.02f)+FVector2f(bHero?.8f:1.6f,0);
		const FVector2f ElbF=Shoulder+Dir(P.AF1)*B.Arm, HandF=ElbF+Dir(P.AF2)*B.Fore;
		const FVector2f ElbB=Shoulder+Dir(P.AB1)*B.Arm, HandB=ElbB+Dir(P.AB2)*B.Fore;

		const FLook& Look=Looks[bHero?int32(Skin):0];
		const FRamp& Legs=bHero?Look.Legs:Skin==ESpireSkin::Thrall?Flesh:Skin==ESpireSkin::Seer?Robe:Iron;
		const FRamp& Arms=bHero?Look.Coat:Skin==ESpireSkin::Thrall?Flesh:Skin==ESpireSkin::Seer?Robe:Iron;
		const FRamp& Core=bHero?Look.Coat:Skin==ESpireSkin::Thrall?Rust:Skin==ESpireSkin::Seer?Robe:Skin==ESpireSkin::Bulwark?Rust:Iron;
		const float R=B.Limb;

		// Cape and coat tails behind everything.
		auto Tail=[&](float Angle,float Len,float Wide,const FRamp& Ramp,int32 Tone)
		{
			const FVector2f Root=Hip+Up*(bHero?2.f:B.Torso*.8f), D=Dir(Angle), S(D.Y,-D.X);
			I.Poly({M(Root+S*Wide*.5f),M(Root+D*Len*.55f+S*Wide*.8f),M(Root+D*Len+S*Wide*.55f),M(Root+D*Len*.86f),M(Root+D*Len*1.04f-S*Wide*.35f),M(Root+D*Len*.5f-S*Wide*.5f),M(Root-S*Wide*.5f)},Ramp,Tone);
		};
		if(bHero) { Tail(P.Cloth-12,Skin==ESpireSkin::Juno?8.f:Skin==ESpireSkin::Verrine?19.f:15.f,Skin==ESpireSkin::Tessho?8.f:6.f,Look.Lining,1); }
		if(bBig) Tail(P.Cloth*.8f-6,42,17,Blood,1);
		if(Skin==ESpireSkin::Bulwark) Tail(P.Cloth-4,20,9,Blood,1);

		// Back arm and leg, a step darker.
		if(Skin!=ESpireSkin::Bulwark)
		{
			I.Limb(M(Shoulder),M(ElbB),R*1.05f,R*.9f,Arms,-1);
			I.Limb(M(ElbB),M(HandB),R*.9f,R*.75f,bHero?Look.Lining:Arms,-1);
			if(Skin==ESpireSkin::Ren||Skin==ESpireSkin::Juno||Skin==ESpireSkin::Ione) { FSpireFrame Spare; DrawWeapon(I,Skin,M(HandB),MD(Skin==ESpireSkin::Juno?P.AB2:P.Weapon-24),Spare); }
			if(Skin==ESpireSkin::Thrall)
			{
				const FVector2f D=MD(P.AB2+14), S(D.Y,-D.X), H=M(HandB);
				I.Poly({H-S*1.8f,H+D*15,H+S*1.8f},Bone,1);
			}
		}
		if(Skin!=ESpireSkin::Seer)
		{
			I.Limb(M(Hip),M(Hip+KneeB),R*1.25f,R,Legs,-1);
			I.Limb(M(Hip+KneeB),M(Hip+FootB),R,R*.8f,Legs,-1);
			I.Limb(M(Hip+FootB),M(Hip+FootB+FVector2f(R*1.4f,.2f)),R*.9f,R*.7f,bHero?Look.Lining:Iron,-1);
			I.Limb(M(Hip),M(Hip+KneeF),R*1.35f,R*1.05f,Legs);
			I.Limb(M(Hip+KneeF),M(Hip+FootF),R*1.1f,R*.85f,Legs);
			I.Limb(M(Hip+FootF),M(Hip+FootF+FVector2f(R*1.5f,.2f)),R*.95f,R*.75f,bHero?Look.Lining:Iron);
			if(bHero||bBig||Skin==ESpireSkin::Bulwark) I.Disc(M(Hip+KneeF),R*1.05f,bHero?Look.Coat:Brass,bHero?1:0);
		}
		else
		{
			// A robe that sways instead of legs.
			const float Sway=P.Cloth*.12f;
			I.Poly({M(Hip+FVector2f(-4,-3)),M(Hip+FVector2f(4,-3)),M(FVector2f(CX+7,Ground-5)),M(FVector2f(CX+9+Sway,Ground)),M(FVector2f(CX+4+Sway,Ground-3)),
				M(FVector2f(CX+Sway,Ground+1)),M(FVector2f(CX-4+Sway,Ground-3)),M(FVector2f(CX-9+Sway,Ground)),M(FVector2f(CX-7,Ground-6))},Robe,1);
			I.Poly({M(Hip+FVector2f(0,-3)),M(Hip+FVector2f(3,-3)),M(FVector2f(CX+4+Sway,Ground-4)),M(FVector2f(CX+1+Sway,Ground-2))},Brass,1);
		}

		// Torso.
		I.Limb(M(Hip),M(Shoulder),B.Waist,B.Chest,Core);
		if(bHero)
		{
			I.Limb(M(Hip+Front*2.6f),M(Shoulder+Front*2.4f),1.f,1.f,Look.Lining,1);
			I.Limb(M(Hip-Front*3.f),M(Hip+Front*3.f),1.2f,1.2f,Brass);
			if(Skin!=ESpireSkin::Juno) Tail(P.Cloth+16,Skin==ESpireSkin::Verrine?17.f:13.f,5,Look.Coat,1);
		}
		if(Skin==ESpireSkin::Thrall)
		{
			for(int32 K=0;K<3;K++) I.Limb(M(Hip+Up*(4.f+K*3)+Front*1.f),M(Hip+Up*(4.4f+K*3)+Front*4.4f),.7f,.7f,Bone,-1);
			for(int32 K=0;K<4;K++) { const FVector2f Q=Hip+Up*(4.f+K*3)-Front*4.f; I.Poly({M(Q-Up*1.4f),M(Q-Front*5.f+Up*1.5f),M(Q+Up*1.4f)},Bone,1); }
		}
		if(bBig)
		{
			I.Limb(M(Hip+Up*6+Front*3.f),M(Hip+Up*18+Front*5.f),1.4f,2.2f,Blood,2);
			I.Limb(M(Hip-Front*8.f),M(Hip+Front*8.f),2.2f,2.2f,Brass);
			I.Disc(M(Hip+Front*4.f),3.2f,Blood,2);
		}
		if(Skin==ESpireSkin::Seer) I.Limb(M(Hip+Front*2.5f),M(Shoulder+Front*3.f),.9f,.9f,Brass);

		// Head.
		Out.Neck=M(Neck-Front*1.5f);
		const FVector2f H=M(Skull);
		const float FaceA=90-P.Head*.7f-P.Lean*.25f;
		const FVector2f F=MD(FaceA), U(F.Y,-F.X);
		if(bHero)
		{
			const FRamp& Hair=Look.Hair;
			// Whatever trails behind the head goes first.
			if(Skin==ESpireSkin::Ione) for(int32 K=0;K<6;K++) { const FVector2f D=Dir(P.Cloth*.6f-14-K*3.f); I.Disc(H-F*3.4f+D*(3.f+K*4.2f),2.7f-K*.25f,Hair,K%2?1:0); if(K==5) I.Disc(H-F*3.4f+D*(5.f+K*4.2f),1.4f,Brass,2); }
			if(Skin==ESpireSkin::Tessho) I.Limb(H-F*2.f+U*4.f,H-F*8.f+U*6.f,1.8f,.7f,Hair,1);
			if(Skin==ESpireSkin::Sable) { I.Disc(H-F*3.4f+U*4.6f,3.7f,Hair,1); I.Limb(H-F*9.f+U*8.f,H+F*1.f+U*2.f,.8f,.8f,Rust,2); I.Disc(H-F*9.f+U*8.f,1.5f,Paper,2); }
			I.Disc(H,B.HeadR,Hair,0);
			I.Limb(H+F*1.2f+U*.4f,H+F*1.8f-U*2.2f,3.2f,2.1f,Look.Face,1);
			if(Skin==ESpireSkin::Ren)
			{
				// Broad woven hat with an ember band; the face stays in its shade.
				I.Disc(H+F*1.6f-U*.2f,2.8f,{{0x140c0a,0x140c0a,0x1c1210,0x261814,0x33201a}});
				I.Poly({H+U*1.6f-F*9.5f,H+U*8.6f-F*.5f,H+U*9.f+F*.8f,H+U*1.6f+F*9.5f,H+U*.4f},Hair,1);
				I.Limb(H+U*3.4f-F*5.f,H+U*3.4f+F*5.f,.9f,.9f,Look.Lining,2);
			}
			if(Skin==ESpireSkin::Ione) { I.Limb(H+U*3.4f-F*1.f,H+U*2.6f+F*3.f,2.3f,1.6f,Hair,1); I.Limb(H+U*1.6f-F*4.f,H+U*1.9f+F*4.f,.8f,.8f,Brass,2); }
			if(Skin==ESpireSkin::Verrine)
			{
				I.Poly({H+U*4.8f+F*2.6f,H+U*4.6f-F*3.6f,H-U*3.2f-F*5.8f,H-U*3.8f-F*1.8f,H+U*.6f-F*.8f,H+U*1.8f+F*4.f},Hair,1);
				I.Limb(H+U*3.6f-F*3.f,H+U*9.f-F*7.5f,1.3f,.4f,Paper,2);
			}
			if(Skin==ESpireSkin::Tessho)
			{
				I.Limb(H+U*3.f-F*2.f,H+U*2.6f+F*2.8f,2.f,1.5f,Hair,1);
				I.Poly({H+U*2.4f-F*4.4f,H+U*9.6f-F*1.f,H+U*2.6f+F*4.2f},Paper,2);
				I.Limb(H+U*2.6f-F*4.4f,H+U*2.6f+F*4.4f,.8f,.8f,Leaf,2);
			}
			if(Skin==ESpireSkin::Juno)
			{
				I.Poly({H+U*2.f-F*5.4f,H+U*6.f-F*2.f,H+U*5.6f+F*2.4f,H+U*2.4f+F*4.6f},Look.Coat,2);
				I.Limb(H+U*2.2f+F*2.f,H+U*2.f+F*7.f,1.f,.7f,Look.Coat,1);
				for(int32 K=0;K<3;K++) I.Poly({H-F*2.4f+U*(1.8f-K*2.2f),H-F*(8.6f-K)-U*(K*2.4f-1.4f),H-F*2.4f-U*(K*2.2f)},Hair,2);
				I.Limb(H+U*1.2f-F*3.6f,H+U*1.2f+F*3.4f,1.2f,1.2f,Brass,1);
			}
			if(Skin==ESpireSkin::Sable) { I.Limb(H+U*3.6f-F*2.6f,H+U*2.f+F*3.4f,2.f,1.3f,Hair,1); I.Disc(H-U*2.2f+F*2.4f,.7f,Inky,2); }
			Out.Eye=H+F*3.f-U*.6f;
			I.Set(FMath::FloorToInt(Out.Eye.X),FMath::FloorToInt(Out.Eye.Y),Hex(Look.Eye));
		}
		else if(Skin==ESpireSkin::Seer)
		{
			const FRamp& Hood=Robe;
			I.Disc(H,B.HeadR,Hood);
			I.Poly({H+U*4.6f+F*1.f,H+U*5.2f-F*3.f,H+U*1.5f-F*8.4f,H-U*3.f-F*4.6f,H-U*3.6f+F*.5f},Hood,2);
			I.Disc(H+F*1.9f-U*.6f,2.9f,{{0x05060f,0x05060f,0x080a16,0x0b0f1e,0x10182b}});
			Out.Eye=H+F*2.8f-U*.2f;
			const FColor Eye=Hex(0xf0b8ff);
			I.Set(FMath::FloorToInt(Out.Eye.X),FMath::FloorToInt(Out.Eye.Y),Eye);
			I.Set(FMath::FloorToInt(Out.Eye.X)-1,FMath::FloorToInt(Out.Eye.Y),Eye);
		}
		else
		{
			const FRamp& Mask=Skin==ESpireSkin::Thrall?Bone:Iron;
			const float K=B.HeadR/4.6f;
			I.Disc(H,B.HeadR,Mask);
			I.Limb(H+F*1.5f*K-U*2.f*K,H+F*2.4f*K-U*3.6f*K,2.2f*K,1.6f*K,Mask);
			auto Horn=[&](float Back,int32 Tone)
			{
				const FVector2f Q=H+U*2.6f*K-F*Back*K;
				I.Poly({Q-F*1.6f*K,Q+U*4.f*K-F*3.6f*K,Q+U*9.f*K-F*2.4f*K,Q+U*4.4f*K-F*.4f*K,Q+F*1.4f*K},Skin==ESpireSkin::Bulwark?Brass:Bone,Tone);
			};
			Horn(2.6f,1); if(Skin!=ESpireSkin::Bulwark) Horn(-1.2f,2);
			if(Skin!=ESpireSkin::Thrall)
			{
				I.Limb(H+F*1.f*K+U*.2f*K,H+F*4.6f*K+U*.2f*K,1.f*K,1.f*K,{{0x05060f,0x05060f,0x05060f,0x0a0c16,0x0a0c16}});
				I.Limb(H+U*4.2f*K-F*2.f*K,H+U*3.f*K+F*3.f*K,1.f*K,.8f*K,Brass);
			}
			Out.Eye=H+F*2.6f*K+U*.2f*K;
			for(int32 Q=0;Q<(bBig?3:2);Q++) I.Set(FMath::FloorToInt(Out.Eye.X)-Q,FMath::FloorToInt(Out.Eye.Y),Hex(0xffd06a));
		}

		// Weapon, then the arm holding it.
		const FVector2f Hand=M(HandF);
		Out.Hand=Hand; Out.Tip=Hand;
		DrawWeapon(I,Skin,Hand,MD(P.Weapon),Out);
		I.Limb(M(Shoulder),M(ElbF),R*1.15f,R*.95f,Arms);
		I.Limb(M(ElbF),Hand,R*.95f,R*.8f,bHero?Look.Lining:Arms);
		if(Skin!=ESpireSkin::Juno) I.Disc(Hand,R*.8f,bHero?Look.Face:Skin==ESpireSkin::Thrall?Flesh:Iron,1);
		if(bHero) I.Disc(M(Shoulder+Up*.6f),R*1.35f,Look.Lining,1);
		if(Skin==ESpireSkin::Ren)
		{
			// The lantern on the belt.
			const FVector2f L=M(Hip-Front*4.5f)+FVector2f(0,4);
			I.Box(FMath::FloorToInt(L.X)-2,FMath::FloorToInt(L.Y)-2,5,6,Hex(0xff9238)); I.Box(FMath::FloorToInt(L.X)-1,FMath::FloorToInt(L.Y)-1,3,3,Hex(0xfff0b0)); I.Limb(L+FVector2f(-2.5f,-3),L+FVector2f(2.5f,-3),.8f,.8f,Brass);
		}
		if(Skin==ESpireSkin::Sable) { I.Disc(M(Hip+Up*4+Front*3),1.3f,Inky,2); I.Disc(M(Hip+Up*9+Front*1),.9f,Inky,2); }
		if(bBig)
		{
			I.Disc(M(Shoulder+Up*2.f),R*1.9f,Iron,1);
			const FVector2f Q=Shoulder+Up*7.f;
			I.Poly({M(Q-Front*4.f),M(Q+Up*9.f-Front*3.f),M(Q+Front*2.f)},Bone,2);
			I.Limb(M(Shoulder-Front*8.f),M(Shoulder+Front*8.f),1.4f,1.4f,Brass);
		}
		if(Skin==ESpireSkin::Bulwark)
		{
			I.Disc(M(Shoulder+Up*1.f),R*1.5f,Iron,1);
			// Tower shield, carried on the leading side.
			const FVector2f S=M(HandB)+FVector2f(5,-1);
			I.Poly({S+FVector2f(-4,-17),S+FVector2f(3,-19),S+FVector2f(6,-14),S+FVector2f(6,11),S+FVector2f(2,18),S+FVector2f(-4,14)},Iron,2);
			I.Poly({S+FVector2f(-1,-13),S+FVector2f(3,-14),S+FVector2f(3,9),S+FVector2f(1,13),S+FVector2f(-1,10)},Rust,2);
			I.Disc(S+FVector2f(2,-2),2.6f,Brass,1);
		}
		if(Skin==ESpireSkin::Thrall)
		{
			const FVector2f D=MD(P.AF2+14), S(D.Y,-D.X);
			I.Poly({Hand-S*2.2f,Hand+D*10-S*1.8f,Hand+D*19+S*2.f,Hand+D*9+S*1.6f,Hand+S*2.f},Bone,2);
			Out.Tip=Hand+D*18;
		}
		I.Finish();

		const FVector2f Origin(CX,Ground);
		Out.Eye-=Origin; Out.Neck-=Origin; Out.Hand-=Origin; Out.Tip-=Origin;
		return Out;
	}

	// Classic 5x7 column font, space to Z.
	const uint8 Font[][5]={
		{0,0,0,0,0},{0,0,0x5f,0,0},{0,7,0,7,0},{0x14,0x7f,0x14,0x7f,0x14},{0x24,0x2a,0x7f,0x2a,0x12},{0x23,0x13,8,0x64,0x62},{0x36,0x49,0x55,0x22,0x50},{0,5,3,0,0},
		{0,0x1c,0x22,0x41,0},{0,0x41,0x22,0x1c,0},{0x14,8,0x3e,8,0x14},{8,8,0x3e,8,8},{0,0x50,0x30,0,0},{8,8,8,8,8},{0,0x60,0x60,0,0},{0x20,0x10,8,4,2},
		{0x3e,0x51,0x49,0x45,0x3e},{0,0x42,0x7f,0x40,0},{0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4b,0x31},{0x18,0x14,0x12,0x7f,0x10},{0x27,0x45,0x45,0x45,0x39},{0x3c,0x4a,0x49,0x49,0x30},{1,0x71,9,5,3},
		{0x36,0x49,0x49,0x49,0x36},{6,0x49,0x49,0x29,0x1e},{0,0x36,0x36,0,0},{0,0x56,0x36,0,0},{8,0x14,0x22,0x41,0},{0x14,0x14,0x14,0x14,0x14},{0,0x41,0x22,0x14,8},{2,1,0x51,9,6},
		{0x32,0x49,0x79,0x41,0x3e},{0x7e,0x11,0x11,0x11,0x7e},{0x7f,0x49,0x49,0x49,0x36},{0x3e,0x41,0x41,0x41,0x22},{0x7f,0x41,0x41,0x22,0x1c},{0x7f,0x49,0x49,0x49,0x41},{0x7f,9,9,9,1},{0x3e,0x41,0x49,0x49,0x7a},
		{0x7f,8,8,8,0x7f},{0,0x41,0x7f,0x41,0},{0x20,0x40,0x41,0x3f,1},{0x7f,8,0x14,0x22,0x41},{0x7f,0x40,0x40,0x40,0x40},{0x7f,2,0xc,2,0x7f},{0x7f,4,8,0x10,0x7f},{0x3e,0x41,0x41,0x41,0x3e},
		{0x7f,9,9,9,6},{0x3e,0x41,0x51,0x21,0x5e},{0x7f,9,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},{1,1,0x7f,1,1},{0x3f,0x40,0x40,0x40,0x3f},{0x1f,0x20,0x40,0x20,0x1f},{0x3f,0x40,0x38,0x40,0x3f},
		{0x63,0x14,8,0x14,0x63},{7,8,0x70,8,7},{0x61,0x51,0x49,0x45,0x43}};
}

using namespace SpireBake;

struct FSpireBaker
{
	FSpireArt& Art;

	/** Trims an image to its opaque pixels and copies it into the atlas. */
	FSpireFrame Pack(const FBakeImage& I,FVector2f Origin,FSpireFrame Meta=FSpireFrame(),bool bTrim=true)
	{
		int32 X0=I.W, Y0=I.H, X1=-1, Y1=-1;
		for(int32 Y=0;Y<I.H;Y++) for(int32 X=0;X<I.W;X++)
			if(!bTrim||I.Px[Y*I.W+X].A) { X0=FMath::Min(X0,X); X1=FMath::Max(X1,X); Y0=FMath::Min(Y0,Y); Y1=FMath::Max(Y1,Y); }
		if(X1<X0) return Meta;
		Meta.W=X1-X0+1; Meta.H=Y1-Y0+1;
		if(Art.ShelfX+Meta.W+2>FSpireArt::PixelSize) { Art.ShelfX=1; Art.ShelfY+=Art.ShelfH+2; Art.ShelfH=0; }
		if(!ensureMsgf(Art.ShelfY+Meta.H+1<FSpireArt::PixelSize,TEXT("Spire art atlas is full"))) { Meta.W=Meta.H=0; return Meta; }
		Meta.U=Art.ShelfX; Meta.V=Art.ShelfY;
		Meta.Offset=FVector2f(X0,Y0)-Origin;
		for(int32 Y=0;Y<Meta.H;Y++) for(int32 X=0;X<Meta.W;X++)
			Art.Pixel[(Meta.V+Y)*FSpireArt::PixelSize+Meta.U+X]=I.Px[(Y0+Y)*I.W+X0+X];
		Art.ShelfX+=Meta.W+2;
		Art.ShelfH=FMath::Max(Art.ShelfH,Meta.H);
		return Meta;
	}

	void Actors()
	{
		auto Add=[&](ESpireSkin Skin,ESpireClip Clip,int32 Num,bool bLoop)
		{
			FSpireArt::FClip& C=Art.Clips[int32(Skin)][int32(Clip)];
			C.First=Art.Frames.Num(); C.Num=Num;
			const FBody& B=Bodies[int32(Skin)];
			for(int32 F=0;F<Num;F++)
			{
				FBakeImage I(B.CanvasW,B.CanvasH);
				const float T=Num<2?0.f:float(F)/(bLoop?Num:Num-1);
				const FSpireFrame Meta=DrawActor(I,Skin,GetPose(Skin,Clip,T));
				Art.Frames.Add(Pack(I,FVector2f(B.CanvasW*.5f,B.CanvasH-22),Meta));
			}
		};
		using EC=ESpireClip;
		for(int32 S=0;S<SpireHeroCount;S++)
		{
			const ESpireSkin Skin=ESpireSkin(S);
			Add(Skin,EC::Idle,8,true); Add(Skin,EC::Run,12,true); Add(Skin,EC::Jump,1,false); Add(Skin,EC::Fall,4,true);
			Add(Skin,EC::Roll,10,false); Add(Skin,EC::Dash,1,false); Add(Skin,EC::Dive,8,true); Add(Skin,EC::Guard,1,false);
			Add(Skin,EC::Hurt,1,false); Add(Skin,EC::Throw,8,false);
			Add(Skin,EC::SlashA,9,false); Add(Skin,EC::SlashB,9,false); Add(Skin,EC::SlashC,10,false); Add(Skin,EC::Shoot,7,false);
		}
		for(int32 S=SpireHeroCount;S<int32(ESpireSkin::Count);S++)
		{
			const ESpireSkin Skin=ESpireSkin(S);
			Add(Skin,EC::Idle,6,true); Add(Skin,EC::Run,10,true); Add(Skin,EC::Hurt,1,false); Add(Skin,EC::Windup,9,false); Add(Skin,EC::Strike,8,false);
		}
	}

	/** One bay of the spire's interior. Window bays leave the opening transparent so the sky shows through. */
	void Wall(int32 Kind)
	{
		const int32 W=256, H=266;
		FBakeImage I(W,H);
		for(int32 Y=0;Y<H;Y++) for(int32 X=0;X<W;X++)
		{
			// Large rough blocks with staggered joints.
			const int32 Row=Y/19, Shift=(Row%2)*23+int32(Hash(Row,3,Kind)*9);
			const int32 BX=(X+Shift)%W, Col=BX/43, InX=BX%43, InY=Y%19;
			float L=1.15f+Hash(Col,Row,7+Kind)*.9f+Fractal(X/11.f,Y/8.f,20+Kind)*1.5f-.6f;
			if(InY==0||InX==0) L-=1.2f;
			else if(InY==1||InX==42) L+=.45f;
			else if(InY==18) L-=.5f;
			if(Hash(Col,Row,31+Kind)>.86f&&FMath::Abs(InX-21)<15+4*Hash(X,Y)&&FMath::Abs(InY-9)<7) L=.35f+Hash(X,Y,5)*.3f;
			L-=FMath::Max(0.f,(Y-205)/60.f)*1.1f+FMath::Max(0.f,(45-Y)/45.f)*1.2f;
			L+=(Hash(X&1,Y&1,2)-.5f)*.5f;
			FColor C=Hex(Stone.Tone[FMath::Clamp(FMath::FloorToInt(L),0,4)]);
			const float Damp=Fractal(X/26.f,Y/60.f,60+Kind,Kind==9?10:4096);
			if(Damp>.6f) C=Mix(C,Hex(0x0d3b3c),.4f);
			I.Set(X,Y,C);
		}
		auto Open=[&](auto Inside,FVector2f C,float RX,float RY)
		{
			I.Fill(C.X-RX,C.Y-RY,C.X+RX,C.Y+RY,[&](int32 X,int32 Y,FVector2f P)
			{
				const float D=Inside(P);
				if(D<0) I.Set(X,Y,FColor(0,0,0,0));
				else if(D<3) I.Set(X,Y,Hex(D<1.2f?0xffb765:0x9a4a3c));
				else if(D<9) I.Set(X,Y,Mix(I.Get(X,Y),Hex(0x3a3f4d),.75f));
				else if(D<10.5f) I.Set(X,Y,Hex(0x0a111b));
			});
		};
		if(Kind==0)
		{
			// Diamond window.
			const FVector2f C(128,118);
			Open([&](FVector2f P){ return (FMath::Abs(P.X-C.X)+FMath::Abs(P.Y-C.Y)-52)*.71f; },C,68,68);
		}
		else if(Kind==1)
		{
			// Tall arch with iron bars.
			const FVector2f C(128,108);
			auto Arch=[&](FVector2f P){ return P.Y<C.Y?FMath::Sqrt(FMath::Square(P.X-C.X)+FMath::Square((P.Y-C.Y)*.8f))-38:FMath::Max(FMath::Abs(P.X-C.X)-38,P.Y-204); };
			Open(Arch,C+FVector2f(0,30),52,92);
			for(int32 K=-1;K<2;K++) I.Limb(FVector2f(C.X+K*19,56),FVector2f(C.X+K*19,206),1.4f,1.4f,Iron,-1);
			for(int32 K=0;K<3;K++) I.Limb(FVector2f(90,104+K*36),FVector2f(166,104+K*36),1.2f,1.2f,Iron,-1);
			for(int32 X=80;X<177;X++) for(int32 Y=205;Y<213;Y++) I.Set(X,Y,Hex(Slate.Tone[Y<207?3:Y>210?0:1]));
		}
		else
		{
			// Blind niche with a statue bust and shelves of jars.
			for(int32 Y=70;Y<200;Y++) for(int32 X=88;X<168;X++)
			{
				const float D=Y<104?FMath::Sqrt(FMath::Square(X-128.f)+FMath::Square(Y-104.f))-40:FMath::Abs(X-128.f)-40;
				if(D<0) I.Set(X,Y,Scale(I.Get(X,Y),D>-5?.35f:.5f));
				else if(D<3) I.Set(X,Y,Hex(Slate.Tone[2]));
			}
			for(int32 K=0;K<3;K++)
			{
				const int32 Y=118+K*32;
				I.Box(90,Y,76,3,Hex(Wood.Tone[3])); I.Box(90,Y+3,76,2,Hex(Wood.Tone[0]));
				for(int32 J=0;J<6;J++)
				{
					const float R=Hash(J,K,91);
					if(R<.25f) continue;
					const float X=97.f+J*12.4f, S=3.f+R*2.4f;
					const FRamp& Ramp=R>.8f?Bone:R>.55f?CoatIn:Leather;
					I.Limb(FVector2f(X,Y-S),FVector2f(X,Y-S-R*4),S,S*.8f,Ramp,-1);
					I.Box(int32(X)-1,int32(Y-S*2.6f-R*4),3,2,Hex(Ramp.Tone[3]));
				}
			}
		}
		// Moss creeping down from the ceiling and up from the floor.
		for(int32 X=0;X<W;X++)
		{
			const int32 Top=int32(8+34*FMath::Square(Fractal(X/16.f,1,44,16))+10*Hash(X,1,3));
			for(int32 Y=0;Y<Top;Y++) if(I.Get(X,Y).A) I.Set(X,Y,Hex(Moss.Tone[FMath::Clamp(int32(Hash(X/2,Y/2,8)*2.4f)+(Y>Top-3?1:0),0,3)]));
		}
		Art.Walls.Add(Pack(I,FVector2f(0,0),FSpireFrame(),false));
	}

	void Masonry()
	{
		for(int32 K=0;K<3;K++) Wall(K);

		// Near-black rock with leafy, lit fringes: ceiling (fringe below) and ground (fringe above).
		auto Fringe=[&](FBakeImage& I,int32 X,int32 Y,int32 DirY,int32 Seed)
		{
			const int32 Len=3+int32(Hash(X,Seed)*7);
			for(int32 K=0;K<Len;K++)
			{
				const int32 PX=((X+int32((Hash(X,Seed,1)-.5f)*K*1.6f))%I.W+I.W)%I.W;
				I.Set(PX,Y+DirY*K,Hex(Moss.Tone[FMath::Clamp(K*4/Len+(Hash(X,Seed,2)>.7f?1:0),0,4)]));
			}
		};
		{
			FBakeImage I(256,96);
			for(int32 X=0;X<256;X++)
			{
				const int32 Lip=int32(46+22*(Fractal(X/32.f,2,70,8)-.5f)*2+(Hash(X/9,4,71)>.72f?8:0));
				for(int32 Y=0;Y<Lip;Y++)
				{
					const float N=Fractal(X/16.f,Y/9.f,72,16);
					I.Set(X,Y,Hex(Y>Lip-3?Stone.Tone[1]:N>.62f?0x0c1822:0x070e17));
				}
				if(Hash(X,9)>.3f) Fringe(I,X,Lip-1,1,81);
				if(Hash(X,11)>.94f) for(int32 K=0;K<8+int32(Hash(X,12)*26);K++) I.Set(X+int32(FMath::Sin(K*.4f)*1.2f),Lip+K,Hex(Moss.Tone[1+(K%4==0)]));
			}
			Art.Ceiling=Pack(I,FVector2f(0,0),FSpireFrame(),false);
		}
		{
			// Origin row 12 is the walking line.
			FBakeImage I(256,84);
			for(int32 X=0;X<256;X++)
			{
				for(int32 Y=12;Y<84;Y++)
				{
					const int32 D=Y-12;
					FColor C;
					if(D<13)
					{
						const int32 BX=(X+7)%32, Tile=((X+7)%256)/32;
						float L=2.2f+Hash(Tile,1,90)*.8f+Fractal(X/5.f,Y/4.f,91,51)-.5f;
						if(D<2) L=3.6f+Hash(X/3,2)*.9f; else if(D>10) L-=1.4f;
						if(BX==0) L=.2f; else if(BX==1) L+=.8f;
						C=Hex(Slate.Tone[FMath::Clamp(int32(L),0,4)]);
					}
					else
					{
						const int32 Row=(D-13)/11, BX=(X+Row%2*13)%26;
						float L=1.6f+Hash(((X+Row%2*13)%256)/26,Row,93)*.9f-(D-13)/22.f;
						if(BX==0||(D-13)%11==0) L-=1;
						C=Hex(Stone.Tone[FMath::Clamp(int32(L),0,4)]);
						C=Mix(C,Hex(0x070e17),FMath::Clamp((D-20)/30.f,0.f,1.f));
					}
					I.Set(X,Y,C);
				}
				if(Fractal(X/12.f,3,95,21)>.56f&&Hash(X,14)>.25f) Fringe(I,X,13,-1,96);
				if(Fractal(X/12.f,3,95,21)>.5f) for(int32 K=0;K<3+int32(Hash(X,15)*8);K++) I.Set(X,13+K,Hex(Moss.Tone[K<2?3:1]));
			}
			Art.Ground=Pack(I,FVector2f(0,12),FSpireFrame(),false);
		}
		{
			FBakeImage I(128,34);
			for(int32 X=0;X<128;X++)
			{
				for(int32 Y=8;Y<20;Y++)
				{
					const int32 D=Y-8, BX=X%32;
					float L=2.1f+Hash(X/32,5,97)*.9f+Fractal(X/5.f,Y/4.f,98,25)-.5f;
					if(D<2) L=3.7f+Hash(X/3,6)*.9f; else if(D>9) L=.4f;
					if(BX==0) L=.2f;
					I.Set(X,Y,Hex(Slate.Tone[FMath::Clamp(int32(L),0,4)]));
				}
				if(Hash(X,17)>.35f&&Noise(X/10.f,7,99,12)>.45f) { Fringe(I,X,9,-1,100); Fringe(I,X,20,1,101); }
				if(Hash(X,18)>.93f) for(int32 K=0;K<5+int32(Hash(X,19)*9);K++) I.Set(X,20+K,Hex(Moss.Tone[1+(K%3==0)]));
			}
			Art.Slab=Pack(I,FVector2f(0,8),FSpireFrame(),false);
			FBakeImage J(16,24);
			J.Poly({FVector2f(0,0),FVector2f(9,0),FVector2f(14,4),FVector2f(13,10),FVector2f(7,17),FVector2f(0,14)},Slate,2);
			J.Finish();
			Art.SlabEnd=Pack(J,FVector2f(0,1));
		}
	}

	void Dressing()
	{
		{
			FBakeImage I(9,24);
			for(int32 K=0;K<2;K++)
			{
				const int32 Y=K*12;
				for(int32 J=0;J<9;J++) { I.Set(J==0||J==8?3:2,Y+J,Hex(Iron.Tone[2])); I.Set(J==0||J==8?5:6,Y+J,Hex(Iron.Tone[3])); }
				I.Set(4,Y,Hex(Iron.Tone[4])); I.Set(4,Y+8,Hex(Iron.Tone[1]));
				I.Box(4,Y+7,1,6,Hex(Iron.Tone[3]));
			}
			Art.Chain=Pack(I,FVector2f(4,0),FSpireFrame(),false);
		}
		{
			FBakeImage I(24,36);
			I.Limb(FVector2f(12,2),FVector2f(12,8),1,1,Iron,1);
			I.Poly({FVector2f(6,11),FVector2f(12,6),FVector2f(18,11)},Brass,2);
			I.Box(7,11,10,14,Hex(0x3fe0b0)); I.Box(9,13,6,10,Hex(0xb8ffe6)); I.Box(10,16,4,6,Hex(0xffffff));
			for(int32 K=0;K<3;K++) I.Box(7+K*4+(K==2?1:0),11,1,14,Hex(Brass.Tone[1]));
			I.Poly({FVector2f(6,25),FVector2f(18,25),FVector2f(14,30),FVector2f(10,30)},Brass,1);
			I.Finish();
			Art.Lamp=Pack(I,FVector2f(12,18));
		}
		{
			FBakeImage I(30,128);
			auto Post=[&](int32 X){ for(int32 Y=0;Y<128;Y++) for(int32 K=0;K<4;K++) I.Set(X+K,Y,Hex(Wood.Tone[FMath::Clamp((K==3?3:K==0?0:2)+(Hash(X+K,Y/5)>.75f?1:0)-(Hash(X+K,Y/7,3)>.7f?1:0),0,4)])); };
			for(int32 K=0;K<4;K++)
			{
				I.Limb(FVector2f(3,K*32+2),FVector2f(27,K*32+30),1.3f,1.3f,Wood);
				I.Limb(FVector2f(27,K*32+2),FVector2f(3,K*32+30),1.3f,1.3f,Wood,-1);
			}
			Post(1); Post(25);
			for(int32 K=0;K<4;K++) { I.Box(0,K*32,30,3,Hex(Wood.Tone[3])); I.Box(0,K*32+3,30,1,Hex(Wood.Tone[0])); I.Set(3,K*32+1,Hex(Brass.Tone[3])); I.Set(27,K*32+1,Hex(Brass.Tone[3])); }
			Art.Scaffold=Pack(I,FVector2f(15,0),FSpireFrame(),false);
			FBakeImage J(128,12);
			for(int32 Y=0;Y<12;Y++) for(int32 X=0;X<128;X++)
			{
				float L=Y<2?3.6f:Y>9?.3f:1.6f+Fractal(X/18.f,Y/1.5f,120,7)*1.6f;
				if(X%64<2) L=.2f;
				J.Set(X,Y,Hex(Wood.Tone[FMath::Clamp(int32(L),0,4)]));
			}
			Art.Beam=Pack(J,FVector2f(0,0),FSpireFrame(),false);
		}
		{
			FBakeImage I(96,112);
			I.Fill(0,0,95,111,[&](int32 X,int32 Y,FVector2f P)
			{
				const float D=P.Y<46?FMath::Sqrt(FMath::Square(P.X-48)+FMath::Square(P.Y-46))-32:FMath::Abs(P.X-48)-32;
				if(D<0||D>13) return;
				const int32 Seg=P.Y<46?int32(FMath::Atan2(P.Y-46,P.X-48)*4.5f+20):int32(P.Y/11);
				float L=1.7f+Hash(Seg,P.X>48,130)*1.3f+Fractal(X/5.f,Y/5.f,131)-.4f;
				if(D<2) L=3.6f; else if(D>11) L=.5f;
				I.Set(X,Y,Hex(Slate.Tone[FMath::Clamp(int32(L),0,4)]));
			});
			I.Poly({FVector2f(40,2),FVector2f(56,2),FVector2f(53,16),FVector2f(43,16)},Brass,2);
			I.Finish();
			Art.Gate=Pack(I,FVector2f(48,111));
		}
		{
			FBakeImage I(34,86);
			for(int32 X=2;X<32;X++)
			{
				const int32 End=int32(62+14*FMath::Abs(X-17)/15.f+Hash(X/3,2,140)*9);
				for(int32 Y=3;Y<End;Y++)
				{
					float L=1.8f+FMath::Sin(X*.55f+Y*.03f)*.8f+Fractal(X/6.f,Y/14.f,141)*.8f-.4f;
					const float D=FMath::Abs(X-17.f)+FMath::Abs(Y-30.f)*.8f;
					const bool bMark=(D>7&&D<10)||(D<3.5f);
					I.Set(X,Y,Hex(bMark?Brass.Tone[FMath::Clamp(int32(L+.6f),1,4)]:CoatIn.Tone[FMath::Clamp(int32(L*.75f),0,3)]));
				}
			}
			I.Limb(FVector2f(1,2),FVector2f(33,2),1.6f,1.6f,Wood,1);
			Art.Banner=Pack(I,FVector2f(17,0));
		}
		for(int32 S=0;S<4;S++)
		{
			// Distant towers, tone comes from the tint they are drawn with.
			FBakeImage I(120,240);
			const FColor Dark(150,150,150,255), Lit(255,255,255,255);
			auto Tower=[&](int32 X,int32 W,int32 Top)
			{
				for(int32 Y=Top;Y<240;Y++) for(int32 K=0;K<W;K++) I.Set(X+K,Y,K>W-4?Lit:Hash(K/4,Y/5,S)>.86f?Scale(Dark,.82f):Dark);
				for(int32 K=-3;K<W+3;K++) for(int32 Y=0;Y<5;Y++) I.Set(X+K,Top+Y,Y<2?Lit:Dark);
				if(Hash(X,S)>.45f) { const int32 Roof=W; for(int32 Y=0;Y<Roof;Y++) for(int32 K=Y/2;K<W-Y/2;K++) I.Set(X+K,Top-1-Y,K>W-Y/2-3?Lit:Dark); }
				else for(int32 K=0;K<W;K+=6) I.Box(X+K,Top-5,3,5,Dark);
				for(int32 Y=Top+14;Y<220;Y+=24) if(Hash(X,Y,S)>.4f) I.Box(X+W/2-1,Y,3,7,FColor(255,255,255,255));
			};
			Tower(38,26+int32(Hash(S,1)*10),38+int32(Hash(S,2)*40));
			Tower(12+int32(Hash(S,3)*10),18,100+int32(Hash(S,4)*40));
			Tower(82,16+int32(Hash(S,5)*10),84+int32(Hash(S,6)*50));
			I.Box(20,150,80,6,Lit); I.Box(20,156,80,5,Dark);
			Art.Spires.Add(Pack(I,FVector2f(60,239)));
		}
		for(int32 S=0;S<3;S++)
		{
			FBakeImage I(220,70);
			for(int32 Y=0;Y<70;Y++) for(int32 X=0;X<220;X++)
			{
				const float EX=(X-110)/110.f, EY=(Y-46)/(Y<46?46.f:14.f);
				const float D=1-EX*EX-EY*EY+(Fractal(X/18.f,Y/12.f,150+S*4)-.55f)*1.7f;
				if(D>.42f) I.Set(X,Y,D>.42f&&Fractal(X/18.f,(Y-5)/12.f,150+S*4)<Fractal(X/18.f,(Y+2)/12.f,150+S*4)-.02f?FColor(255,255,255,255):FColor(214,196,205,255));
			}
			Art.Clouds.Add(Pack(I,FVector2f(110,40)));
		}
		for(int32 S=0;S<6;S++)
		{
			// Blood on stone: a ragged blot with thrown droplets and runs.
			FBakeImage I(72,72);
			auto Blot=[&](float X,float Y,float R)
			{
				I.Fill(X-R*1.4f,Y-R*1.4f,X+R*1.4f,Y+R*1.4f,[&](int32 U,int32 V,FVector2f P)
				{
					const float D=FMath::Sqrt(FMath::Square(P.X-X)+FMath::Square(P.Y-Y))/R+(Noise(U/3.f,V/3.f,160+S)-.5f)*.8f;
					if(D<1) I.Set(U,V,Hex(D<.45f?0x7a1026:Hash(U,V)>.8f?0x8f1a2c:0x570b20,D<.7f?230:180));
				});
			};
			for(int32 K=0;K<16;K++)
			{
				const float A=Hash(K,S,161)*2*PI, L=FMath::Square(Hash(K,S,162))*30;
				Blot(36+FMath::Cos(A)*L,32+FMath::Sin(A)*L*.8f,1.5f+(1-L/30)*9*Hash(K,S,163));
			}
			for(int32 K=0;K<4;K++) { const int32 X=22+int32(Hash(K,S,164)*28); for(int32 Y=34;Y<44+int32(Hash(K,S,165)*24);Y++) I.Set(X,Y,Hex(0x6a0d22,200)); }
			Art.Splats.Add(Pack(I,FVector2f(36,36)));
		}
		for(int32 S=0;S<4;S++)
		{
			// Out-of-focus foreground growth, almost pure silhouette.
			FBakeImage I(110,70);
			for(int32 K=0;K<34;K++)
			{
				const float X=55+(Hash(K,S,170)-.5f)*74, A=(Hash(K,S,171)-.5f)*1.7f, L=18+Hash(K,S,172)*42;
				FVector2f Q(X,70);
				for(int32 J=0;J<int32(L);J++)
				{
					const float B=A*(.3f+J/L);
					Q+=FVector2f(FMath::Sin(B),-FMath::Cos(B));
					const float R=2.4f*(1-J/L)+.4f;
					for(int32 D=0;D<=int32(R);D++) I.Set(int32(Q.X)+D,int32(Q.Y),Hex(D==int32(R)&&Hash(K,3)>.5f?0x0b2426:0x050b13));
				}
			}
			Art.Leaves.Add(Pack(I,FVector2f(55,69)));
		}
		for(int32 S=0;S<6;S++)
		{
			FBakeImage I(14,14);
			if(S<2) I.Limb(FVector2f(4,7),FVector2f(10,6),2.6f,1.8f,Blood,1);
			else if(S<4) { I.Limb(FVector2f(3,7),FVector2f(11,7),1.1f,1.1f,Bone); I.Disc(FVector2f(3,6),1.6f,Bone); I.Disc(FVector2f(11,8),1.6f,Bone); }
			else I.Poly({FVector2f(2,4),FVector2f(9,2),FVector2f(12,8),FVector2f(6,12)},Iron,2);
			I.Finish();
			Art.Gibs.Add(Pack(I,FVector2f(7,7)));
		}
		// Throwables: bottle, urn, dagger.
		{
			FBakeImage I(24,24);
			I.Limb(FVector2f(12,14),FVector2f(12,17),4,4,CoatIn,1); I.Limb(FVector2f(12,10),FVector2f(12,5),1.8f,1.5f,CoatIn,1); I.Box(11,3,3,2,Hex(Leather.Tone[3]));
			I.Finish(); Art.Props.Add(Pack(I,FVector2f(12,13)));
			FBakeImage J(26,26);
			J.Limb(FVector2f(13,12),FVector2f(13,18),6.4f,3.6f,Rust); J.Limb(FVector2f(9,6),FVector2f(17,6),1.5f,1.5f,Rust,1); J.Limb(FVector2f(8,13),FVector2f(18,13),.8f,.8f,Brass);
			J.Finish(); Art.Props.Add(Pack(J,FVector2f(13,14)));
			FBakeImage K(30,14);
			K.Poly({FVector2f(9,4.5f),FVector2f(23,5),FVector2f(28,7),FVector2f(23,9),FVector2f(9,9.5f)},Steel,2); K.Limb(FVector2f(2,7),FVector2f(8,7),1.3f,1.3f,Leather,1); K.Limb(FVector2f(8.5f,3),FVector2f(8.5f,11),1.1f,1.1f,Brass);
			K.Finish(); Art.Props.Add(Pack(K,FVector2f(15,7)));
		}
	}

	void Interface()
	{
		for(const uint8 (&G)[5]:Font)
		{
			FBakeImage I(6,8);
			for(int32 X=0;X<5;X++) for(int32 Y=0;Y<7;Y++) if(G[X]>>Y&1) I.Set(X,Y,FColor(255,255,255,255));
			Art.Glyphs.Add(Pack(I,FVector2f(0,0),FSpireFrame(),false));
		}
		// Sabre, axe, bow, bolt, nova, shard, skull.
		for(int32 K=0;K<7;K++)
		{
			FBakeImage I(24,24);
			if(K==0) { I.Limb(FVector2f(4,20),FVector2f(7,17),1.3f,1.3f,Leather,1); I.Poly({FVector2f(7,15),FVector2f(17,6),FVector2f(21,2),FVector2f(19,8),FVector2f(9,17)},Steel,2); I.Limb(FVector2f(5,14),FVector2f(10,19),1.2f,1.2f,Brass,1); }
			if(K==1) { I.Limb(FVector2f(5,20),FVector2f(17,6),1.3f,1.3f,Wood,1); I.Poly({FVector2f(12,9),FVector2f(9,4),FVector2f(14,1),FVector2f(21,4),FVector2f(22,11),FVector2f(18,14),FVector2f(16,9)},Steel,2); }
			if(K==2) { for(int32 J=0;J<14;J++) { const float A=-2.2f+J*.22f; I.Disc(FVector2f(9+9*FMath::Cos(A),12+9.5f*FMath::Sin(A)),1.4f,Brass); } I.Limb(FVector2f(3,12),FVector2f(20,12),.8f,.8f,Steel); I.Poly({FVector2f(18,9),FVector2f(23,12),FVector2f(18,15)},Steel,3); }
			if(K==3) I.Poly({FVector2f(14,1),FVector2f(5,13),FVector2f(11,13),FVector2f(8,23),FVector2f(19,9),FVector2f(13,9),FVector2f(17,1)},CoatIn,3);
			if(K==4) { for(int32 J=0;J<8;J++) { const FVector2f D=Dir(J*45.f); I.Limb(FVector2f(12,12)+D*6,FVector2f(12,12)+D*(J%2?8.f:11.f),1.4f,.6f,CoatIn,1); } I.Disc(FVector2f(12,12),4.2f,CoatIn,1); }
			if(K==5) I.Poly({FVector2f(12,2),FVector2f(18,10),FVector2f(12,22),FVector2f(6,10)},Brass,3);
			if(K==6) { I.Disc(FVector2f(12,10),7,Bone); I.Box(8,15,8,5,Hex(Bone.Tone[2])); I.Box(8,9,3,4,Hex(0x05060f)); I.Box(13,9,3,4,Hex(0x05060f)); }
			I.Finish();
			Art.Icons.Add(Pack(I,FVector2f(12,12)));
		}
		FBakeImage W(4,4);
		W.Box(0,0,4,4,FColor(255,255,255,255));
		Art.White=Pack(W,FVector2f(0,0));
		Art.White.U++; Art.White.V++; Art.White.W=Art.White.H=2;
	}

	void SoftShapes()
	{
		auto Cell=[&](int32 U,int32 V,int32 W,int32 H,auto Alpha)
		{
			for(int32 Y=0;Y<H;Y++) for(int32 X=0;X<W;X++)
			{
				const float A=Alpha((X+.5f)/W*2-1,(Y+.5f)/H*2-1,X,Y);
				Art.Soft[(V+Y)*FSpireArt::SoftSize+U+X]=FColor(255,255,255,uint8(FMath::Clamp(A,0.f,1.f)*255));
			}
			FSpireFrame F; F.U=U; F.V=V; F.W=W; F.H=H; F.Offset=FVector2f(-W*.5f,-H*.5f);
			return F;
		};
		auto Edge=[](float X,float Y){ return FMath::Max(0.f,1-FMath::Sqrt(X*X+Y*Y)); };
		Art.Glow=Cell(0,0,128,128,[&](float X,float Y,int32,int32){ const float E=Edge(X,Y); return E*E*(3-2*E); });
		Art.Star=Cell(128,0,128,128,[&](float X,float Y,int32,int32)
		{
			const float E=Edge(X,Y);
			return E*E*FMath::Min(1.f,.016f/(FMath::Abs(X)*FMath::Abs(Y)+.004f)*.35f+FMath::Exp(-(X*X+Y*Y)*60));
		});
		Art.Puff=Cell(256,0,128,128,[&](float X,float Y,int32 U,int32 V){ const float E=Edge(X*1.05f,Y*1.05f); return FMath::Clamp(E*2.6f*(Fractal(U/22.f,V/22.f,200)*1.7f-.42f),0.f,1.f)*FMath::Min(1.f,E*3); });
		Art.Ring=Cell(384,0,128,128,[&](float X,float Y,int32,int32){ const float R=FMath::Sqrt(X*X+Y*Y); return FMath::Exp(-FMath::Square((R-.86f)*17))+FMath::Exp(-FMath::Square((R-.8f)*7))*.28f*(R<.86f); });
		Art.Streak=Cell(0,128,256,32,[&](float X,float Y,int32,int32){ return FMath::Square(1-X*X)*(FMath::Exp(-Y*Y*70)+.32f*FMath::Exp(-Y*Y*9)); });
		Art.Fog=Cell(256,128,256,128,[&](float,float Y,int32 U,int32 V){ return FMath::Clamp(Fractal(U/32.f,V/20.f,210,8)*1.9f-.55f,0.f,1.f)*FMath::Square(1-Y*Y); });
		Art.Disc=Cell(0,256,128,128,[&](float X,float Y,int32,int32){ return (.95f-FMath::Sqrt(X*X+Y*Y))*32; });
		Art.Hoop=Cell(128,256,128,128,[&](float X,float Y,int32,int32){ return 1.4f-FMath::Abs(FMath::Sqrt(X*X+Y*Y)-.91f)*32; });
		Art.SoftWhite=Cell(8,240,8,8,[&](float,float,int32,int32){ return 1.f; });
		Art.SoftWhite.U+=2; Art.SoftWhite.V+=2; Art.SoftWhite.W=Art.SoftWhite.H=4;
	}
};

#include "SpireSheets.inl"
#include "SpireWearFrames.inl"
#include "SpireSawFrames.inl"
#include "SpireOrganFrames.inl"

void FSpireArt::Bake()
{
	Painted.Reset();
	for(int32 K=0;K<GarbSheet;K++) for(int32 I=SheetFirst[K];I<SheetFirst[K+1];I++)
	{
		const int16 (&F)[6]=SheetFrames[I];
		FSpireFrame One;
		One.U=F[0]; One.V=F[1]; One.W=F[2]; One.H=F[3]; One.Offset=FVector2f(F[4],F[5]); One.Sheet=int16(K);
		// Rough anchors for the effects the game adds on top.
		const bool bMother=K==DollSheet&&I-SheetFirst[K]>=DollClips[3][0][0];
		One.Eye=bMother?FVector2f(60,-96):FVector2f(3,-44); One.Neck=FVector2f(-2,-38); One.Hand=FVector2f(12,-28); One.Tip=bMother?FVector2f(66,-84):FVector2f(18,-30);
		if(K==ProxySheet) { One.Eye=FVector2f(8,-86); One.Tip=FVector2f(44,-10); One.Hand=FVector2f(24,-58); }
		Painted.Add(One);
	}
	WearFirst=Painted.Num();
	for(int32 K=0;K<2;K++) for(const int16 (&F)[6]:WearFrames)
	{
		FSpireFrame One;
		One.U=F[0]; One.V=F[1]; One.W=F[2]; One.H=F[3]; One.Offset=FVector2f(F[4],F[5]); One.Sheet=int16(WearSheet+K);
		One.Eye=FVector2f(3,-44); One.Neck=FVector2f(-2,-38); One.Hand=FVector2f(12,-28); One.Tip=FVector2f(18,-30);
		Painted.Add(One);
	}
	SawFrom=Painted.Num();
	for(int32 K=0;K<int32(UE_ARRAY_COUNT(SawFirst))-1;K++) for(int32 I=SawFirst[K];I<SawFirst[K+1];I++)
	{
		const int16 (&F)[6]=SawFrames[I];
		FSpireFrame One;
		One.U=F[0]; One.V=F[1]; One.W=F[2]; One.H=F[3]; One.Offset=FVector2f(F[4],F[5]); One.Sheet=int16(SawSheet+K);
		One.Eye=FVector2f(3,-44); One.Neck=FVector2f(-2,-38); One.Hand=FVector2f(12,-28); One.Tip=FVector2f(40,-34);
		Painted.Add(One);
	}
	OrganFrom=Painted.Num();
	for(int32 K=0;K<int32(UE_ARRAY_COUNT(OrganFirst))-1;K++) for(int32 I=OrganFirst[K];I<OrganFirst[K+1];I++)
	{
		const int16 (&F)[6]=OrganFrames[I];
		FSpireFrame One;
		One.U=F[0]; One.V=F[1]; One.W=F[2]; One.H=F[3]; One.Offset=FVector2f(F[4],F[5]); One.Sheet=int16(OrganSheet+K);
		One.Eye=FVector2f(3,-44); One.Neck=FVector2f(-2,-38); One.Hand=FVector2f(30,-34); One.Tip=FVector2f(46,-34);
		Painted.Add(One);
	}

	if(Frames.Num()) return;
	Pixel.Init(FColor(0,0,0,0),PixelSize*PixelSize);
	Soft.Init(FColor(255,255,255,0),SoftSize*SoftSize);
	FSpireBaker Baker{*this};
	Baker.Actors();
	Baker.Masonry();
	Baker.Dressing();
	Baker.Interface();
	Baker.SoftShapes();
}

FString FSpireArt::SheetName(int32 Index)
{
	const TCHAR* Who[]={TEXT("ren"),TEXT("ione"),TEXT("verrine"),TEXT("tessho"),TEXT("juno"),TEXT("sable"),TEXT("tamsin"),TEXT("bastian")};
	const TCHAR* Look[]={TEXT("base"),TEXT("common"),TEXT("rare"),TEXT("legendary"),TEXT("mythical")};
	const TCHAR* Place[]={TEXT("station"),TEXT("hush"),TEXT("orchard"),TEXT("laundry")};
	if(Index>=OrganSheet) { const int32 Which=(Index-OrganSheet)/2; return FString::Printf(TEXT("%s_%s"),(Index-OrganSheet)%2?TEXT("jayv2"):TEXT("jayv"),Which==5?TEXT("titan"):Look[Which]); }
	if(Index==PetSheet) return FString(TEXT("sprocket"));
	if(Index>=SawSheet)
	{
		const TCHAR* Body[]={TEXT("jayc"),TEXT("jayc2"),TEXT("jayc3a"),TEXT("jayc3b"),TEXT("jayc4"),TEXT("jayc5a"),TEXT("jayc5b"),TEXT("jayc6"),TEXT("jayc7"),TEXT("jayc8")};
		const int32 K=(Index-SawSheet)/10;
		return FString::Printf(TEXT("%s_%s"),Body[(Index-SawSheet)%10],K==6?TEXT("enraged"):K==5?TEXT("titan"):Look[K]);
	}
	if(Index==PerkSheet) return FString(TEXT("perks"));
	if(Index==FaceSheet) return FString(TEXT("faces"));
	if(Index==GarbSheet) return FString(TEXT("wearicons"));
	if(Index>=WearSheet) return FString::Printf(TEXT("jayf_look%d"),Index-WearSheet);
	if(Index==FlockSheet) return FString(TEXT("flock"));
	if(Index==GraveSheet) return FString(TEXT("graves"));
	if(Index==PoolSheet) return FString(TEXT("pools"));
	if(Index>=GuestSheet&&Index<PoolSheet)
	{
		const TCHAR* Host[]={TEXT("marlowe"),TEXT("pilar"),TEXT("bruno"),TEXT("ottilie"),TEXT("cassio"),TEXT("noor")};
		const int32 K=Index-GuestSheet;
		return FString::Printf(TEXT("%s_guest_%s"),Host[K/6],K%6==5?TEXT("titan"):Look[K%6]);
	}
	if(Index>=DevilSheet&&Index<GuestSheet)
	{
		const TCHAR* Turned[]={TEXT("gil"),TEXT("saffi"),TEXT("wren")};
		const int32 K=Index-DevilSheet;
		return FString::Printf(TEXT("%s_devil_%s"),Turned[K/6],K%6==5?TEXT("titan"):Look[K%6]);
	}
	if(Index>=LiftSheet&&Index<CofferSheet)
	{
		const TCHAR* All[]={TEXT("halls"),TEXT("nursery"),TEXT("hills"),TEXT("station"),TEXT("hush"),TEXT("orchard"),TEXT("laundry"),TEXT("saltworks"),TEXT("bells"),TEXT("aquarium"),TEXT("understage"),TEXT("apiary"),TEXT("archive"),TEXT("observatory"),TEXT("carnival"),TEXT("bonegarden"),TEXT("throne")};
		if(Index>=LateGateSheet) return FString::Printf(TEXT("gates_%d"),Index-LateGateSheet+2);
		if(Index>=WildSheet) return FString::Printf(TEXT("foes_%s"),All[Index-WildSheet+SpireRealm::Saltworks]);
		if(Index>=LandSheet) return FString::Printf(TEXT("scene_%s"),Index==LandSheet?All[SpireRealm::Nursery]:All[Index-LandSheet-1+SpireRealm::Saltworks]);
		return FString::Printf(TEXT("lift_%s"),All[Index-LiftSheet]);
	}
	if(Index>=CofferSheet&&Index<GuardSheet) return FString::Printf(TEXT("chest_%s"),Index-CofferSheet==4?TEXT("titan"):Look[Index-CofferSheet+1]);
	if(Index>=GuardSheet&&Index<DevilSheet)
	{
		const TCHAR* Keeper[]={TEXT("warden"),TEXT("mother"),TEXT("proxy"),TEXT("stationmaster"),TEXT("maestro"),TEXT("grafter"),TEXT("mangle"),TEXT("bishop"),TEXT("clamour"),TEXT("curator"),TEXT("leading"),TEXT("hiveking"),TEXT("edition"),TEXT("parallax"),TEXT("ringless"),TEXT("hart"),TEXT("staysup")};
		for(int32 I=0;I<17;I++) { int32 From=0,To=0; GuardSheets(I,From,To); if(Index>=From&&Index<To) return FString::Printf(TEXT("guard_%s_%d"),Keeper[I],Index-GuardSheet); }
		return FString(TEXT("ui"));
	}
	if(Index==GiantSheet) return FString(TEXT("jay_titan_giant"));
	if(Index>=NewSheet)
	{
		const TCHAR* Later[]={TEXT("jay"),TEXT("jayf"),TEXT("jaym"),TEXT("jayg"),TEXT("jays"),TEXT("jayh"),TEXT("gil"),TEXT("saffi"),TEXT("delphine"),TEXT("oren"),TEXT("cochi"),TEXT("iko"),TEXT("dagny"),TEXT("anselm"),TEXT("halloran"),TEXT("wren"),TEXT("marlowe"),TEXT("pilar"),TEXT("bruno"),TEXT("ottilie"),TEXT("cassio"),TEXT("noor"),TEXT("isko"),TEXT("dodong"),TEXT("ligaya")};
		const int32 K=Index-NewSheet;
		return FString::Printf(TEXT("%s_%s"),Later[K/(SpireTierCount+1)],K%(SpireTierCount+1)==SpireTierCount?TEXT("titan"):Look[K%(SpireTierCount+1)]);
	}
	if(Index==UiSheet) return FString(TEXT("ui"));
	if(Index==SpecialSheet) return FString(TEXT("specials"));
	if(Index==LampSheet) return FString(TEXT("lamps"));
	if(Index==RoomSheet) return FString(TEXT("rooms"));
	if(Index==BombSheet) return TEXT("bombs");
	if(Index==TrailSheet) return TEXT("bombshop");
	if(Index>=GateSheet) return FString::Printf(TEXT("gates_%d"),Index-GateSheet);
	if(Index>=SceneSheet) return FString::Printf(TEXT("%s_%s"),Index>=FoeSheet?TEXT("foes"):TEXT("scene"),Place[(Index-SceneSheet)%4]);
	if(Index>=ProxySheet) return Index==ProxySheet?FString(TEXT("proxy")):FString(TEXT("hills"));
	return Index==DollSheet?FString(TEXT("porcelain")):FString::Printf(TEXT("%s_%s"),Who[Index/5],Look[Index%5]);
}
const FSpireFrame& FSpireArt::Doll(int32 Kind,ESpireClip Clip,float Alpha) const
{
	if(!bLoaded[DollSheet]) return Actor(ESpireSkin(SpireHeroCount+Kind),Clip,Alpha);
	const int32 Row=Clip==ESpireClip::Run?1:Clip==ESpireClip::Hurt?2:Clip==ESpireClip::Windup?3:Clip==ESpireClip::Strike?4:Clip==ESpireClip::Death?5:0;
	const int32 Num=DollClips[Kind][Row][1];
	return Painted[SheetFirst[DollSheet]+DollClips[Kind][Row][0]+FMath::Clamp(FMath::FloorToInt(Alpha*Num),0,Num-1)];
}
const FSpireFrame* FSpireArt::Ui(int32 Group,int32 Index) const { return bLoaded[UiSheet]?&Painted[SheetFirst[UiSheet]+UiFirst[Group]+Index]:nullptr; }
int32 FSpireArt::KitInset(int32 Index) { return KitSlice[Index]; }
static int32 Pick(const int16 (&Clip)[2],float Alpha) { return Clip[0]+FMath::Clamp(FMath::FloorToInt(Alpha*Clip[1]),0,Clip[1]-1); }
const FSpireFrame& FSpireArt::Proxy(int32 Row,float Alpha) const
{
	if(bLoaded[ProxySheet]) return Painted[SheetFirst[ProxySheet]+Pick(ProxyClips[Row],Alpha)];
	return Actor(ESpireSkin::Warden,Row==1?ESpireClip::Run:Row==3?ESpireClip::Windup:Row==4?ESpireClip::Strike:ESpireClip::Idle,Alpha);
}
const FSpireFrame& FSpireArt::Seal(float Alpha) const { return Painted[SheetFirst[HillSheet]+Pick(SealClip,Alpha)]; }
const FSpireFrame& FSpireArt::Folk(int32 Who,int32 State,float Alpha) const { return Painted[SheetFirst[HillSheet]+Pick(FolkClips[Who*3+State],Alpha)]; }
const FSpireFrame& FSpireArt::Hill(int32 Part) const { return Painted[SheetFirst[HillSheet]+Part]; }
const FSpireFrame* FSpireArt::Scene(int32 Place,int32 Part) const
{
	if(Place<0||!bLoaded[SceneSheetOf(Place)]) return nullptr;
	const FSpireFrame& F=Painted[SheetFirst[SceneSheetOf(Place)]+Part];
	return F.W>1?&F:nullptr;
}
const FSpireFrame* FSpireArt::Standing(int32 Realm,int32 Piece,bool bLight) const
{
	const int32 Place=SceneOf(Realm), Sheet=Realm==SpireRealm::Hills?int32(HillSheet):Place<4?-1:SceneSheetOf(Place);
	if(Sheet<0||!bLoaded[Sheet]) return nullptr;
	return &Painted[SheetFirst[Sheet]+(Sheet==HillSheet?HillPieces:8)+Piece+(bLight?5:0)];
}
const FSpireFrame* FSpireArt::Lift(int32 Realm,int32 Part,int32 Row,float Alpha) const
{
	static const int32 First[]={0,8,14,18},Num[]={8,6,4,8};
	if(!bLoaded[LiftSheet+Realm]) return nullptr;
	const int32 Many=Part==2?12:Num[Row];
	return &Painted[SheetFirst[LiftSheet+Realm]+Part*26+(Part==2?0:First[Row])+FMath::Clamp(FMath::FloorToInt(Alpha*Many),0,Many-1)];
}
const FSpireFrame* FSpireArt::Native(int32 Place,int32 Kind,int32 Row,float Alpha) const
{
	if(Place>=4)
	{
		// The late places: guardians have sheets of their own, everyone else comes in pairs.
		const int32 Late=Place-4;
		if(Kind==2) return Guard(Late+SpireRealm::Saltworks,FMath::Min(Row,5),Alpha);
		if(Late>8||!bLoaded[WildSheet+Late]) return nullptr;
		return &Painted[SheetFirst[WildSheet+Late]+Pick(WildClips[Late][Kind][FMath::Min(Row,5)],Alpha)];
	}
	if(!bLoaded[FoeSheet+Place]||!NativeClips[Place][Kind][0][1]) return nullptr;
	const int32 Have=NativeClips[Place][Kind][Row][1]?Row:0;
	return &Painted[SheetFirst[FoeSheet+Place]+Pick(NativeClips[Place][Kind][Have],Alpha)];
}
void FSpireArt::GuardSheets(int32 Place,int32& From,int32& To)
{
	From=GuardSheet+GuardCount; To=0;
	for(int32 I=1;I<=SpireMoveCount();I++) if(SpireMove(I).Place==Place&&SpireMove(I).Clip[0]>=0) { From=FMath::Min(From,GuardSheet+SpireMove(I).Clip[0]); To=FMath::Max(To,GuardSheet+SpireMove(I).Clip[0]+1); }
	if(Place>=0&&Place<17) for(const int16 (&C)[3]:GuardClips[Place]) if(C[2]) { From=FMath::Min(From,GuardSheet+C[0]); To=FMath::Max(To,GuardSheet+C[0]+1); }
}
const FSpireFrame* FSpireArt::Coffer(int32 Kind,int32 Row,float Alpha) const
{
	static const int32 First[]={0,12,24,42},Num[]={12,12,18,12};
	return bLoaded[CofferSheet+Kind]?&Painted[SheetFirst[CofferSheet+Kind]+First[Row]+FMath::Clamp(FMath::FloorToInt(Alpha*Num[Row]),0,Num[Row]-1)]:nullptr;
}
const FSpireFrame* FSpireArt::Guard(int32 Place,int32 Row,float Alpha) const
{
	const int16 (&C)[3]=GuardClips[Place][Row];
	if(!C[2]||!bLoaded[GuardSheet+C[0]]) return nullptr;
	return &Painted[SheetFirst[GuardSheet+C[0]]+C[1]+FMath::Clamp(FMath::FloorToInt(Alpha*C[2]),0,C[2]-1)];
}
const FSpireFrame* FSpireArt::GuardMove(const FSpireMove& M,float Alpha) const
{
	if(M.Clip[0]<0||!bLoaded[GuardSheet+M.Clip[0]]) return nullptr;
	return &Painted[SheetFirst[GuardSheet+M.Clip[0]]+M.Clip[1]+FMath::Clamp(FMath::FloorToInt(Alpha*M.Clip[2]),0,M.Clip[2]-1)];
}
const FSpireFrame* FSpireArt::Special(int32 Who,int32 Row,float Alpha) const
{
	const int32 Sheet=Who<6||Who==10?SpecialSheet:LampSheet;
	return bLoaded[Sheet]?&Painted[SheetFirst[Sheet]+Pick(SpecialClips[Who][Row],Alpha)]:nullptr;
}
const FSpireFrame* FSpireArt::Portal(int32 Realm,float Idle,float Open) const
{
	const int32 Sheet=GateSheetOf(Realm), At=(Realm<SpireRealm::Saltworks?Realm:Realm-SpireRealm::Saltworks)%4*28+(Idle>=0?FMath::Clamp(int32(Idle*12),0,11):12+FMath::Clamp(int32(Open*16),0,15));
	return bLoaded[Sheet]?&Painted[SheetFirst[Sheet]+At]:nullptr;
}
const FSpireFrame* FSpireArt::Trader(int32 Row,float Alpha) const { return bLoaded[RoomSheet]?&Painted[SheetFirst[RoomSheet]+Pick(TraderClips[Row],Alpha)]:nullptr; }
const FSpireFrame* FSpireArt::Burst(int32 Kind,float Alpha) const { return bLoaded[LampSheet]?&Painted[SheetFirst[LampSheet]+BurstFirst+Kind*12+FMath::Clamp(int32(Alpha*12),0,11)]:nullptr; }
const FSpireFrame* FSpireArt::Bomb(int32 Part,int32 Row,float Alpha) const
{
	static const int32 Counts[]={1,8,12,8,8,14};
	const int32 Sheet=Part>=ShopTrail?TrailSheet:BombSheet;
	return bLoaded[Sheet]?&Painted[SheetFirst[Sheet]+BombFirst[Part]+Row*Counts[Part]+FMath::Clamp(int32(Alpha*Counts[Part]),0,Counts[Part]-1)]:nullptr;
}
const FSpireFrame* FSpireArt::Room(int32 Group,int32 Index) const { return bLoaded[RoomSheet]?&Painted[SheetFirst[RoomSheet]+RoomFirst[Group]+Index]:nullptr; }
static int32 LookRow(ESpireClip Clip)
{
	int32 Row=0;
	switch(Clip)
	{
	case ESpireClip::Run: Row=1; break;
	case ESpireClip::Jump: Row=2; break;
	case ESpireClip::Fall: Row=3; break;
	case ESpireClip::Roll: Row=4; break;
	case ESpireClip::Dash: Row=5; break;
	case ESpireClip::Dive: Row=6; break;
	case ESpireClip::Guard: Row=7; break;
	case ESpireClip::Hurt: Row=8; break;
	case ESpireClip::SlashA: Row=9; break;
	case ESpireClip::SlashB: Row=10; break;
	case ESpireClip::SlashC: Row=11; break;
	case ESpireClip::Cast: case ESpireClip::Shoot: Row=12; break;
	case ESpireClip::CastB: Row=25; break;
	case ESpireClip::CastC: Row=26; break;
	case ESpireClip::Throw: Row=13; break;
	case ESpireClip::Select: Row=14; break;
	case ESpireClip::Death: Row=15; break;
	case ESpireClip::Ultimate: Row=16; break;
	case ESpireClip::Climb: Row=17; break;
	case ESpireClip::ClimbDown: Row=18; break;
	case ESpireClip::Hang: Row=19; break;
	case ESpireClip::Slide: Row=20; break;
	case ESpireClip::StairsUp: Row=21; break;
	case ESpireClip::StairsDown: Row=22; break;
	case ESpireClip::Enter: Row=23; break;
	case ESpireClip::Emerge: Row=24; break;
	default: break;
	}
	return Row;
}
const FSpireFrame* FSpireArt::Flock(bool bCrow,float Alpha) const
{
	if(!bLoaded[FlockSheet]) return nullptr;
	const int32 Num=bCrow?4:20;
	return &Painted[SheetFirst[FlockSheet]+(bCrow?0:4)+FMath::Clamp(FMath::FloorToInt(Alpha*Num),0,Num-1)];
}
const FSpireFrame* FSpireArt::Giant(ESpireClip Clip,float Alpha) const
{
	const int32 Row=LookRow(Clip);
	if(!bLoaded[GiantSheet]||Row>15) return nullptr;
	return &Painted[SheetFirst[GiantSheet]+GiantClips[Row][0]+FMath::Clamp(FMath::FloorToInt(Alpha*GiantClips[Row][1]),0,GiantClips[Row][1]-1)];
}
const FSpireFrame* FSpireArt::DevilForm(int32 Who,int32 Look,int32 Row,float Alpha) const
{
	int32 Sheet=DevilOf(Who,FMath::Clamp(Look,0,5));
	if(!bLoaded[Sheet]) Sheet=DevilOf(Who,0);
	if(!bLoaded[Sheet]) return nullptr;
	const int16* C=DevilClips[Sheet-DevilSheet][Row];
	return &Painted[SheetFirst[Sheet]+C[0]+FMath::Clamp(FMath::FloorToInt(Alpha*C[1]),0,C[1]-1)];
}
const FSpireFrame* FSpireArt::Guest(int32 Who,int32 Look,int32 Row,float Alpha) const
{
	int32 Sheet=GuestOf(Who,FMath::Clamp(Look,0,5));
	if(!bLoaded[Sheet]) return nullptr;
	const int16* C=GuestClips[Sheet-GuestSheet][Row];
	return &Painted[SheetFirst[Sheet]+C[0]+FMath::Clamp(FMath::FloorToInt(Alpha*C[1]),0,C[1]-1)];
}
int32 FSpireArt::SheetFirstOf(int32 Index) { return SheetFirst[Index]; }
const FSpireFrame* FSpireArt::Grave(bool bCrumble,float Alpha) const
{
	if(!bLoaded[GraveSheet]) return nullptr;
	const int32 Num=bCrumble?12:16;
	return &Painted[SheetFirst[GraveSheet]+(bCrumble?16:0)+FMath::Clamp(FMath::FloorToInt(Alpha*Num),0,Num-1)];
}
const FSpireFrame* FSpireArt::Saw(int32 Form,int32 Look,ESpireClip Clip,float Alpha) const
{
	// Until a body is here, the usual look of the same form stands in, then the first form.
	if(Clip==ESpireClip::Ultimate&&Form==2) if(const FSpireFrame* Last=SawAdd(Look,AddUlt,Alpha)) return Last;
	const int32 Row=LookRow(Clip==ESpireClip::Ultimate?ESpireClip::Select:Clip>=ESpireClip::CastB&&Clip<=ESpireClip::CastC?ESpireClip::Cast:Clip);
	for(const int32 L:{FMath::Clamp(Look,0,6),0}) for(const int32 F:{FMath::Clamp(Form,0,2),0})
	{
		const int16* C=SawClips[L][F][Row];
		const FSpireFrame& One=Painted[SawFrom+C[0]+FMath::Clamp(FMath::FloorToInt(Alpha*C[1]),0,FMath::Max(0,C[1]-1))];
		if(bLoaded[One.Sheet]) return &One;
	}
	return nullptr;
}
const FSpireFrame* FSpireArt::SawAdd(int32 Look,int32 Row,float Alpha) const
{
	const int16* C=SawAdds[FMath::Clamp(Look,0,6)][Row];
	const FSpireFrame& One=Painted[SawFrom+C[0]+FMath::Clamp(FMath::FloorToInt(Alpha*C[1]),0,C[1]-1)];
	return bLoaded[One.Sheet]?&One:nullptr;
}
const FSpireFrame* FSpireArt::Organ(int32 Look,int32 Row,float Alpha) const
{
	const int16* C=OrganClips[FMath::Clamp(Look,0,5)][Row];
	const FSpireFrame& One=Painted[OrganFrom+C[0]+FMath::Clamp(FMath::FloorToInt(Alpha*C[1]),0,C[1]-1)];
	return bLoaded[One.Sheet]?&One:nullptr;
}
const FSpireFrame* FSpireArt::SawIcon(int32 Index) const { return bLoaded[PetSheet]?&Painted[SawFrom+SawIcons+Index]:nullptr; }
const FSpireFrame* FSpireArt::Pet(int32 Look,int32 Row,float Alpha) const
{
	if(!bLoaded[PetSheet]) return nullptr;
	const int16* C=PetClips[FMath::Clamp(Look,0,6)][Row];
	return &Painted[SawFrom+C[0]+FMath::Clamp(FMath::FloorToInt(Alpha*C[1]),0,C[1]-1)];
}
const FSpireFrame& FSpireArt::Hero(int32 Who,int32 Look,ESpireClip Clip,float Alpha) const
{
	if(Who==SpireHero::Organist)
	{
		const bool bUlt=Clip==ESpireClip::Ultimate;
		// Drawn at 36 frames to the cutscene; the last four, where the lid falls, wait until the music is over.
		const FSpireFrame* Body=bUlt?Organ(Look,16,Alpha*36/32):nullptr;
		for(const int32 L:{Look,0}) if(!Body) Body=Organ(L,LookRow(bUlt||Clip==ESpireClip::CastB||Clip==ESpireClip::CastC?ESpireClip::Cast:Clip),Alpha);
		return Body?*Body:Actor(ESpireSkin(0),Clip,Alpha);
	}
	if(Who>=SpireHero::Late) { const FSpireFrame* Body=Saw(SawForm,Look,Clip,Alpha); return Body?*Body:Actor(ESpireSkin(0),Clip,Alpha); }
	int32 Index=LookSheet(Who,Look);
	if(!bLoaded[Index]) Index=LookSheet(Who,0);
	if(!bLoaded[Index]) return Actor(ESpireSkin(Who%SpireHeroCount),Clip,Alpha);
	const int32 Row=LookRow(Clip), Kept=Index<NewSheet?Index:Index-NewSheet+40;
	const int32 First=SheetClips[Kept][Row][0], Num=SheetClips[Kept][Row][1];
	const bool bWorn=Who==SpireHero::Fashion&&Index==LookSheet(Who,0)&&Look==0&&Wear>=0&&bLoaded[Wear];
	const int32 At=First+FMath::Clamp(FMath::FloorToInt(Alpha*Num),0,Num-1);
	const FSpireFrame& Body=Painted[(bWorn?WearFirst+(Wear-WearSheet)*int32(UE_ARRAY_COUNT(WearFrames)):SheetFirst[Index])+At];
	return Armed.Who==Who&&Armed.Look==Look&&Index==LookSheet(Who,Look)?WithArm(Body,At):Body;
}
const FSpireFrame& FSpireArt::Actor(ESpireSkin Skin,ESpireClip Clip,float Alpha) const
{
	const FClip* C=&Clips[int32(Skin)][int32(Clip)];
	if(!C->Num) C=&Clips[int32(Skin)][int32(ESpireClip::Idle)];
	return Frames[C->First+FMath::Clamp(FMath::FloorToInt(Alpha*C->Num),0,C->Num-1)];
}
