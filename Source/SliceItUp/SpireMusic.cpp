#include "SpireSound.h"
#include "Misc/ScopeLock.h"

// The score, composed for this game and played by the little orchestra below.
// Rooftops, hall, caves and the fight layer are four arrangements of the same sixteen bars, so the
// mixer can move between them at any moment without losing the beat.

namespace
{
	constexpr float MusicRate=FSpireMixer::Rate*.5f;
	float Pitch(float Semitone) { return 146.83f*FMath::Pow(2.f,Semitone/12.f); } // from D3

	struct FTable { int32 Key; TArray<float> W; };

	struct FScore
	{
		TArray<float> L, R;
		TArray<FTable> Tables;
		uint32 Seed=9001;
		float Beat;

		FScore(float Bpm,int32 Beats):Beat(60.f/Bpm) { L.Init(0.f,int32(Beats*Beat*MusicRate)); R=L; }
		float White() { Seed=Seed*196314165u+907633515u; return float(Seed>>8)/8388608.f-1.f; }
		void Put(int32 I,float V,float Pan)
		{
			I%=L.Num();
			L[I]+=V*(1-Pan)*.5f; R[I]+=V*(1+Pan)*.5f;
		}
		/** One cycle of a wave: Kind 0 string-like, 1 hollow, 2 an open vowel at the given pitch. */
		int32 Wave(int32 Kind,float F,int32 Most)
		{
			const int32 Num=FMath::Clamp(FMath::FloorToInt(8500/F),1,Most);
			const int32 Key=Kind*1000000+Num*1000+(Kind==2?int32(F*.5f):0);
			for(int32 I=0;I<Tables.Num();I++) if(Tables[I].Key==Key) return I;
			FTable T; T.Key=Key; T.W.Init(0.f,1025);
			for(int32 K=1;K<=Num;K++)
			{
				float A=1.f/K;
				if(Kind==1) A=K%2?1.f/(K*K):.12f/K;
				if(Kind==2)
				{
					auto Peak=[&](float C,float W,float G){ return G*FMath::Exp(-FMath::Square((K*F-C)/W)); };
					A=.07f/K+Peak(680,170,1)+Peak(1120,190,.55f)+Peak(2600,350,.16f)+(K==1?.5f:0);
				}
				for(int32 I=0;I<1025;I++) T.W[I]+=A*FMath::Sin(2*PI*K*I/1024.f);
			}
			return Tables.Add(T);
		}
		/** Sustained voice. Bright opens with Swell; two players per side, slightly apart. */
		void Hold(int32 Kind,float At,float Len,float Semi,float Amp,float Attack,float Release,int32 Bright,float Wide=.7f,float Shake=0)
		{
			const float F=Pitch(Semi);
			const int32 Open=Wave(Kind,F,Bright), Shut=Wave(Kind==2?2:1,F,Kind==2?Bright:4);
			const int32 First=int32(At*Beat*MusicRate), Num=int32((Len*Beat+Release)*MusicRate);
			for(int32 P=0;P<3;P++)
			{
				const float Step=F*(1+(P-1)*.0034f)/MusicRate, Pan=(P-1)*Wide;
				float Phase=P*.37f;
				const TArray<float>& WO=Tables[Open].W; const TArray<float>& WS=Tables[Shut].W;
				for(int32 I=0;I<Num;I++)
				{
					const float T=I/MusicRate, Held=Len*Beat;
					const float Rise=FMath::Min(1.f,T/Attack), Fade=T>Held?1-(T-Held)/Release:1.f;
					Phase+=Step*(1+Shake*.006f*FMath::Min(1.f,T*1.5f)*FMath::Sin(T*33+P*2));
					if(Phase>=1) Phase-=1;
					const float X=Phase*1024; const int32 J=int32(X); const float Q=X-J;
					const float Mix=Rise*Fade;
					const float V=(WS[J]+(WS[J+1]-WS[J])*Q)*(1-Mix)+(WO[J]+(WO[J+1]-WO[J])*Q)*Mix;
					Put(First+I,V*Amp*Rise*Rise*Fade*Fade*.4f,Pan);
				}
			}
		}
		/** A plucked string: a burst of noise circulating in a delay line. */
		void Pluck(float At,float Semi,float Amp,float Ring,float Pan=0,float Soft=.5f)
		{
			const float Period=MusicRate/Pitch(Semi)-.5f;
			const int32 N=int32(Period)+2;
			TArray<float> D; D.Init(0.f,N);
			float Last=0;
			for(int32 I=0;I<N;I++) { Last+=(White()-Last)*(1-Soft*.8f); D[I]=Last; }
			const float Loss=FMath::Exp(-6.9f*Period/(Ring*MusicRate));
			const int32 First=int32(At*Beat*MusicRate), Num=int32(Ring*MusicRate);
			float Pos=0, Old=0, Slow=0;
			int32 W=0;
			for(int32 I=0;I<Num;I++)
			{
				float Rd=W-Period; if(Rd<0) Rd+=N;
				const int32 J=int32(Rd); const float Q=Rd-J;
				const float V=D[J%N]*(1-Q)+D[(J+1)%N]*Q;
				D[W]=(V+Old)*.5f*Loss; Old=V;
				W=(W+1)%N;
				Slow+=(V-Slow)*.004f; // no thump in the bass
				Pos=FMath::Min(1.f,I/40.f)*FMath::Min(1.f,(Num-I)/600.f);
				Put(First+I,(V-Slow)*Amp*Pos*1.7f,Pan);
			}
		}
		void Bell(float At,float Semi,float Amp,float Ring,float Pan=0)
		{
			const float Part[]={1,2.01f,2.99f,4.22f,5.43f}, Gain[]={1,.45f,.3f,.16f,.08f};
			const int32 First=int32(At*Beat*MusicRate), Num=int32(Ring*MusicRate);
			for(int32 K=0;K<5;K++)
			{
				// Rotating a point is far cheaper than a sine for every sample.
				const float Turn=2*PI*Pitch(Semi)*Part[K]/MusicRate;
				if(Turn>2.6f) break;
				const float C=FMath::Cos(Turn), S=FMath::Sin(Turn), Loss=FMath::Exp(-(4.5f+K*2.5f)/Num);
				float X=0, Y=Amp*Gain[K];
				for(int32 I=0;I<Num;I++) { const float N=X*C+Y*S; Y=(Y*C-X*S)*Loss; X=N*Loss; Put(First+I,X*FMath::Min(1.f,(Num-I)/500.f),Pan*(K%2?-1:1)); }
			}
		}
		/** A voice that slides from one pitch to another and leans back again, like a saw or a wet glass. */
		void Slide(float At,float Len,float From,float To,float Amp,float Pan=0,float Bright=.35f)
		{
			const int32 First=int32(At*Beat*MusicRate), Num=int32((Len*Beat+.25f)*MusicRate);
			float Phase=0;
			for(int32 I=0;I<Num;I++)
			{
				const float T=I/MusicRate, K=float(I)/Num, Glide=FMath::Min(1.f,K*2.6f);
				const float Semi=From+(To-From)*Glide*Glide*(3-2*Glide)+.16f*FMath::Sin(T*31)*FMath::Min(1.f,T*2);
				Phase+=Pitch(Semi)/MusicRate; if(Phase>=1) Phase-=1;
				const float S=FMath::Sin(Phase*2*PI), V=S+Bright*FMath::Sin(Phase*4*PI)+Bright*.4f*FMath::Sin(Phase*6*PI);
				Put(First+I,V*Amp*FMath::Min(1.f,T*14)*FMath::Min(1.f,(1-K)*5),Pan);
			}
		}
		/** Hands together: three quick bursts and a short tail. */
		void Clap(float At,float Amp,float Pan=0)
		{
			for(int32 K=0;K<3;K++) Hiss(At+K*.011f/Beat,.03f,Amp*.8f,false,Pan+(K-1)*.2f);
			Hiss(At+.036f/Beat,.13f,Amp,false,Pan);
		}
		/** Skin drum: a falling note, the slap of the hand and the room it moves. */
		void Drum(float At,float From,float To,float Len,float Amp,float Slap=.4f,float Pan=0)
		{
			const int32 First=int32(At*Beat*MusicRate), Num=int32(Len*MusicRate);
			float Phase=0, Low=0;
			for(int32 I=0;I<Num;I++)
			{
				const float T=I/MusicRate, K=T/Len;
				Phase+=(To+(From-To)*FMath::Exp(-T*26))/MusicRate;
				Low+=(White()-Low)*.35f;
				const float V=FMath::Sin(Phase*2*PI)*FMath::Exp(-5*K)+Low*Slap*FMath::Exp(-T*60);
				Put(First+I,V*Amp*FMath::Min(1.f,I/12.f)*FMath::Min(1.f,(1-K)*12),Pan);
			}
		}
		/** Brushed or struck noise: hats, shakers and cymbal swells. Swell grows towards its end. */
		void Hiss(float At,float Len,float Amp,bool bSwell=false,float Pan=0)
		{
			const int32 First=int32(At*Beat*MusicRate), Num=int32(Len*MusicRate);
			float Low=0;
			for(int32 I=0;I<Num;I++)
			{
				const float K=float(I)/Num, W=White();
				Low+=(W-Low)*.55f;
				Put(First+I,(W-Low)*Amp*(bSwell?K*K*FMath::Min(1.f,(1-K)*30):FMath::Exp(-6*K)),Pan*(I%2?1:.6f));
			}
		}
		/** Reverb that wraps with the loop, then levelling and storage. */
		void Finish(FSpireLayer& Out,float Room,float Wet,float Loud)
		{
			FSpireRoom Hall;
			Hall.Set(.5f,Room,.35f);
			const int32 N=L.Num();
			TArray<float> WL, WR; WL.Init(0.f,N); WR.Init(0.f,N);
			for(int32 Pass=0;Pass<2;Pass++)
				for(int32 I=Pass?0:FMath::Max(0,N-int32(MusicRate*4));I<N;I++)
				{
					float A,B; Hall.Step(L[I],R[I],A,B);
					if(Pass) { WL[I]=A; WR[I]=B; }
				}
			double Sum=0;
			for(int32 I=0;I<N;I++) { L[I]+=WL[I]*Wet; R[I]+=WR[I]*Wet; Sum+=L[I]*L[I]+R[I]*R[I]; }
			const float Scale=Loud/FMath::Max(.0001f,FMath::Sqrt(float(Sum/(2.0*N))));
			Out.Data.SetNumUninitialized(N*2);
			for(int32 I=0;I<N;I++) for(int32 C=0;C<2;C++)
			{
				float V=(C?R[I]:L[I])*Scale;
				const float A=FMath::Abs(V);
				if(A>.5f) V=FMath::Sign(V)*(.5f+(A-.5f)/(1+(A-.5f)*2.2f));
				Out.Data[I*2+C]=int16(FMath::Clamp(V,-1.f,1.f)*32000);
			}
		}
	};

	// The Spire theme: semitones from D, lengths in beats.
	struct FNote { int32 Semi; float Len; };
	constexpr int32 Quiet=-99;
	const FNote Theme[]={
		{0,1.5f},{7,.5f},{8,1},{7,1},   {3,2},{5,1},{2,1},   {0,1.5f},{3,.5f},{10,1},{8,1},   {7,3},{Quiet,1},
		{12,1.5f},{10,.5f},{8,1},{7,1}, {8,1},{5,1},{3,2},   {2,1},{3,1},{5,1},{-2,1},        {0,3},{Quiet,1},
		{3,1},{7,1},{10,2},             {10,1.5f},{12,.5f},{14,2}, {15,1},{14,1},{10,1},{12,1}, {12,3},{7,1},
		{8,1},{10,1},{12,1},{15,1},     {14,2},{10,2},       {11,2},{7,1},{8,1},              {7,3},{Quiet,1}};
	const int32 Root[16]={0,-4,-7,-5, 0,-4,-2,0, 3,-2,-7,0, -4,-2,-5,-5};
	// Third above each root: 3 minor, 4 major.
	const int32 Third[16]={3,4,3,4, 3,4,4,3, 4,4,3,3, 4,4,4,4};
	template<class F> void Sing(F&& Play)
	{
		float At=0;
		for(const FNote& N:Theme) { if(N.Semi!=Quiet) Play(At,N.Semi,N.Len); At+=N.Len; }
	}
	int32 Tone(int32 Bar,int32 Step) { const int32 T[]={0,Third[Bar],7,12}; return Root[Bar]+T[((Step%4)+4)%4]+12*(Step/4); }

	void Rooftops(FSpireLayer& Out)
	{
		// Open air: running harp, high strings and the tune in the clear.
		FScore S(88,64);
		for(int32 B=0;B<16;B++)
		{
			const float At=B*4;
			S.Hold(0,At,4,Root[B]-12,.17f,.5f,.8f,8,.3f);
			S.Hold(0,At,4,Root[B]+12+Third[B],.055f,.9f,1,14,.9f,.6f); S.Hold(0,At,4,Root[B]+19,.05f,1.1f,1,14,.9f,.6f);
			const int32 Run[]={0,2,3,4,5,4,3,2};
			for(int32 K=0;K<8;K++) S.Pluck(At+K*.5f,Tone(B,Run[K])+12,.2f-(K%2)*.05f,1.3f,(K-3.5f)*.17f,.35f);
			if(B%4==3) S.Hiss(At+2,1.3f,.05f,true);
		}
		Sing([&](float At,int32 N,float Len){ S.Hold(1,At,Len*.94f,N+12,.24f,.05f,.3f,9,.25f,1); if(Len>1) S.Bell(At,N+24,.035f,2,.4f); });
		S.Finish(Out,.80f,.32f,.105f);
	}
	void Hall(FSpireLayer& Out)
	{
		// Lamplight on stone: low strings, a slow heartbeat, a plucked melody with cello answering.
		FScore S(88,64);
		for(int32 B=0;B<16;B++)
		{
			const float At=B*4;
			S.Hold(0,At,4,Root[B]-12,.26f,.35f,.8f,10,.35f); S.Hold(0,At,4,Root[B]-5,.10f,.6f,.8f,9,.6f);
			S.Hold(0,At,4,Root[B]+Third[B],.075f,.8f,.9f,10,.8f,.5f);
			S.Drum(At,96,43,.8f,.62f,.25f); S.Drum(At+2.5f,88,44,.6f,.34f,.2f,.2f); if(B%2) S.Drum(At+3.5f,92,46,.5f,.24f,.2f,-.2f);
			for(int32 K=0;K<4;K++) S.Pluck(At+K+.5f,Tone(B,K+1),.12f,1.1f,K%2?.45f:-.45f,.6f);
			if(B%4==0) S.Bell(At,Root[B]+24,.05f,4,-.3f);
		}
		Sing([&](float At,int32 N,float Len){ S.Pluck(At,N+12,.42f,FMath::Min(3.f,1+Len*.6f),-.1f,.3f); if(At>=32) S.Hold(0,At,Len*.95f,N,.12f,.09f,.35f,12,.3f,1); });
		S.Finish(Out,.86f,.36f,.11f);
	}
	void Caves(FSpireLayer& Out)
	{
		// Under the stone: breath-like voices, glassy bells and long low tones.
		FScore S(88,64);
		for(int32 B=0;B<16;B++)
		{
			const float At=B*4;
			S.Hold(1,At,4,Root[B]-24,.34f,.7f,1.2f,6,.2f); S.Hold(2,At,4,Root[B],.09f,1.1f,1.4f,16,.9f,.7f); S.Hold(2,At,4,Root[B]+7,.065f,1.4f,1.4f,16,.9f,.7f);
			if(B%2) S.Hold(2,At,4,Root[B]+Third[B]+12,.035f,1.5f,1.6f,14,1,.9f);
			const float Off[]={.5f,1.75f,3.25f};
			for(int32 K=0;K<3;K++) S.Bell(At+Off[K],Tone(B,(K*3+B)%5)+24,.045f,3,(K-1)*.7f);
			S.Drum(At,62,34,1.5f,.42f,.06f);
		}
		Sing([&](float At,int32 N,float Len){ if(Len>=1.5f) { S.Bell(At,N+12,.15f,3.4f,.15f); S.Bell(At+.75f,N+12,.05f,2.6f,-.5f); } else S.Bell(At,N+12,.085f,2,.1f); });
		S.Finish(Out,.93f,.62f,.105f);
	}
	void Fight(FSpireLayer& Out)
	{
		// Laid over whichever of the three is playing.
		FScore S(88,64);
		for(int32 B=0;B<16;B++)
		{
			const float At=B*4;
			const float Hits[]={0,.75f,1.5f,2,2.75f,3.5f};
			for(int32 K=0;K<6;K++) S.Drum(At+Hits[K],K%3?150:118,K%3?74:46,K%3?.32f:.6f,K%3?.42f:.85f,.55f,K%2?.35f:-.2f);
			S.Drum(At+1,230,150,.2f,.4f,1.5f,.1f); S.Drum(At+3,230,150,.2f,.45f,1.5f,.1f);
			const int32 Line[]={0,0,3,0,2,0,1,2};
			for(int32 K=0;K<16;K++) { S.Hold(0,At+K*.25f,.13f,Tone(B,Line[K/2])-(K%4==0?12:0),K%4?.13f:.2f,.012f,.06f,15,.55f); S.Hiss(At+K*.25f,.05f,K%4==2?.12f:.06f,false,.5f); }
			if(B%2==0) { S.Hold(0,At,1.4f,Root[B]+12,.15f,.07f,.4f,18,.6f); S.Hold(0,At,1.4f,Root[B]+7,.13f,.07f,.4f,18,.6f); }
			if(B%4==3) { for(int32 K=0;K<6;K++) S.Drum(At+3+K/6.f,190-K*12.f,90-K*6.f,.25f,.3f+K*.07f,.5f,K%2?.4f:-.4f); S.Hiss(At+1.5f,1.7f,.11f,true); }
		}
		S.Finish(Out,.72f,.16f,.115f);
	}
	void Title(FSpireLayer& Out)
	{
		// Slow and wide: the tune's first half over voices, with the harp counting time.
		FScore S(66,32);
		for(int32 B=0;B<8;B++)
		{
			const float At=B*4;
			S.Hold(0,At,4,Root[B]-12,.2f,.6f,1.2f,8,.3f); S.Hold(2,At,4,Root[B]+Third[B],.07f,1.1f,1.4f,16,.9f,.7f); S.Hold(2,At,4,Root[B]+7,.07f,1.3f,1.4f,16,.9f,.7f);
			const int32 Run[]={0,2,3,5,4,3,2,1};
			for(int32 K=0;K<8;K++) S.Pluck(At+K*.5f,Tone(B,Run[K]),.2f,1.9f,(K-3.5f)*.14f,.6f);
			if(B%2==0) S.Drum(At,70,36,1.6f,.4f,.08f);
			if(B%4==3) S.Hiss(At+1.5f,2,.05f,true);
		}
		Sing([&](float At,int32 N,float Len){ if(At>=32) return; S.Hold(0,At,Len*.96f,N+12,.12f,.12f,.45f,11,.35f,1.1f); S.Bell(At,N+24,.05f,2.6f,.3f); });
		S.Finish(Out,.90f,.5f,.105f);
	}
	const int32 WardenRoot[16]={0,0,1,0, 0,0,-4,-5, 5,5,3,1, 0,-2,1,-5};
	void Warden(FSpireLayer& Out)
	{
		// The same tune turned to iron: half speed in the brass over a galloping bass.
		FScore S(144,64);
		for(int32 B=0;B<16;B++)
		{
			const float At=B*4; const int32 Q=WardenRoot[B];
			for(int32 K=0;K<4;K++)
			{
				S.Hold(0,At+K,.42f,Q-24,.34f,.01f,.05f,18,.2f); S.Hold(0,At+K+.5f,.2f,Q-24,.26f,.01f,.04f,18,.2f); S.Hold(0,At+K+.75f,.2f,Q-(K==3?12:24),.26f,.01f,.04f,18,.2f);
				S.Drum(At+K,150,44,.4f,K%2?.6f:1,.5f);
				S.Hiss(At+K,.05f,.09f,false,.5f); S.Hiss(At+K+.5f,.09f,.15f,false,-.4f);
			}
			S.Drum(At+1,240,165,.2f,.7f,2.1f); S.Drum(At+3,240,165,.2f,.75f,2.1f); S.Drum(At+2.5f,120,48,.4f,.6f,.4f);
			S.Hold(2,At,4,Q,.12f,.12f,.4f,18,.9f,.5f); S.Hold(2,At,4,Q+7,.09f,.12f,.4f,18,.9f,.5f);
			if(B%4==3) { for(int32 K=0;K<8;K++) S.Drum(At+2+K*.25f,210-K*10.f,100-K*5.f,.25f,.45f+K*.06f,.7f,K%2?.5f:-.5f); S.Hiss(At+.5f,1.4f,.16f,true); }
			if(B%8==0) S.Hiss(At,1.6f,.2f);
		}
		float At=0;
		for(int32 I=0;I<14;I++)
		{
			const int32 N=Theme[I].Semi; const float Len=Theme[I].Len*2;
			if(N!=Quiet) { S.Hold(0,At,Len*.9f,N,.2f,.07f,.22f,20,.5f,.4f); S.Hold(0,At,Len*.9f,N+12,.13f,.07f,.22f,16,.7f,.4f); }
			At+=Len;
		}
		S.Finish(Out,.78f,.22f,.135f);
	}
	void Fury(FSpireLayer& Out)
	{
		// Joins when the Warden is close to falling.
		FScore S(144,64);
		for(int32 B=0;B<16;B++)
		{
			const float At=B*4; const int32 Q=WardenRoot[B];
			const int32 Run[]={12,15,19,24,19,15,12,7};
			for(int32 K=0;K<16;K++) S.Pluck(At+K*.25f,Q+Run[K%8]+(K>=8?0:12),K%4?.2f:.3f,.6f,K%2?.6f:-.6f,.15f);
			for(int32 K=0;K<2;K++) { S.Hold(2,At+K*2,1.7f,Q+12,.12f,.05f,.2f,16,1,.9f); S.Hold(2,At+K*2,1.7f,Q+(K?20:19),.1f,.05f,.2f,14,1,.9f); }
			for(int32 K=0;K<8;K++) S.Drum(At+K*.5f+.25f,175,95,.18f,.3f,.7f,K%2?.6f:-.6f);
		}
		S.Finish(Out,.80f,.25f,.085f);
	}

	// The six other places. Each has a tune, a bass line and a tempo of its own, set three ways:
	// walking, a layer for fights on top of it in the same time, and the guardian's own battle.
	struct FPlace
	{
		float Bpm, BossBpm;
		int32 Metre, Bars;
		int32 Root[8];
		int32 Third[8];
		const FNote* Tune;
		int32 Notes;
	};
	// Nursery: a music box in three, with one note always slightly wrong.
	const FNote BoxTune[]={{12,1},{15,1},{19,1},{20,2},{19,1},{18,1},{15,1},{12,1},{14,3},{12,1},{15,1},{19,1},{24,2},{22,1},{20,1},{19,1},{14,1},{12,3}};
	// Hills: five notes, long breaths.
	const FNote HillTune[]={{7,2},{9,1},{12,1},{14,3},{12,1},{9,2},{7,1},{4,1},{2,4},{4,2},{7,1},{9,1},{12,3},{14,1},{16,2},{14,1},{12,1},{9,4}};
	// Station: a commuter's whistle over the rails.
	const FNote RailTune[]={{7,.5f},{Quiet,.5f},{7,.5f},{10,1},{12,1.5f},{10,1},{7,.5f},{6,.5f},{5,2},{3,.5f},{Quiet,.5f},{3,.5f},{5,1},{7,1.5f},{Quiet,4},
		{12,.5f},{Quiet,.5f},{12,.5f},{15,1},{17,1.5f},{15,1},{12,.5f},{10,.5f},{12,2},{10,.5f},{7,.5f},{5,1},{3,2},{0,2},{Quiet,2}};
	// Hush: hardly there.
	const FNote HushTune[]={{19,3},{Quiet,1},{16,1},{14,3},{11,4},{Quiet,2},{12,2},{19,3},{Quiet,1},{21,1},{16,3},{14,4},{Quiet,4}};
	// Orchard: a waltz whose notes roll downhill.
	const FNote FruitTune[]={{16,2},{12,1},{14,2},{9,1},{12,1},{14,1},{16,1},{19,3},{21,2},{16,1},{17,2},{12,1},{14,1},{12,1},{11,1},{12,3}};
	// Laundry: washboard gossip in a sharp little scale.
	const FNote WashTune[]={{0,.5f},{1,.5f},{4,1},{5,.5f},{4,.5f},{1,1},{0,1.5f},{Quiet,2.5f},{7,.5f},{8,.5f},{7,1},{5,.5f},{4,.5f},{5,1},{4,1.5f},{Quiet,2.5f},
		{12,.5f},{11,.5f},{8,1},{7,.5f},{8,.5f},{7,1},{5,1.5f},{Quiet,2.5f},{4,.5f},{5,.5f},{7,.5f},{5,.5f},{4,.5f},{1,.5f},{0,1},{0,1.5f},{Quiet,2.5f}};
	const FPlace Places[6]={
		{104,150,3,8,{0,-4,-6,-5,0,-4,-7,0},{3,4,3,4,3,4,3,3},BoxTune,int32(UE_ARRAY_COUNT(BoxTune))},
		{72,132,4,8,{0,-3,-5,-5,0,-3,-5,-3},{4,3,4,4,4,3,4,3},HillTune,int32(UE_ARRAY_COUNT(HillTune))},
		{132,156,4,8,{0,0,5,3,0,0,-2,0},{3,3,3,4,3,3,4,3},RailTune,int32(UE_ARRAY_COUNT(RailTune))},
		{58,138,4,8,{0,-3,-8,-5,0,-3,-8,-5},{4,3,4,4,4,3,4,4},HushTune,int32(UE_ARRAY_COUNT(HushTune))},
		{112,154,3,8,{0,-3,5,-5,0,-3,2,0},{4,3,4,4,4,3,3,4},FruitTune,int32(UE_ARRAY_COUNT(FruitTune))},
		{108,148,4,8,{0,1,0,-2,0,1,5,0},{4,4,4,3,4,4,3,4},WashTune,int32(UE_ARRAY_COUNT(WashTune))}};
	template<class F> void Whistle(const FPlace& P,int32 Rounds,F&& Play)
	{
		const float Whole=float(P.Bars*P.Metre);
		for(int32 R=0;R<Rounds;R++)
		{
			float At=R*Whole;
			for(int32 I=0;I<P.Notes&&At<(R+1)*Whole-.01f;I++) { if(P.Tune[I].Semi!=Quiet) Play(At,P.Tune[I].Semi,P.Tune[I].Len,R); At+=P.Tune[I].Len; }
		}
	}
	int32 Rounds(int32 Place) { return Place==3?1:2; }
	int32 Chord(const FPlace& P,int32 Bar,int32 Step) { const int32 T[]={0,P.Third[Bar%8],7,12}; return P.Root[Bar%8]+T[((Step%4)+4)%4]+12*(Step/4); }

	#include "SpireScores.inl"

	void Walking(int32 Place,FSpireLayer& Out)
	{
		if(Place>=FirstLate) { LateWalking(Place,Out); return; }
		const FPlace& P=Places[Place];
		const int32 Bars=P.Bars*Rounds(Place), M=P.Metre;
		FScore S(P.Bpm,Bars*M);
		for(int32 B=0;B<Bars;B++)
		{
			const float At=float(B*M); const int32 Q=P.Root[B%8], T=P.Third[B%8];
			switch(Place)
			{
			case 0:
				S.Hold(2,At,3,Q,.06f,.9f,1.2f,14,.9f,.8f); S.Hold(1,At,3,Q-24,.18f,.4f,.8f,5,.2f);
				for(int32 K=0;K<6;K++) S.Bell(At+K*.5f,Chord(P,B,K%4)+24,K?.045f:.08f,1.6f,(K-2.5f)*.25f);
				if(B%4==3) S.Bell(At+2.5f,Q+25,.04f,2.6f,.8f);
				S.Drum(At,240,190,.06f,.10f,.5f,.4f); S.Drum(At+1,300,240,.05f,.07f,.5f,-.4f); S.Drum(At+2,300,240,.05f,.07f,.5f,-.4f);
				break;
			case 1:
				S.Hold(0,At,4,Q-12,.15f,1,1.4f,8,.4f); S.Hold(0,At,4,Q+T,.06f,1.3f,1.4f,11,.9f,.6f); S.Hold(0,At,4,Q+7,.06f,1.5f,1.4f,11,.9f,.6f);
				for(int32 K=0;K<4;K++) S.Pluck(At+K+(K%2?.5f:0.f),Chord(P,B,(K*2+B)%4)+12,.2f,2.4f,(K-1.5f)*.35f,.45f);
				if(B%2) S.Hiss(At+1,2.6f,.035f,true,.5f);
				if(B%4==0) S.Drum(At,74,40,1.6f,.34f,.08f);
				break;
			case 2:
				for(int32 K=0;K<4;K++)
				{
					// Clack-clack over the joints, and a bass that never sits down.
					S.Drum(At+K,118,60,.16f,.42f,.5f,-.15f); S.Drum(At+K+.16f,140,80,.1f,.24f,.5f,.15f);
					S.Hiss(At+K+.5f,.06f,.12f,false,.4f); S.Hiss(At+K+.75f,.04f,.06f,false,-.4f);
					const int32 Step[]={0,7,10,7}; S.Pluck(At+K,Q-12+Step[K],.5f,.5f,0,.75f);
					if(K%2) { S.Pluck(At+K+.5f,Q+T+12,.13f,.35f,.5f,.3f); S.Pluck(At+K+.5f,Q+10+12,.13f,.35f,.5f,.3f); }
				}
				S.Hold(0,At,4,Q+T,.035f,.7f,.6f,9,.9f,.5f); S.Hold(0,At,4,Q+10,.035f,.7f,.6f,9,.9f,.5f);
				if(B%8==7) { S.Hold(1,At+2,1.6f,19,.09f,.08f,.3f,9,.5f,.4f); S.Hold(1,At+2,1.6f,22,.08f,.08f,.3f,9,.5f,.4f); }
				break;
			case 3:
				S.Hold(2,At,4,Q,.03f,2,2.6f,14,.9f,.5f); S.Hold(1,At,4,Q-24,.09f,1.8f,2.4f,4,.2f);
				if(B%2==0) S.Bell(At+3.5f,Q+31,.03f,5,-.6f);
				break;
			case 4:
				S.Pluck(At,Q-12,.44f,1.4f,-.1f,.7f);
				for(int32 K=1;K<3;K++) { S.Pluck(At+K,Q+T,.17f,.7f,.35f,.45f); S.Pluck(At+K,Q+7,.17f,.7f,.45f,.45f); }
				S.Hold(0,At,3,Q+7,.045f,.6f,.7f,10,.9f,.8f); S.Drum(At,90,48,.5f,.3f,.2f); if(B%2) S.Hiss(At+2.5f,.09f,.05f,false,-.5f);
				break;
			default:
				S.Clap(At+1,.26f,.15f); S.Clap(At+3,.26f,-.15f);
				if(B%4==3) S.Clap(At+3.5f,.18f,.3f);
				for(int32 K=0;K<8;K++) S.Hiss(At+K*.5f+(K%2?.09f:0.f),K%2?.05f:.11f,K%2?.05f:.09f,K%2==0,.35f);
				S.Drum(At,104,50,.3f,.6f,.3f); S.Drum(At+2.59f,104,54,.25f,.4f,.3f);
				S.Pluck(At,Q-12,.42f,.6f,0,.7f); S.Pluck(At+1.59f,Q-5,.3f,.4f,0,.7f); S.Pluck(At+2.59f,Q-12,.36f,.5f,0,.7f);
				if(B%2) S.Pluck(At+3.59f,Q+T,.2f,.4f,.4f,.4f);
				break;
			}
		}
		Whistle(P,Rounds(Place),[&](float At,int32 N,float Len,int32 R)
		{
			switch(Place)
			{
			case 0: S.Bell(At,N+12,.15f,2.2f,-.1f); if(R) S.Hold(1,At,Len*.9f,N,.06f,.12f,.4f,7,.4f,1); break;
			case 1: S.Hold(1,At,Len*.95f,N+12,.17f,.1f,.6f,7,.2f,1.2f); if(R) S.Pluck(At,N,.24f,2.4f,-.3f,.4f); break;
			case 2:
				// The tune, and the same tune arriving three beats late.
				S.Hold(0,At,Len*.8f,N+12,.12f,.02f,.1f,13,.25f,.6f); S.Hold(1,At,Len*.8f,N+12,.1f,.02f,.1f,9,.2f,.3f); S.Hold(1,At+3,Len*.7f,N+24,.045f,.04f,.3f,8,.9f,.5f);
				break;
			case 3: S.Bell(At,N+12,.11f,5,(R?.3f:-.2f)); S.Slide(At,Len,N+24,N+24,.012f,.5f,.1f); break;
			case 4: S.Slide(At,Len*.95f,N+(Len>1.5f?1.6f:.7f),float(N),.12f,-.15f); if(R) S.Bell(At,N+12,.06f,1.6f,.4f); break;
			default: S.Pluck(At,N+12,.36f,.55f,-.2f,.2f); S.Hold(1,At,FMath::Min(Len,.6f)*.8f,N,.13f,.015f,.08f,11,.15f,.3f); if(R) S.Pluck(At,N+24,.12f,.4f,.5f,.1f); break;
			}
		});
		const float Size[]={.86f,.84f,.7f,.95f,.82f,.66f}, Wet[]={.42f,.4f,.18f,.8f,.32f,.14f};
		S.Finish(Out,Size[Place],Wet[Place],Place==3?.075f:.108f);
	}
	void Brawl(int32 Place,FSpireLayer& Out)
	{
		const FPlace& P=PlaceOf(Place);
		const bool bLate=Place>=FirstLate;
		const int32 Bars=P.Bars*(bLate?LateRounds(Place):Rounds(Place)), M=P.Metre;
		FScore S(P.Bpm,Bars*M);
		// The slow places fight at double time.
		const int32 Fast=Place==1||Place==3||(bLate&&P.Bpm<90)?2:1;
		for(int32 B=0;B<Bars;B++) for(int32 K=0;K<M*Fast;K++)
		{
			const float Unit=1.f/Fast, At=B*M+K*Unit; const int32 Q=P.Root[B%8];
			const bool bDown=K==0, bBack=M==3?K==2:M>4?LateBack(M,K):K%2==1;
			S.Drum(At,132,46,.4f,bDown?.95f:.55f,.5f);
			if(bBack) { S.Drum(At,235,160,.2f,.5f,1.9f,.1f); if(Place==5) S.Clap(At,.3f,-.2f); }
			for(int32 J=0;J<4;J++)
			{
				S.Hold(0,At+J*Unit*.25f,Unit*.12f,Chord(P,B,(J*3+K)%4)-12,J?.12f:.19f,.01f,.05f,15,.5f);
				if(Place==0) S.Bell(At+J*Unit*.25f,Chord(P,B,(J+K)%4)+36,.03f,.5f,J%2?.6f:-.6f);
				else S.Hiss(At+J*Unit*.25f,.05f,J==2?.13f:.06f,false,.4f);
			}
			if(bLate&&K%Fast==0) LateAccent(Place,S,P,B,K/Fast,At,false);
			if(bDown&&B%2==0) { S.Hold(0,At,1.2f,Q+12,.15f,.05f,.3f,17,.6f); S.Hold(0,At,1.2f,Q+7,.13f,.05f,.3f,17,.6f); if(Place==3) S.Hold(2,At,3.4f,Q+P.Third[B%8]+12,.12f,.3f,.5f,16,.9f,.7f); }
			if(B%4==3&&K==M*Fast-1) for(int32 J=0;J<4;J++) S.Drum(At+J*Unit*.25f,205-J*18.f,95-J*8.f,.22f,.4f+J*.08f,.6f,J%2?.4f:-.4f);
		}
		S.Finish(Out,.72f,.17f,.105f);
	}
	void Guardian(int32 Place,FSpireLayer& Out)
	{
		// The place's own tune, wide awake.
		const FPlace& P=PlaceOf(Place);
		const bool bLate=Place>=FirstLate;
		const int32 M=P.Metre, Bars=P.Bars*2;
		FScore S(P.BossBpm,Bars*M);
		for(int32 B=0;B<Bars;B++)
		{
			const float At=float(B*M); const int32 Q=P.Root[B%8]-(B%8==6?1:0), T=P.Third[B%8];
			for(int32 K=0;K<M;K++)
			{
				S.Drum(At+K,152,43,.4f,K?.72f:1.05f,.55f); S.Hiss(At+K+.5f,.09f,.15f,false,-.4f); S.Hiss(At+K,.05f,.08f,false,.5f);
				S.Hold(0,At+K,.4f,Q-24,.34f,.01f,.05f,17,.2f); S.Hold(0,At+K+.5f,.2f,Q-24,.26f,.01f,.04f,17,.2f); S.Hold(0,At+K+.75f,.2f,Q-(K==M-1?12:24),.26f,.01f,.04f,17,.2f);
				if(M==3?K==2:M>4?LateBack(M,K):K%2==1) S.Drum(At+K,242,165,.2f,.74f,2.1f);
				if(Place==5&&K%2) S.Clap(At+K+.5f,.26f,.3f);
				if(Place==2) S.Drum(At+K+.17f,150,86,.1f,.3f,.6f,.5f);
				if(Place==1) S.Drum(At+K+.66f,120,70,.3f,.4f,.3f,-.5f);
				if(bLate) LateAccent(Place,S,P,B,K,At+K,true);
				for(int32 J=0;J<2;J++)
				{
					if(Place==0) S.Bell(At+K+J*.5f,Chord(P,B,K*2+J)+24,.055f,.7f,J?.5f:-.5f);
					if(Place==3) S.Bell(At+K+J*.5f,Chord(P,B,(K*2+J)%4)+36,.035f,1.1f,J?.7f:-.7f);
					if(Place==1||Place==4) S.Pluck(At+K+J*.5f,Chord(P,B,(K*2+J)%4)+12,.22f,.7f,J?.5f:-.5f,.25f);
				}
			}
			S.Hold(2,At,float(M),Q,.11f,.12f,.4f,17,.9f,.5f); S.Hold(2,At,float(M),Q+T,.09f,.12f,.4f,17,.9f,.5f); S.Hold(2,At,float(M),Q+7,.08f,.12f,.4f,17,.9f,.5f);
			if(B%4==3) { for(int32 K=0;K<6;K++) S.Drum(At+M-1.5f+K*.25f,215-K*14.f,100-K*7.f,.25f,.5f+K*.06f,.7f,K%2?.5f:-.5f); S.Hiss(At+M-2.f,1.1f,.15f,true); }
			if(B%8==0) S.Hiss(At,1.7f,.2f);
		}
		Whistle(P,2,[&](float At,int32 N,float Len,int32 R)
		{
			S.Hold(0,At,Len*.9f,N,.2f,.03f,.14f,19,.5f,.4f); S.Hold(0,At,Len*.9f,N+12,.12f,.03f,.14f,16,.7f,.4f);
			if(R) S.Hold(2,At,Len*.9f,N+12,.1f,.05f,.2f,16,1,.8f);
			if(Place==4) S.Slide(At,Len,N+13.5f,N+12.f,.07f,.3f);
			if(Place==2) S.Hold(0,At+3,Len*.6f,N+12,.05f,.03f,.2f,12,1,.4f);
		});
		S.Finish(Out,.78f,.22f,.132f);
	}
	// The sawhand's own three pieces, written for this game. Semitones count from D3, as everywhere here.
	void Shift(FSpireLayer& Out)
	{
		// Form one, 104: a work song in shuffle time. Hammer on two and four, a bass that walks home late.
		constexpr int32 Bars=16; FScore S(104,Bars*4);
		const int32 Under[]={0,0,5,3,0,-2,-4,-5};
		for(int32 B=0;B<Bars;B++)
		{
			const float At=B*4.f; const int32 Q=Under[B%8];
			for(int32 K=0;K<4;K++)
			{
				if(K%2==0) S.Drum(At+K,118,48,.3f,.8f,.35f); else { S.Drum(At+K,260,170,.16f,.5f,1.8f); S.Clap(At+K,.22f,.2f); S.Bell(At+K,Q+31,.05f,.5f,-.4f); }
				S.Hiss(At+K,.05f,.09f,false,.4f); S.Hiss(At+K+.67f,.04f,.12f,false,.4f);
			}
			const float When[]={0,1.67f,2,3,3.67f}; const int32 Step[]={0,0,7,10,12};
			for(int32 K=0;K<5;K++) S.Pluck(At+When[K],Q-24+Step[K],.5f,.6f,0,.75f);
			S.Hold(0,At+.67f,.3f,Q+7,.06f,.01f,.08f,12,.7f); S.Hold(0,At+2.67f,.3f,Q+10,.06f,.01f,.08f,12,.7f);
			if(B>=4)
			{
				// Somebody whistling over the machines.
				static const int32 Tune[4][4]={{12,15,17,12},{10,12,7,99},{17,19,22,19},{17,15,12,99}}; const float Beat01[]={0,1.67f,2.67f,3.33f};
				for(int32 K=0;K<4;K++) if(Tune[B%4][K]<90) { S.Pluck(At+Beat01[K],Tune[B%4][K],.26f,.8f,-.25f,.3f); if(B>=8) S.Hold(1,At+Beat01[K],.7f,Tune[B%4][K]+12,.08f,.03f,.2f,6,.3f,1); }
			}
		}
		S.Finish(Out,.72f,.18f,.115f);
	}
	void Redline(FSpireLayer& Out)
	{
		// Form two, 164: sixteenths like a chain at full speed, and a tune that keeps climbing out of it.
		constexpr int32 Bars=16; FScore S(164,Bars*4);
		const int32 Under[]={0,0,1,-2,0,0,3,6};
		for(int32 B=0;B<Bars;B++)
		{
			const float At=B*4.f; const int32 Q=Under[B%8];
			for(int32 K=0;K<4;K++)
			{
				S.Drum(At+K,150,44,.26f,.95f,.6f); if(K%2) { S.Drum(At+K,250,170,.17f,.7f,2.1f); } S.Hiss(At+K+.5f,.07f,.15f,false,-.4f);
				for(int32 J=0;J<4;J++) { const int32 Up[]={0,12,0,7}; S.Hold(0,At+K+J*.25f,.12f,Q-24+(J==3&&K==3?13:Up[J]),J?.2f:.3f,.006f,.04f,17,.35f); }
			}
			if(B%4==3) for(int32 J=0;J<8;J++) S.Drum(At+3+J*.125f,210-J*9.f,100-J*5.f,.14f,.35f+J*.05f,.9f,J%2?.4f:-.4f);
			if(B>=4)
			{
				static const int32 Climb[4][6]={{0,3,6,7,6,3},{1,4,7,8,7,4},{3,6,10,12,10,6},{6,7,10,13,12,7}};
				for(int32 K=0;K<6;K++) { const float W=At+K*.667f; S.Hold(0,W,.5f,Climb[B%4][K]+12,.13f,.01f,.08f,18,.6f,.3f); if(B>=8) S.Hold(0,W+.333f,.25f,Climb[B%4][K]+24,.06f,.01f,.08f,14,.9f); }
			}
			if(B%8==0) S.Hiss(At,1.6f,.2f);
		}
		S.Finish(Out,.68f,.15f,.125f);
	}
	void Overdrive(FSpireLayer& Out)
	{
		// Form three, 132 in seven: too heavy to walk evenly. Low voices, an anvil, and a furnace breathing under it.
		constexpr int32 Bars=12; FScore S(132,Bars*7);
		const int32 Under[]={-3,-3,-2,-3,-3,3,2,-2};
		for(int32 B=0;B<Bars;B++)
		{
			const float At=B*7.f; const int32 Q=Under[B%8]; const float Stomp[]={0,.5f,2,3.5f,4,5.5f};
			for(const float W:Stomp) { S.Drum(At+W,140,36,.42f,1.05f,.6f); S.Hold(0,At+W,.4f,Q-24,.36f,.008f,.08f,20,.3f); S.Hold(0,At+W,.4f,Q-17,.2f,.008f,.08f,18,.5f); }
			for(const float W:{1.f,3.f,5.f,6.f}) { S.Drum(At+W,230,150,.24f,.8f,2.2f); S.Bell(At+W,Q+38,.06f,.7f,W>3?.5f:-.5f); }
			for(int32 K=0;K<14;K++) S.Hiss(At+K*.5f,.05f,K%2?.07f:.13f,false,K%3-1.f);
			S.Hiss(At,3.2f,.08f,true);
			S.Hold(2,At,6.6f,Q,.13f,.3f,.6f,16,.9f,.6f); S.Hold(2,At,6.6f,Q+(B%2?6:7),.11f,.3f,.6f,16,.9f,.6f);
			if(B>=4) { static const int32 Horn[]={12,13,9,15,12}; const float W[]={0,2,3.5f,4,5.5f}; for(int32 K=0;K<5;K++) S.Hold(0,At+W[K],K==4?1.3f:.8f,Horn[(K+B)%5]+Q,.2f,.03f,.14f,19,.6f,.5f); }
			if(B%4==3) for(int32 J=0;J<6;J++) S.Drum(At+5.5f+J*.25f,190-J*14.f,80-J*6.f,.26f,.6f+J*.06f,.8f,J%2?.5f:-.5f);
		}
		S.Finish(Out,.82f,.24f,.135f);
	}
}

void FSpireMixer::BakeForm(int32 Form)
{
	FSpireLayer Fresh;
	if(Form==0) Shift(Fresh); else if(Form==1) Redline(Fresh); else Overdrive(Fresh);
	FScopeLock Guard(&Lock);
	Own[FMath::Clamp(Form,0,2)].Data=MoveTemp(Fresh.Data);
}
void FSpireMixer::BakePlace(int32 Realm,int32 Part)
{
	if(Realm<1||Realm>FirstLate+LateCount) return;
	FSpireLayer Fresh;
	if(Part==0) Walking(Realm-1,Fresh); else if(Part==1) Brawl(Realm-1,Fresh); else Guardian(Realm-1,Fresh);
	FScopeLock Guard(&Lock);
	// Somebody may have walked on while this was being written.
	if(Place!=Realm) return;
	Layers[Local+Part].Data=MoveTemp(Fresh.Data);
}
bool FSpireMixer::Enter(int32 Realm)
{
	FScopeLock Guard(&Lock);
	if(Place==Realm) return false;
	Place=Realm;
	for(int32 K=0;K<3;K++) { Layers[Local+K].Data.Reset(); Layers[Local+K].Gain=Layers[Local+K].Want=0; }
	Position[3]=Position[4]=0;
	return Realm>0;
}

void FSpireMixer::BakeMusic()
{
	void (*const Pieces[Local])(FSpireLayer&)={Title,Rooftops,Hall,Caves,Fight,Warden,Fury};
	for(int32 K=0;K<Local;K++)
	{
		FSpireLayer Fresh;
		Pieces[K](Fresh);
		FScopeLock Guard(&Lock);
		Layers[K].Data=MoveTemp(Fresh.Data);
	}
}
