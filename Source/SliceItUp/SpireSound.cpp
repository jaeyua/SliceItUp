#include "SpireSound.h"
#include "Misc/ScopeLock.h"

namespace
{
	/** A small mono synthesiser that writes into a buffer; with bWrap, tails run over into the start for seamless loops. */
	struct FSynth
	{
		TArray<float>& B;
		float Rate;
		bool bWrap;
		uint32 Seed=22222;

		FSynth(TArray<float>& Out,float Seconds,float InRate=FSpireMixer::Rate,bool bInWrap=false):B(Out),Rate(InRate),bWrap(bInWrap) { B.Init(0.f,int32(Seconds*Rate)); }
		float White() { Seed=Seed*196314165u+907633515u; return float(Seed>>8)/8388608.f-1.f; }
		void Put(int32 I,float V) { if(bWrap) B[I%B.Num()]+=V; else if(I<B.Num()) B[I]+=V; }
		static float Shape(float T,float Len,float Attack) { return FMath::Min(1.f,T/FMath::Max(.0005f,Attack))*FMath::Exp(-5*T/Len)*FMath::Min(1.f,(Len-T)/(Len*.1f)); }

		/** Pitched voice gliding from F0 to F1. More harmonics sound brighter. */
		void Tone(float At,float Len,float F0,float F1,float Amp,float Attack=.002f,int32 Harmonics=1,float Rolloff=1.3f)
		{
			float Phase=0;
			float Level[12];
			for(int32 K=0;K<12;K++) Level[K]=FMath::Pow(K+1.f,-Rolloff);
			const int32 First=int32(At*Rate), Num=int32(Len*Rate);
			for(int32 I=0;I<Num;I++)
			{
				const float T=I/Rate;
				Phase+=(F1+(F0-F1)*FMath::Exp(-6*T/Len))/Rate;
				Phase-=FMath::FloorToInt(Phase);
				float V=0;
				for(int32 K=0;K<Harmonics;K++) V+=FMath::Sin(Phase*(K+1)*2*PI)*Level[K];
				Put(First+I,V*Amp*Shape(T,Len,Attack));
			}
		}
		/** Filtered noise sweeping from F0 to F1. Band 0 is a low-pass, 1 a band-pass. */
		void Noise(float At,float Len,float F0,float F1,float Amp,float Attack=.002f,float Band=1,float Damp=.7f)
		{
			float Low=0, Mid=0;
			const int32 First=int32(At*Rate), Num=int32(Len*Rate);
			for(int32 I=0;I<Num;I++)
			{
				const float T=I/Rate;
				const float F=2*FMath::Sin(PI*FMath::Min(.16f,(F1+(F0-F1)*FMath::Exp(-5*T/Len))/Rate));
				Low+=F*Mid;
				Mid+=F*(White()-Low-Damp*Mid);
				Put(First+I,FMath::Lerp(Low,Mid,Band)*Amp*Shape(T,Len,Attack));
			}
		}
		/** Struck metal: partials that do not line up. */
		void Metal(float At,float Len,float F,float Amp)
		{
			const float Ratio[]={1,1.483f,2.093f,2.71f,3.76f,5.12f};
			for(int32 K=0;K<6;K++) Tone(At,Len/(1+K*.35f),F*Ratio[K],F*Ratio[K],Amp/(1+K*.5f),.001f);
		}
		void Echo(float Delay,float Amount)
		{
			for(int32 I=int32(Delay*Rate);I<B.Num();I++) B[I]+=B[I-int32(Delay*Rate)]*Amount;
		}
		/** Soft clip, then scale to a set peak. */
		void Finish(float Peak,float Drive=1)
		{
			float Top=.0001f;
			for(float& V:B) Top=FMath::Max(Top,FMath::Abs(V));
			for(float& V:B) { V*=Drive/Top; V/=1+FMath::Abs(V)*.6f; }
			Top=.0001f;
			for(float& V:B) Top=FMath::Max(Top,FMath::Abs(V));
			for(float& V:B) V*=Peak/Top;
		}
	};
	float Note(int32 Semitone) { return 146.83f*FMath::Pow(2.f,Semitone/12.f); } // from D3
}

void FSpireMixer::Bake()
{
	auto Make=[this](ESpireSound S,float Seconds){ return FSynth(Bank[int32(S)],Seconds); };
	using E=ESpireSound;
	{ FSynth S=Make(E::Swing,.24f);   S.Noise(0,.22f,900,3800,1,.045f); S.Noise(.03f,.12f,5200,3000,.35f,.02f); S.Finish(.34f); }
	{ FSynth S=Make(E::Heavy,.42f);   S.Noise(0,.4f,260,1500,1,.1f); S.Tone(.03f,.3f,95,55,.35f,.05f); S.Finish(.46f); }
	{ FSynth S=Make(E::Bow,.32f);     S.Tone(0,.2f,330,170,.7f,.001f,5); S.Noise(.01f,.25f,4200,1600,.7f,.01f); S.Finish(.4f); }
	{ FSynth S=Make(E::Hit,.26f);     S.Noise(0,.05f,6000,2500,.9f); S.Tone(0,.18f,240,62,1); S.Noise(.005f,.2f,1300,380,1.1f,.002f,.4f); S.Finish(.62f,2.2f); }
	{ FSynth S=Make(E::Crunch,.42f);  S.Noise(0,.05f,7000,2000,.8f); S.Tone(0,.34f,170,40,1.4f); S.Noise(0,.3f,900,190,1.5f,.002f,.3f); S.Noise(.03f,.06f,2600,1500,.8f); S.Noise(.07f,.05f,2100,1300,.6f); S.Finish(.78f,2.6f); }
	{ FSynth S=Make(E::Block,.4f);    S.Metal(0,.38f,620,1); S.Noise(0,.05f,5000,2500,1.2f); S.Tone(0,.12f,190,90,.9f); S.Finish(.46f,1.4f); }
	{ FSynth S=Make(E::Parry,.9f);    S.Metal(0,.85f,1240,1); S.Metal(.012f,.6f,1870,.5f); S.Noise(0,.04f,9000,5000,1); S.Tone(0,.2f,260,70,.9f); S.Echo(.11f,.3f); S.Finish(.62f,1.3f); }
	{ FSynth S=Make(E::Kill,.7f);     S.Noise(0,.05f,7000,2500,1); S.Tone(0,.45f,150,34,1.7f); S.Noise(0,.55f,1500,160,1.7f,.002f,.35f); for(int32 K=0;K<7;K++) S.Noise(.08f+K*.058f,.05f,1900-K*140.f,700,.55f-K*.05f); S.Finish(.85f,2.8f); }
	{ FSynth S=Make(E::BossDeath,2.6f); S.Tone(0,2.2f,120,26,2); S.Noise(0,2.3f,2400,90,1.8f,.002f,.25f); S.Metal(.05f,1.9f,196,.6f); S.Tone(.1f,1.5f,330,62,.5f,.1f,8,1); for(int32 K=0;K<14;K++) S.Noise(.25f+K*.11f,.07f,2300-K*100.f,600,.4f); S.Echo(.17f,.35f); S.Finish(.95f,3); }
	{ FSynth S=Make(E::Hurt,.42f);    S.Tone(0,.36f,310,105,.9f,.004f,8,.9f); S.Tone(0,.3f,130,45,1.3f); S.Noise(0,.2f,1700,400,1); S.Finish(.7f,2); }
	{ FSynth S=Make(E::Jump,.2f);     S.Noise(0,.18f,500,1700,1,.03f); S.Tone(0,.14f,150,250,.3f,.01f); S.Finish(.22f); }
	{ FSynth S=Make(E::Land,.2f);     S.Tone(0,.14f,130,48,1); S.Noise(0,.16f,900,300,.9f); S.Finish(.32f); }
	{ FSynth S=Make(E::Roll,.34f);    S.Noise(0,.32f,420,1100,1,.08f); S.Noise(.1f,.18f,1400,500,.6f,.04f); S.Finish(.32f); }
	{ FSynth S=Make(E::Dash,.7f);     S.Noise(0,.25f,1500,7000,1.1f,.02f); S.Tone(0,.5f,1900,240,.45f,.002f,3); S.Metal(.08f,.55f,1660,.3f); S.Tone(.06f,.3f,120,42,.9f); S.Echo(.09f,.25f); S.Finish(.66f,1.4f); }
	{ FSynth S=Make(E::Dive,.42f);    for(int32 K=0;K<4;K++) S.Noise(K*.09f,.1f,1000+K*350.f,2600+K*350.f,1,.03f); S.Finish(.36f); }
	{ FSynth S=Make(E::Slam,.8f);     S.Tone(0,.6f,150,30,1.8f); S.Noise(0,.6f,1400,140,1.6f,.002f,.3f); S.Noise(0,.04f,6000,2000,.8f); S.Finish(.82f,2.4f); }
	{ FSynth S=Make(E::Bolt,.45f);    S.Tone(0,.4f,1250,290,.7f,.002f,4); S.Tone(0,.3f,1880,420,.35f); S.Noise(0,.2f,5200,1800,.5f); S.Finish(.46f); }
	{ FSynth S=Make(E::Nova,1.5f);    S.Tone(0,1.3f,70,220,1,.02f,4); S.Noise(0,1.2f,300,4500,1.1f,.02f); S.Tone(0,.8f,190,34,1.6f); for(int32 K=0;K<6;K++) S.Tone(.04f*K,1,Note(24+K*5),Note(24+K*5),.2f); S.Echo(.13f,.35f); S.Finish(.82f,1.8f); }
	{ FSynth S=Make(E::Throw,.26f);   for(int32 K=0;K<3;K++) S.Noise(K*.06f,.09f,1500+K*500.f,2800+K*400.f,1-K*.2f,.025f); S.Finish(.36f); }
	{ FSynth S=Make(E::Shatter,.6f);  S.Noise(0,.06f,8000,4000,1.2f); for(int32 K=0;K<11;K++) { const float F=2100+FMath::Fmod(K*1373.f,3600.f); S.Tone(K*.027f,.18f,F,F*.98f,.4f-K*.024f,.001f); } S.Finish(.5f); }
	{ FSynth S=Make(E::Pickup,.24f);  S.Tone(0,.1f,Note(19),Note(19),.7f,.002f,3); S.Tone(.06f,.17f,Note(26),Note(26),.8f,.002f,3); S.Finish(.28f); }
	{ FSynth S=Make(E::Alert,.3f);    S.Tone(0,.12f,430,470,.8f,.004f,6); S.Tone(.09f,.2f,640,610,.9f,.004f,6); S.Finish(.24f); }
	{ FSynth S=Make(E::Cast,.6f);     S.Tone(0,.5f,240,620,.7f,.05f,5); S.Tone(0,.5f,247,640,.6f,.05f,5); S.Noise(0,.4f,900,3000,.6f,.08f); S.Finish(.38f); }
	{ FSynth S=Make(E::BossSlam,1.1f); S.Tone(0,.9f,110,27,2); S.Noise(0,.9f,1700,110,1.8f,.002f,.3f); S.Metal(0,.7f,233,.55f); S.Echo(.12f,.25f); S.Finish(.92f,2.8f); }
	{ FSynth S=Make(E::Select,.12f);  S.Tone(0,.1f,Note(12),Note(12),1,.001f,4); S.Finish(.26f); }
	{ FSynth S=Make(E::Buy,.55f);     for(int32 K=0;K<3;K++) S.Tone(K*.07f,.4f,Note(12+K*5),Note(12+K*5),.8f,.002f,4); S.Finish(.38f); }
	{ FSynth S=Make(E::Win,2.4f);     const int32 N[]={0,7,12,16,19,24}; for(int32 K=0;K<6;K++) S.Tone(K*.12f,1.6f,Note(N[K]),Note(N[K]),.6f,.004f,6); S.Echo(.24f,.35f); S.Finish(.6f); }
	{ FSynth S=Make(E::Lose,2.4f);    const int32 N[]={12,8,5,0}; for(int32 K=0;K<4;K++) S.Tone(K*.26f,1.5f,Note(N[K]-12),Note(N[K]-12),.8f,.01f,7); S.Tone(0,2,80,32,1.2f); S.Echo(.3f,.35f); S.Finish(.6f); }
	{ FSynth S=Make(E::Step,.09f);    S.Noise(0,.08f,1100,420,1); S.Tone(0,.05f,120,70,.6f); S.Finish(.13f); }


	// Ren: two curved blades in quick succession, a chain, and embers that whisper.
	{ FSynth S=Make(E::SwingRen,.3f);  S.Noise(0,.13f,2600,6200,.9f,.02f); S.Noise(.055f,.15f,3000,7200,1,.02f); S.Metal(.05f,.2f,2350,.12f); S.Finish(.36f); }
	{ FSynth S=Make(E::SkillRen,.8f);  for(int32 K=0;K<11;K++) S.Metal(K*.034f,.09f,1500+K%3*420.f,.34f); S.Noise(0,.4f,800,3400,.8f,.05f); S.Metal(.39f,.36f,880,.8f); S.Tone(.39f,.2f,170,60,1); S.Finish(.52f,1.3f); }
	{ FSynth S=Make(E::UltRen,2.2f);   S.Noise(0,1.7f,260,2300,1.6f,.4f,.8f,.3f); S.Tone(0,.9f,120,36,1.6f); for(int32 K=0;K<3;K++) { S.Tone(.12f+K*.16f,1.4f,Note(12+K*7),Note(15+K*7),.34f,.12f,3); S.Tone(.12f+K*.16f,1.4f,Note(12+K*7)*1.012f,Note(15+K*7)*1.01f,.3f,.16f,3); } for(int32 K=0;K<16;K++) S.Noise(.2f+K*.083f,.03f,5200,2600,.5f); S.Finish(.8f,1.7f); }
	// Ione: brass rings that hum as they turn, and pressure where the sky folds.
	{ FSynth S=Make(E::SwingIone,.62f); for(int32 K=0;K<6;K++) S.Tone(K*.05f,.11f,980+K*50.f,1080+K*50.f,.4f-FMath::Abs(K-2.5f)*.06f,.02f,3); S.Metal(0,.5f,1318,.34f); S.Noise(0,.32f,1700,3600,.4f,.07f); S.Finish(.33f); }
	{ FSynth S=Make(E::SkillIone,1.4f); S.Tone(0,1.2f,420,46,1.1f,.12f,3); S.Tone(0,1.2f,427,48,1,.12f,3); S.Noise(0,1.1f,3400,170,1.1f,.2f,1,.25f); S.Metal(.02f,1,660,.3f); S.Finish(.58f,1.4f); }
	{ FSynth S=Make(E::UltIone,2.4f);  S.Noise(0,.3f,300,6500,.7f,.24f); S.Tone(.26f,1.4f,150,27,2.3f); S.Noise(.26f,1,6000,220,1.6f,.002f,.6f); const int32 N[]={24,31,36,39,43,48}; for(int32 K=0;K<6;K++) S.Metal(.28f+K*.05f,1.6f,Note(N[K]),.24f); S.Finish(.86f,2); }
	// Verrine: a baton's flick, wire that sings, and an orchestra on one downbeat.
	{ FSynth S=Make(E::SwingVerrine,.5f); S.Noise(0,.09f,3200,8000,.9f,.02f); S.Tone(.03f,.44f,Note(31)*1.05f,Note(31),.5f,.002f,8,.9f); S.Tone(.03f,.36f,Note(38),Note(38),.26f,.002f,5); S.Noise(.09f,.03f,9000,5000,1); S.Finish(.36f); }
	{ FSynth S=Make(E::SkillVerrine,1.2f); for(int32 K=0;K<4;K++) S.Tone(K*.055f,.95f,Note(24+K*3)*.94f,Note(24+K*3),.5f,.01f,9,1); S.Noise(.24f,.2f,2200,6200,.6f,.03f); S.Echo(.13f,.3f); S.Finish(.5f,1.2f); }
	{ FSynth S=Make(E::UltVerrine,2.5f); const int32 N[]={-12,0,7,12,15,19,24}; for(int32 K=0;K<7;K++) { S.Tone(.0f,2,Note(N[K]),Note(N[K]),.5f,.018f,10,.95f); S.Tone(.0f,2,Note(N[K])*1.006f,Note(N[K])*1.006f,.4f,.018f,10,.95f); } S.Tone(0,1,120,38,2.2f); S.Noise(0,1.8f,7000,2600,.9f,.004f); S.Finish(.82f,1.8f); }
	// Tessho: heavy paper snapping open, wind, and the late cut.
	{ FSynth S=Make(E::SwingTessho,.46f); for(int32 K=0;K<7;K++) S.Noise(K*.011f,.022f,3600+K*330.f,1800,.95f); S.Noise(.03f,.38f,360,1900,1.4f,.09f); S.Tone(.05f,.2f,125,70,.5f,.03f); S.Finish(.44f); }
	{ FSynth S=Make(E::SkillTessho,.95f); S.Noise(0,.9f,420,2500,1.5f,.12f,1,.28f); S.Noise(.05f,.7f,1500,5200,.6f,.12f); S.Tone(0,.4f,140,58,.8f,.02f); S.Finish(.54f,1.2f); }
	{ FSynth S=Make(E::UltTessho,1.5f); for(int32 K=0;K<18;K++) S.Noise(K*.03f,.03f,2600+K*230.f,1500,.45f+K*.035f); S.Noise(.1f,.9f,500,3800,1,.4f,1,.35f); S.Metal(.57f,.8f,2093,.6f); S.Tone(.57f,.4f,180,52,1.1f); S.Finish(.72f,1.5f); }
	// Juno: iron knuckles and live current.
	{ FSynth S=Make(E::SwingJuno,.2f);  S.Noise(0,.09f,1300,3300,1,.014f); S.Tone(.01f,.13f,210,85,.8f,.004f); S.Tone(.02f,.07f,2900,1300,.22f,.001f,6,.7f); S.Finish(.36f,1.3f); }
	{ FSynth S=Make(E::SkillJuno,.85f); S.Noise(0,.2f,1800,9000,1,.03f); for(int32 K=0;K<9;K++) S.Tone(K*.021f,.05f,3400-K*210.f,800,.5f,.001f,8,.6f); S.Tone(.12f,.5f,150,36,1.7f); S.Noise(.12f,.55f,3600,300,.9f,.002f,.6f); S.Finish(.68f,1.8f); }
	{ FSynth S=Make(E::UltJuno,2.6f);  S.Noise(0,.07f,9000,4000,1.8f); S.Tone(0,2.1f,100,28,2.1f,.004f); S.Noise(.02f,2.3f,1900,110,2.2f,.01f,.15f,.4f); for(int32 K=0;K<9;K++) S.Noise(.1f+K*.17f+(K%3)*.04f,.25f,900-K*60.f,160,1.2f-K*.1f,.02f,.2f); S.Finish(.88f,2.4f); }
	// Sable: a wet bristle stroke, hooves, and a tide of ink.
	{ FSynth S=Make(E::SwingSable,.56f); S.Noise(0,.46f,480,1250,1.5f,.12f,.75f,.3f); S.Noise(.05f,.32f,3200,4600,.35f,.1f); S.Tone(.08f,.3f,105,62,.7f,.05f); for(int32 K=0;K<3;K++) S.Tone(.3f+K*.05f,.06f,620-K*90.f,310,.24f); S.Finish(.48f); }
	{ FSynth S=Make(E::SkillSable,1.05f); S.Noise(0,.28f,500,1800,1.1f,.08f); S.Tone(.12f,.5f,96,150,1.1f,.06f,9,.75f); S.Tone(.12f,.5f,101,158,.9f,.06f,9,.75f); for(int32 K=0;K<8;K++) S.Tone(.3f+K*.085f,.1f,125-K%2*22.f,52,1.2f-K*.11f); S.Finish(.6f,1.8f); }
	{ FSynth S=Make(E::UltSable,2.2f);  S.Tone(0,.9f,90,30,1.9f); S.Noise(0,1.7f,240,1500,1.7f,.3f,.5f,.3f); for(int32 K=0;K<3;K++) S.Tone(.08f+K*.13f,.8f,82+K*24.f,136+K*30.f,.7f,.07f,10,.75f); for(int32 K=0;K<22;K++) S.Tone(.2f+K*.072f+(K%3)*.011f,.1f,138-K%4*18.f,50,1.1f-K*.035f); S.Finish(.84f,2.1f); }
	// Tamsin: coins off the thumb, a hammer falling, and a room of hands closing.
	{ FSynth S=Make(E::SwingTamsin,.42f); S.Noise(0,.07f,2400,6400,.6f,.012f); for(int32 K=0;K<3;K++) S.Metal(.02f+K*.045f,.26f,3136+K*740.f,.4f-K*.08f); S.Finish(.36f); }
	{ FSynth S=Make(E::SkillTamsin,1.2f); for(int32 K=0;K<3;K++) S.Metal(K*.09f,.1f,2093+K*523.f,.3f); S.Noise(.3f,.06f,8000,3000,1.8f); S.Tone(.3f,.6f,190,34,2,.002f); S.Noise(.31f,.7f,2200,160,1.4f,.004f,.4f); S.Finish(.62f,1.8f); }
	{ FSynth S=Make(E::UltTamsin,2.2f);  S.Noise(0,.05f,2600,1400,2.2f); S.Noise(.012f,.12f,1500,500,2,.002f); S.Tone(0,1,130,34,2,.003f); for(int32 K=0;K<16;K++) S.Metal(.1f+K*.055f+(K%3)*.013f,.5f,1568+(K*7%11)*262.f,.34f-K*.012f); S.Noise(.02f,1.3f,1700,200,1.1f,.01f,.3f,.3f); S.Finish(.7f,1.7f); }
	// Bastian: a needle's whistle and thread, then a great soft weight.
	{ FSynth S=Make(E::SwingBastian,.48f); S.Noise(0,.3f,1700,4300,.8f,.07f); S.Tone(.02f,.26f,1250,2100,.16f,.05f,3); S.Noise(.06f,.3f,300,900,1.1f,.08f); S.Metal(.1f,.24f,2960,.14f); S.Finish(.42f); }
	{ FSynth S=Make(E::SkillBastian,.9f); for(int32 K=0;K<8;K++) S.Noise(K*.036f,.024f,5200-K*260.f,2400,.8f); S.Tone(0,.5f,Note(24),Note(36),.4f,.02f,6,.8f); S.Noise(.02f,.4f,900,3800,.8f,.06f); S.Tone(.28f,.3f,150,60,.9f); S.Finish(.52f,1.3f); }
	{ FSynth S=Make(E::UltBastian,2.1f); S.Tone(0,1.1f,96,28,2.4f,.006f); S.Noise(0,.8f,500,120,2.2f,.012f,.6f,.3f); S.Noise(.04f,.9f,1100,300,1,.05f); for(int32 K=0;K<12;K++) S.Noise(.34f+K*.05f,.022f,4600,2400,.5f); S.Tone(.2f,1.4f,Note(0),Note(0),.45f,.25f,6,.6f); S.Tone(.2f,1.4f,Note(7),Note(7),.35f,.3f,6,.6f); S.Finish(.72f,1.6f); }
	// Jay: keys and relays, a lock giving way, then a whole machine changing sides.
	{ FSynth S=Make(E::SwingJay,.3f);  S.Noise(0,.14f,2400,5200,.7f,.03f); S.Tone(.01f,.12f,Note(36),Note(48),.3f,.004f,5); S.Noise(.05f,.02f,6200,5200,.7f); S.Finish(.4f); }
	{ FSynth S=Make(E::SkillJay,.8f);  for(int32 K=0;K<9;K++) { S.Noise(K*.03f,.014f,6400-K%3*900.f,4200,.6f); S.Tone(K*.03f,.04f,Note(36+(K*7)%12),Note(36+(K*7)%12),.26f,.002f,5); } S.Metal(.3f,.3f,1174,.6f); S.Tone(.3f,.34f,Note(24),Note(43),.6f,.004f,5); S.Finish(.5f,1.2f); }
	{ FSynth S=Make(E::UltJay,2.2f);   S.Tone(0,1.2f,46,92,1.8f,.02f); for(int32 K=0;K<16;K++) S.Tone(.05f+K*.055f,.07f,Note(12+(K*5)%24),Note(12+(K*5)%24),.32f,.003f,5); S.Noise(.1f,1,900,5200,.6f,.5f); S.Tone(.95f,1.1f,Note(24),Note(24),.6f,.01f,5,.6f); S.Tone(.95f,1.1f,Note(31),Note(31),.5f,.02f,5,.6f); S.Tone(.95f,1.1f,Note(38),Note(38),.4f,.03f,5,.6f); S.Finish(.62f,1.7f); }
	{ FSynth S=Make(E::SwingFashion,.26f); S.Noise(0,.1f,5200,7600,.6f,.02f); S.Metal(.02f,.14f,2100,.3f); S.Finish(.36f); }
	{ FSynth S=Make(E::SkillFashion,.5f);  S.Noise(0,.05f,5200,900,1.4f,.001f); S.Tone(0,.12f,190,60,1.2f,.002f); S.Metal(.09f,.12f,2600,.25f); S.Noise(.03f,.3f,900,300,.4f,.02f); S.Finish(.5f); }
	{ FSynth S=Make(E::UltFashion,2.4f);   S.Noise(0,.09f,7000,500,2.2f,.001f); S.Tone(0,.7f,120,28,2.4f,.002f); S.Noise(.05f,1.6f,1400,160,1,.02f); S.Metal(.3f,1.2f,980,.4f); S.Finish(.72f); }
	// Four more sides of Jay: struck strings, iron, talons, and ice that has waited too long.
	{ FSynth S=Make(E::SwingMovement,.5f); S.Noise(0,.1f,1400,4200,.4f,.03f); for(int32 K=0;K<3;K++) S.Tone(.02f+K*.012f,.45f,Note(11+K*4-(K==2)),Note(11+K*4-(K==2)),.5f,.002f,8,1.1f); S.Finish(.36f); }
	{ FSynth S=Make(E::SkillMovement,.6f); S.Tone(0,.14f,190,120,1.1f,.001f); S.Noise(0,.03f,1700,800,1); S.Tone(.03f,.5f,Note(23),Note(23),.5f,.002f,7,1.1f); S.Tone(.03f,.5f,Note(26),Note(26),.4f,.002f,7,1.1f); S.Finish(.46f); }
	{ FSynth S=Make(E::UltMovement,1.4f); const int32 N[]={-13,-1,6,11,14,18,23}; for(int32 K=0;K<7;K++) S.Tone(K*.004f,1.3f,Note(N[K]),Note(N[K]),.6f,.002f,9,1.05f); S.Noise(0,.03f,2600,900,.8f); S.Finish(.72f,1.3f); }
	{ FSynth S=Make(E::SwingLifter,.44f); S.Noise(0,.3f,260,900,1.2f,.08f); S.Tone(.03f,.3f,96,58,.7f,.03f); S.Metal(.09f,.3f,410,.3f); S.Finish(.46f); }
	{ FSynth S=Make(E::SkillLifter,.7f);  S.Metal(0,.5f,520,.9f); S.Metal(.09f,.5f,610,.7f); S.Noise(0,.04f,2600,1200,1); S.Tone(0,.2f,140,70,.8f); S.Finish(.5f); }
	{ FSynth S=Make(E::UltLifter,2);     S.Tone(0,1.3f,88,24,2.6f,.002f); S.Noise(0,1.1f,900,80,2.2f,.002f,.4f); for(int32 K=0;K<5;K++) S.Metal(.02f+K*.07f,.8f,330+K*62.f,.5f); S.Finish(.84f,2); }
	{ FSynth S=Make(E::SwingUnmasked,.26f); for(int32 K=0;K<3;K++) S.Noise(K*.022f,.09f,3200+K*900.f,6800,.8f,.012f); S.Tone(0,.14f,170,90,.4f,.01f); S.Finish(.4f); }
	{ FSynth S=Make(E::SkillUnmasked,.9f); S.Tone(0,.8f,70,140,1,.1f,6,1); S.Noise(0,.7f,400,2600,.7f,.2f); S.Tone(.2f,.6f,Note(5),Note(6),.5f,.05f,7,1); S.Finish(.5f); }
	{ FSynth S=Make(E::UltUnmasked,2);   S.Noise(0,.05f,8000,4000,1.6f); for(int32 K=0;K<8;K++) { const float F=1700+FMath::Fmod(K*1733.f,3600.f); S.Tone(K*.02f,.3f,F,F*.98f,.4f,.001f); } S.Tone(0,1.6f,110,44,2,.02f,9,.9f); S.Tone(0,1.5f,117,46,1.4f,.02f,9,.9f); S.Noise(.03f,1.2f,700,160,1.4f,.02f,.5f); S.Finish(.76f,1.6f); }
	{ FSynth S=Make(E::SwingUnanswered,.34f); S.Noise(0,.2f,3600,7200,.6f,.04f); S.Metal(.04f,.28f,2790,.22f); S.Finish(.36f); }
	{ FSynth S=Make(E::SkillUnanswered,.8f); S.Noise(0,.5f,5200,1800,.5f,.1f); S.Metal(.05f,.6f,Note(28),.4f); S.Tone(0,.5f,150,80,.6f,.06f); S.Finish(.44f); }
	{ FSynth S=Make(E::UltUnanswered,2.6f); S.Noise(0,.07f,9000,4500,1.6f); for(int32 K=0;K<22;K++) { const float F=1500+FMath::Fmod(K*1733.f,5200.f); S.Tone(K*.024f,.4f,F,F*.985f,.42f-K*.014f,.001f); } S.Tone(0,1.2f,100,30,1.8f); const int32 N[]={14,18,23}; for(int32 K=0;K<3;K++) S.Metal(.3f+K*.1f,1.9f,Note(N[K]),.4f); S.Finish(.7f); }
	// Ten newcomers: springs, fuses, glass, stone, wet cloth, paper, wood, a tram bell, wings and a grave bell.
	{ FSynth S=Make(E::SwingGil,.3f);  S.Noise(0,.14f,900,2600,.7f,.03f); for(int32 K=0;K<4;K++) S.Noise(K*.03f,.012f,5200,3800,.6f); S.Metal(.03f,.2f,760,.3f); S.Finish(.42f); }
	{ FSynth S=Make(E::SkillGil,.9f);  for(int32 K=0;K<12;K++) S.Noise(K*.05f-K*K*.0015f,.014f,4600+K*160.f,3400,.7f); S.Tone(0,.7f,120,420,.7f,.05f,6); S.Metal(.5f,.36f,900,.6f); S.Finish(.5f); }
	{ FSynth S=Make(E::UltGil,2.2f);   S.Tone(0,1.4f,210,70,1.8f,.03f,9,.9f); S.Tone(.06f,1.3f,318,104,1.1f,.04f,9,.9f); S.Noise(0,.9f,700,200,1.4f,.02f); for(int32 K=0;K<9;K++) S.Metal(.1f+K*.09f,.3f,620+K*70.f,.35f); S.Finish(.78f,1.8f); }
	{ FSynth S=Make(E::SwingSaffi,.34f); S.Noise(0,.2f,1500,3400,.6f,.05f); S.Noise(.05f,.24f,7600,5200,.3f,.03f); S.Finish(.4f); }
	{ FSynth S=Make(E::SkillSaffi,.8f); S.Noise(0,.7f,7800,6200,.7f,.03f); S.Tone(.35f,.42f,500,1900,.4f,.12f,3); S.Finish(.36f); }
	{ FSynth S=Make(E::UltSaffi,2.6f); for(int32 K=0;K<6;K++) { S.Tone(K*.16f,.4f,130-K*8.f,34,1.8f,.002f); S.Noise(K*.16f,.3f,2600,400,1.2f,.002f); for(int32 Q=0;Q<6;Q++) S.Noise(K*.16f+.12f+Q*.05f,.02f,6800-Q*300.f,5000,.5f); } S.Finish(.76f,1.6f); }
	{ FSynth S=Make(E::SwingDelphine,.4f); S.Noise(0,.08f,6200,8200,.5f,.02f); S.Metal(.01f,.38f,Note(43),.35f); S.Finish(.34f); }
	{ FSynth S=Make(E::SkillDelphine,.9f); const int32 N[]={24,31,36}; for(int32 K=0;K<3;K++) S.Metal(.05f+K*.1f,.7f,Note(N[K]),.5f); S.Noise(0,.12f,4200,8200,.6f,.05f); S.Finish(.42f); }
	{ FSynth S=Make(E::UltDelphine,2.4f); for(int32 K=0;K<8;K++) S.Metal(K*.13f,.5f,Note(24+(K*5)%14),.4f); S.Metal(1.1f,1.3f,Note(12),1.2f); S.Tone(1.1f,1.2f,Note(0),Note(0),.7f,.01f,5,.6f); S.Finish(.6f,1.2f); }
	{ FSynth S=Make(E::SwingOren,.5f); S.Noise(0,.34f,200,760,1.3f,.1f); S.Tone(.04f,.34f,88,50,.9f,.04f); S.Finish(.5f); }
	{ FSynth S=Make(E::SkillOren,1);   for(int32 K=0;K<6;K++) { S.Noise(K*.1f,.16f,700-K*40.f,160,1.3f,.004f); S.Tone(K*.1f,.16f,96-K*5.f,40,1,.003f); } S.Finish(.56f); }
	{ FSynth S=Make(E::UltOren,2.2f);  S.Tone(0,1.6f,74,26,2.6f,.01f); S.Noise(0,1.4f,420,90,2,.02f,.4f); S.Tone(.1f,1.4f,Note(-12),Note(-12),.8f,.1f,8,.8f); S.Finish(.82f,1.8f); }
	{ FSynth S=Make(E::SwingCochi,.32f); S.Noise(0,.2f,480,1800,.9f,.04f,1.2f); S.Tone(.03f,.2f,190,320,.4f,.03f); S.Finish(.44f); }
	{ FSynth S=Make(E::SkillCochi,.7f); for(int32 K=0;K<5;K++) { S.Noise(K*.06f,.12f,900+K*200.f,300,.9f,.01f); S.Tone(K*.06f,.1f,240+K*70.f,520+K*70.f,.4f,.01f); } S.Finish(.48f); }
	{ FSynth S=Make(E::UltCochi,2);    S.Noise(0,1.5f,260,1100,1.8f,.3f,1,.5f); S.Tone(0,1.2f,70,40,1.8f,.02f); S.Noise(.7f,.6f,1400,240,1.6f,.004f); S.Finish(.74f,1.4f); }
	{ FSynth S=Make(E::SwingIko,.3f);  S.Noise(0,.07f,3200,5200,.7f,.02f); S.Noise(.07f,.1f,2600,4400,.5f,.02f); S.Tone(0,.2f,Note(24),Note(26),.18f,.03f); S.Finish(.38f); }
	{ FSynth S=Make(E::SkillIko,.8f);  for(int32 K=0;K<5;K++) S.Noise(K*.055f,.05f,2400+K%2*1200.f,3600,.7f,.012f); S.Tone(.1f,.6f,Note(19),Note(24),.5f,.08f,4,1); S.Finish(.44f); }
	{ FSynth S=Make(E::UltIko,2.1f);   for(int32 K=0;K<14;K++) S.Noise(K*.06f,.05f,2200+K%3*900.f,3400,.6f,.012f); const int32 N[]={7,12,19,24}; for(int32 K=0;K<4;K++) S.Tone(.2f+K*.12f,1.4f,Note(N[K]),Note(N[K]),.5f,.04f,5,.9f); S.Finish(.6f); }
	{ FSynth S=Make(E::SwingDagny,.46f); S.Noise(0,.3f,300,980,1.1f,.09f); for(int32 K=0;K<4;K++) S.Metal(.04f+K*.05f,.08f,1500+K*160.f,.18f); S.Finish(.48f); }
	{ FSynth S=Make(E::SkillDagny,.9f); S.Noise(0,.4f,360,1200,1,.2f); S.Tone(.36f,.4f,130,54,1.5f,.002f); S.Noise(.36f,.3f,1500,300,1.3f,.002f); S.Noise(.5f,.05f,2400,1400,.8f); S.Finish(.58f); }
	{ FSynth S=Make(E::UltDagny,2.3f); for(int32 K=0;K<7;K++) { S.Noise(K*.14f,.2f,1700-K*110.f,260,1.3f,.002f); S.Tone(K*.14f,.2f,170-K*12.f,60,1,.002f); } S.Tone(1.05f,1,90,26,2.6f,.002f); S.Noise(1.05f,.9f,1000,100,2,.002f); S.Finish(.8f,1.7f); }
	{ FSynth S=Make(E::SwingAnselm,.22f); S.Noise(0,.02f,5200,3000,1.1f); S.Noise(.05f,.02f,4400,2600,1); S.Metal(.05f,.1f,1800,.25f); S.Finish(.44f); }
	{ FSynth S=Make(E::SkillAnselm,.8f); S.Metal(0,.6f,Note(31),.8f); S.Metal(.16f,.6f,Note(31),.8f); S.Noise(.1f,.4f,900,3600,.7f,.1f); S.Finish(.46f); }
	{ FSynth S=Make(E::UltAnselm,2.4f); S.Metal(0,.7f,Note(31),1); S.Metal(.2f,.7f,Note(31),1); S.Noise(.2f,1.9f,300,900,1.6f,.4f,.8f,.4f); S.Tone(.2f,1.8f,58,72,1.8f,.3f,7,.8f); for(int32 K=0;K<8;K++) S.Noise(.4f+K*.2f,.04f,1500,700,1.1f); S.Finish(.74f,1.5f); }
	{ FSynth S=Make(E::SwingHalloran,.42f); S.Noise(0,.26f,1200,3200,.6f,.07f); S.Tone(.02f,.34f,Note(19),Note(19),.28f,.03f,3,.9f); S.Finish(.38f); }
	{ FSynth S=Make(E::SkillHalloran,1.1f); for(int32 K=0;K<18;K++) S.Noise(K*.05f,.03f,1800+K%4*500.f,1400,.34f,.008f); const int32 N[]={12,19,28}; for(int32 K=0;K<3;K++) S.Tone(K*.1f,.9f,Note(N[K]),Note(N[K]),.4f,.1f,3,.9f); S.Finish(.4f); }
	{ FSynth S=Make(E::UltHalloran,2.4f); for(int32 K=0;K<34;K++) S.Noise(K*.04f,.03f,1700+K%5*460.f,1300,.36f,.008f); const int32 N[]={0,12,16,19,24}; for(int32 K=0;K<5;K++) S.Tone(.1f+K*.12f,1.7f,Note(N[K]),Note(N[K]),.55f,.1f,4,.8f); S.Finish(.6f); }
	{ FSynth S=Make(E::SwingWren,.42f); S.Noise(0,.24f,500,1500,1,.06f); S.Metal(.05f,.26f,980,.3f); S.Finish(.44f); }
	{ FSynth S=Make(E::SkillWren,1.7f); S.Metal(0,1.5f,Note(7),1.2f); S.Tone(0,1.4f,Note(-5),Note(-5),.8f,.004f,4,.6f); S.Noise(.3f,.9f,260,700,1,.3f); S.Finish(.54f); }
	{ FSynth S=Make(E::UltWren,2.6f);  for(int32 K=0;K<3;K++) S.Metal(K*.34f,1.6f,Note(K==2?0:7),1.1f); S.Tone(.5f,1.9f,64,30,2.2f,.2f,8,.7f); S.Noise(.6f,1.6f,300,120,1.7f,.3f,.6f,.4f); for(int32 K=0;K<9;K++) S.Noise(.8f+K*.07f,.03f,2600-K*120.f,1500,.8f); S.Finish(.78f,1.6f); }
	{ FSynth S=Make(E::SwingMarlowe,.36f); S.Noise(0,.18f,700,2100,.8f,.05f); S.Metal(.05f,.24f,620,.34f); S.Finish(.44f); }
	{ FSynth S=Make(E::SkillMarlowe,1.1f); for(int32 K=0;K<5;K++) S.Metal(K*.05f,.1f,900-K*60.f,.3f); S.Metal(.3f,.7f,Note(19),.7f); S.Tone(.5f,.4f,140,46,1.6f,.002f); S.Finish(.52f); }
	{ FSynth S=Make(E::UltMarlowe,2.4f); S.Metal(0,.9f,Note(24),.9f); S.Tone(.1f,1.8f,220,36,1.8f,.02f); S.Noise(.1f,1.4f,3000,120,1,.02f,.6f); for(int32 K=0;K<4;K++) S.Noise(.3f+K*(.16f+K*.07f),.03f,2600,1600,.9f); S.Finish(.66f,1.4f); }
	{ FSynth S=Make(E::SwingPilar,.24f); S.Noise(0,.13f,1700,5200,.6f,.03f); S.Noise(.02f,.02f,3600,2200,.8f); S.Finish(.44f); }
	{ FSynth S=Make(E::SkillPilar,.7f);  S.Noise(0,.4f,900,5000,.7f,.12f); S.Tone(0,.4f,Note(19),Note(31),.5f,.04f,4,1); S.Noise(.36f,.02f,3400,2000,1.1f); S.Noise(.44f,.02f,3400,2000,1.1f); S.Finish(.46f); }
	{ FSynth S=Make(E::UltPilar,2.2f);   for(int32 K=0;K<11;K++) S.Noise(K*.12f,.03f,3000+K%3*500.f,1800,K%3?.5f:1.f); const int32 N[]={0,7,12,15}; for(int32 K=0;K<4;K++) S.Tone(K*.24f,1.1f,Note(N[K]),Note(N[K]),.6f,.02f,6,.7f); S.Finish(.62f,1.2f); }
	{ FSynth S=Make(E::SwingBruno,.42f); S.Noise(0,.22f,360,1100,1,.07f); S.Metal(.09f,.14f,2300,.14f); S.Finish(.48f); }
	{ FSynth S=Make(E::SkillBruno,.9f);  S.Noise(0,.5f,300,1500,.8f,.3f); for(int32 K=0;K<4;K++) S.Metal(.2f+K*.08f,.5f,Note(24+K*4),.3f); S.Finish(.44f); }
	{ FSynth S=Make(E::UltBruno,2.2f);   S.Noise(0,.7f,200,1300,1.1f,.5f); S.Tone(.72f,1,96,28,2.6f,.002f); for(int32 K=0;K<16;K++) S.Metal(.74f+K*.045f,.3f,Note(24+(K*7)%24),.3f); S.Finish(.78f,1.6f); }
	{ FSynth S=Make(E::SwingOttilie,.32f); S.Noise(0,.26f,900,3000,.8f,.09f); S.Finish(.44f); }
	{ FSynth S=Make(E::SkillOttilie,1);  S.Noise(0,.9f,400,2600,1,.3f,.9f,.5f); S.Tone(0,.4f,Note(24),Note(19),.4f,.02f); S.Finish(.44f); }
	{ FSynth S=Make(E::UltOttilie,2.6f); S.Noise(0,2.3f,240,1700,1.6f,.5f,.9f,.6f); for(int32 K=0;K<4;K++) S.Noise(1.2f+K*.2f,.5f,2600,110,1.8f,.002f); S.Tone(1.2f,1.2f,64,28,2,.004f); S.Finish(.78f,1.6f); }
	{ FSynth S=Make(E::SwingCassio,.22f); for(int32 K=0;K<3;K++) S.Noise(K*.03f,.03f,3600+K*500.f,2400,.7f,.004f); S.Finish(.42f); }
	{ FSynth S=Make(E::SkillCassio,.7f); for(int32 K=0;K<8;K++) S.Noise(K*.035f,.03f,2600+K*220.f,1900,.6f,.004f); S.Metal(.34f,.3f,Note(31),.5f); S.Finish(.44f); }
	{ FSynth S=Make(E::UltCassio,2.2f);  S.Metal(0,1.5f,Note(31),.9f); for(int32 K=0;K<12;K++) S.Metal(.2f+K*.09f,.07f,2600+K%2*500.f,.24f); S.Metal(1.35f,.8f,Note(24),1); S.Finish(.54f); }
	{ FSynth S=Make(E::SwingNoor,.28f);  S.Noise(0,.16f,1300,3800,.6f,.04f); S.Tone(0,.2f,Note(12),Note(12),.24f,.01f,2,.5f); S.Finish(.42f); }
	{ FSynth S=Make(E::SkillNoor,.8f);   for(int32 K=0;K<4;K++) S.Tone(K*.07f,.06f,Note(12),Note(12),.7f,.002f,6,.5f); S.Tone(.3f,.45f,Note(24),Note(24),.5f,.01f,3,.6f); S.Finish(.42f); }
	{ FSynth S=Make(E::UltNoor,2.3f);    const int32 N[]={0,4,7,12,16,19}; for(int32 K=0;K<6;K++) S.Tone(K*.14f,.5f,Note(N[K]),Note(N[K]),.7f,.004f,6,.5f); S.Tone(1,1.2f,Note(24),Note(24),.8f,.01f,5,.7f); S.Noise(1,.5f,3600,600,1,.002f); S.Finish(.6f,1.2f); }
	{ FSynth S=Make(E::SwingIsko,.26f);  S.Noise(0,.1f,1600,3600,.6f,.03f); S.Noise(.06f,.03f,2900,1700,1.2f); S.Tone(.06f,.08f,820,640,.6f,.001f); S.Finish(.44f); }
	{ FSynth S=Make(E::SkillIsko,.5f);   S.Noise(0,.03f,3200,1700,1.5f); S.Tone(0,.12f,900,600,1,.001f); S.Noise(.14f,.03f,2700,1500,.8f); S.Tone(.14f,.1f,760,520,.6f,.001f); S.Finish(.5f); }
	{ FSynth S=Make(E::UltIsko,2.2f);    for(int32 K=0;K<18;K++) { S.Noise(K*.06f,.03f,2600+K%5*300.f,1600,1.f); S.Tone(K*.06f,.09f,700+K%4*90.f,480,.6f,.001f); } S.Tone(1.2f,.9f,120,34,2,.003f); S.Finish(.7f,1.3f); }
	{ FSynth S=Make(E::SwingDodong,.22f); S.Noise(0,.09f,700,1900,.8f,.02f); S.Tone(.05f,.1f,170,80,1,.002f); S.Finish(.48f); }
	{ FSynth S=Make(E::SkillDodong,.4f); S.Noise(0,.26f,1500,520,.7f,.05f); S.Finish(.4f); }
	{ FSynth S=Make(E::UltDodong,2.3f);  S.Metal(0,1.1f,Note(24),1.1f); for(int32 K=0;K<13;K++) { S.Noise(.2f+K*.08f,.06f,1500,340,1.1f,.002f); S.Tone(.2f+K*.08f,.08f,170,80,.9f,.001f); } S.Tone(1.4f,.8f,100,26,2.6f,.002f); S.Finish(.78f,1.7f); }
	{ FSynth S=Make(E::SwingLigaya,.24f); S.Noise(0,.11f,1500,4600,.6f,.03f); S.Tone(.05f,.14f,Note(28),Note(26),.4f,.002f); S.Finish(.42f); }
	{ FSynth S=Make(E::SkillLigaya,.5f); S.Noise(0,.04f,3400,1500,1.3f); S.Tone(0,.24f,Note(26),Note(31),.7f,.002f,4,.7f); S.Finish(.48f); }
	{ FSynth S=Make(E::UltLigaya,2.3f);  for(int32 K=0;K<5;K++) { S.Noise(K*.2f,.05f,3000+K*200.f,1500,1.2f); S.Tone(K*.2f,.26f,Note(12+K*3),Note(15+K*3),.7f,.002f,4,.7f); } S.Noise(1.15f,.7f,3000,160,1.7f,.002f); S.Tone(1.15f,.8f,130,34,2,.002f); S.Finish(.7f,1.4f); }
	{ FSynth S=Make(E::SwingSaw,.34f);   S.Tone(0,.3f,96,150,1.1f,.01f,11,1.2f); S.Noise(0,.26f,1800,3600,.8f,.02f); S.Metal(.03f,.2f,1240,.25f); S.Finish(.46f); }
	{ FSynth S=Make(E::SkillSaw,.9f);    for(int32 K=0;K<9;K++) S.Tone(K*.08f,.09f,70+K*9.f,120+K*10.f,1.1f,.004f,11,1); S.Noise(.05f,.75f,1400,4200,.9f,.08f); S.Finish(.52f); }
	{ FSynth S=Make(E::UltSaw,1.6f);     S.Tone(0,1.4f,48,190,1.6f,.05f,11,1.2f); S.Noise(0,1.3f,600,5200,1.2f,.2f); for(int32 K=0;K<5;K++) S.Metal(.1f+K*.17f,.4f,620+K*150.f,.3f); S.Finish(.58f); }
	// The organist: a pipe that barks, wings let loose, and a full chord with every stop pulled.
	{ FSynth S=Make(E::SwingOrganist,.3f); S.Noise(0,.05f,4200,1500,1.1f); S.Tone(0,.16f,170,70,.9f); S.Tone(.004f,.24f,Note(12),Note(12),.5f,.004f,6,.9f); S.Finish(.36f); }
	{ FSynth S=Make(E::SkillOrganist,.8f); for(int32 K=0;K<9;K++) S.Noise(K*.05f,.07f,1500+K%3*500.f,3200,.7f-K*.04f,.02f); for(int32 K=0;K<4;K++) S.Tone(K*.07f,.12f,3900+K*260.f,3100+K*200.f,.16f,.004f); S.Tone(0,.5f,Note(-12),Note(-12),.6f,.03f,7,.9f); S.Finish(.46f); }
	{ FSynth S=Make(E::UltOrganist,1.4f); S.Noise(0,.8f,300,1500,.5f,.2f); S.Tone(0,1.2f,95,34,1.5f); S.Finish(.6f,1.5f); }
	{ FSynth S=Make(E::Ghost,1.1f);     S.Tone(0,1,Note(12),Note(17),.6f,.2f,3); S.Tone(0,1,Note(12)*1.017f,Note(17)*1.014f,.55f,.24f,3); S.Noise(0,.9f,500,2100,.8f,.25f,1,.3f); S.Finish(.3f); }
	{ FSynth S=Make(E::Reopen,.3f);     S.Noise(0,.05f,8000,5200,1.2f); S.Noise(.01f,.2f,5200,1600,.8f); S.Metal(0,.26f,2637,.3f); S.Finish(.36f); }
	{ FSynth S=Make(E::Zap,.6f);        S.Noise(0,.045f,9500,4500,1.8f); for(int32 K=0;K<7;K++) S.Tone(K*.018f,.045f,4200-K*330.f,700,.6f,.001f,8,.55f); S.Noise(.02f,.5f,1500,170,1.4f,.002f,.25f); S.Tone(0,.26f,150,42,1.2f); S.Finish(.58f,2); }
	{ FSynth S=Make(E::Chest,1.6f);     S.Noise(0,.12f,700,320,1); S.Tone(0,.1f,190,95,.8f); const int32 N[]={12,19,24,27,31,36}; for(int32 K=0;K<6;K++) S.Metal(.12f+K*.075f,.9f,Note(N[K]),.4f); for(int32 K=0;K<9;K++) S.Metal(.3f+K*.05f,.12f,3100+FMath::Fmod(K*917.f,1500.f),.16f); S.Finish(.5f); }
	{ FSynth S=Make(E::Heartbeat,.5f);  S.Tone(0,.16f,72,42,1); S.Tone(.17f,.2f,64,38,.75f); S.Finish(.42f); }
	// Chain links under a hand, a wooden wheel turning over, and a heavy deck settling.
	{ FSynth S=Make(E::Clink,.3f);      S.Metal(0,.2f,1900,.4f); S.Metal(.035f,.22f,2480,.3f); S.Noise(0,.03f,5200,2600,.5f); S.Finish(.2f); }
	{ FSynth S=Make(E::Winch,.6f);      S.Tone(0,.34f,148,190,.5f,.05f,9,.8f); S.Noise(.02f,.3f,700,1100,.4f,.08f); S.Noise(.36f,.035f,1800,700,1.4f); S.Tone(.36f,.1f,240,120,.9f,.002f); S.Finish(.26f); }
	{ FSynth S=Make(E::LiftStop,.8f);   S.Tone(0,.35f,110,46,1.6f,.003f); S.Noise(0,.12f,900,300,1.4f,.002f); S.Metal(.05f,.5f,620,.3f); S.Metal(.09f,.5f,890,.2f); S.Finish(.42f); }

	// Madam Proxy: a thread snapping free, a rubber stamp the size of a house, and a name being crossed out.
	{ FSynth S=Make(E::Sever,.9f);      S.Noise(0,.03f,9000,5000,1.2f); S.Tone(0,.5f,Note(31),Note(36),.5f,.002f,6,.8f); S.Metal(.06f,.7f,Note(36),.4f); S.Metal(.13f,.7f,Note(43),.3f); S.Finish(.42f); }
	{ FSynth S=Make(E::Verdict,1.3f);   S.Tone(0,1,92,24,2.3f,.002f); S.Noise(0,.05f,2600,900,2); S.Noise(.01f,.8f,1300,90,1.9f,.002f,.35f); S.Tone(.02f,1,Note(3),Note(2),.4f,.01f,8,.9f); S.Echo(.16f,.3f); S.Finish(.86f,2.4f); }
	{ FSynth S=Make(E::Renew,2);        for(int32 K=0;K<5;K++) S.Noise(K*.09f,.07f,3200+K%2*1500.f,5200-K%2*1500.f,.7f,.02f); const int32 N[]={3,6,10,15}; for(int32 K=0;K<4;K++) S.Tone(.4f,1.4f,Note(N[K])*.97f,Note(N[K]),.45f,.3f,7,.9f); S.Noise(.5f,1,300,2600,.9f,.4f,1,.3f); S.Finish(.55f,1.4f); }

	// Station: a blow heard through a wall of time, a whistle, and the 3:14 passing.
	{ FSynth S=Make(E::Late,.5f);       S.Noise(0,.3f,3600,700,.8f,.05f); S.Tone(0,.35f,420,210,.5f,.03f,3); S.Echo(.09f,.45f); S.Finish(.3f); }
	{ FSynth S=Make(E::Whistle,1.3f);   const int32 N[]={27,30,34}; for(int32 K=0;K<3;K++) { S.Tone(0,.35f,Note(N[K])*.96f,Note(N[K]),.4f,.05f,5,1.1f); S.Tone(.42f,.8f,Note(N[K]),Note(N[K])*.97f,.45f,.05f,5,1.1f); } S.Noise(0,1.1f,4200,3000,.35f,.05f); S.Finish(.46f); }
	{ FSynth S=Make(E::Express,2.2f);   S.Noise(0,2,260,1500,1.8f,.25f,.5f,.4f); S.Tone(0,1.9f,70,48,1.4f,.2f,6,1); for(int32 K=0;K<14;K++) { S.Tone(.12f+K*.13f,.09f,150,60,1.1f); S.Metal(.12f+K*.13f,.12f,900,.16f); } S.Finish(.82f,1.8f); }
	// Hush: water deciding to be glass, glass changing its mind, and a gong.
	{ FSynth S=Make(E::Freeze,1.1f);    const int32 N[]={24,31,36,43}; for(int32 K=0;K<4;K++) S.Metal(K*.035f,.9f,Note(N[K]),.3f); for(int32 K=0;K<9;K++) S.Noise(K*.022f,.03f,6500+K*300.f,4200,.4f); S.Finish(.4f); }
	{ FSynth S=Make(E::Smash,.9f);      S.Noise(0,.06f,9000,4500,1.4f); for(int32 K=0;K<16;K++) { const float F=1900+FMath::Fmod(K*1733.f,4600.f); S.Tone(K*.021f,.25f,F,F*.985f,.42f-K*.018f,.001f); } S.Tone(0,.2f,190,60,.8f); S.Finish(.56f); }
	{ FSynth S=Make(E::Toll,2.2f);      S.Metal(0,2,146.8f,1); S.Metal(.004f,1.7f,220,.5f); S.Tone(0,1.6f,73,71,1.1f,.01f,3); S.Noise(0,.08f,1400,500,.8f); S.Finish(.56f,1.3f); }
	// Orchard: a stem parting and the world leaning over.
	{ FSynth S=Make(E::Downfall,1.4f);  S.Noise(0,.04f,3200,1500,1.3f); S.Tone(.02f,1.2f,540,82,.8f,.01f,4,1.2f); S.Tone(.02f,1.2f,548,84,.7f,.01f,4,1.2f); S.Tone(.1f,1,62,50,1.1f,.1f); S.Finish(.5f); }
	// Laundry: shears through cloth, a shadow let out, and a tight line.
	{ FSynth S=Make(E::Snip,.5f);       S.Noise(0,.07f,2600,7000,1,.02f); S.Metal(.07f,.3f,1760,.4f); S.Noise(.07f,.05f,8000,5000,.9f); S.Noise(.12f,.3f,900,300,.7f,.03f); S.Finish(.44f); }
	{ FSynth S=Make(E::Shade,.9f);      S.Noise(0,.7f,1800,240,1.2f,.06f,.5f,.35f); S.Tone(0,.7f,210,64,1,.03f,5,1); S.Tone(.05f,.6f,Note(3),Note(-9),.6f,.05f,4); S.Finish(.58f,1.5f); }
	{ FSynth S=Make(E::Twang,.7f);      S.Tone(0,.6f,190,262,1,.003f,7,.9f); S.Tone(0,.5f,383,520,.4f,.003f,4); S.Noise(0,.08f,1700,900,.7f); S.Finish(.4f); }
	{ FSynth S=Make(E::Skip,.35f);      S.Tone(0,.16f,300,720,1,.003f,3); S.Noise(0,.12f,1500,4200,.8f,.01f); S.Tone(.05f,.24f,900,1300,.35f,.01f); S.Finish(.4f); }

	Room.Set(1,.8f,.35f);
	Voices.Reserve(40);
}

void FSpireMixer::BakeSolo()
{
	// After the third movement of Beethoven's Moonlight Sonata (1801), set for this synthesiser: rising runs of broken
	// chords over a walking bass, each ending in two struck chords. Three beats to climb and one to land, at 160.
	if(Bank[int32(ESpireSound::Sonata)].Num()) return;
	TArray<float> Fresh;
	const float Beat=60.f/160;
	FSynth S(Fresh,24*Beat+1.2f);
	// Semitones from D3: the bass, then the four notes each run is built on.
	struct FBar { int32 Bass, Run[4]; };
	const FBar Bars[]={{-13,{-6,-1,2,6}},{-14,{-6,-2,1,6}},{-15,{-6,-1,2,6}},{-16,{-8,-5,1,4}},{-20,{-8,-5,-1,4}},{-18,{-6,-2,1,6}}};
	auto Struck=[&S](float At,float Len,int32 Semi,float Amp){ const float F=Note(Semi); S.Tone(At,Len,F,F,Amp,.002f,Semi>18?4:7,1.25f); };
	for(int32 B=0;B<6;B++)
	{
		const float At=B*4*Beat;
		for(int32 K=0;K<8;K++) { const float When=At+K*Beat*.5f; Struck(When,.34f,Bars[B].Bass+(K%2?12:0),K?.5f:.75f); }
		for(int32 K=0;K<14;K++)
		{
			// Each group of four starts one step higher than the last.
			const int32 Step=K%4+K/4;
			Struck(At+K*Beat*.25f,.42f,Bars[B].Run[Step%4]+12*(Step/4),.34f+.02f*K);
		}
		for(int32 K=0;K<2;K++) for(int32 J=0;J<4;J++) Struck(At+(3.5f+K*.25f)*Beat,K?.8f:.2f,Bars[B].Run[J]+12,K?.62f:.5f);
	}
	S.Finish(.62f,1.2f);
	FScopeLock Guard(&Lock);
	Bank[int32(ESpireSound::Sonata)]=MoveTemp(Fresh);
}
void FSpireMixer::BakeOrgan()
{
	// After the opening of Bach's Toccata in D minor, BWV 565, set for this synthesiser: three falling calls, the great
	// chord built up from the pedal, a run over a held A, and home. The times of the blows are in SpireOrgan.cpp.
	if(Bank[int32(ESpireSound::Toccata)].Num()) return;
	TArray<float> Fresh;
	FSynth S(Fresh,11.2f);
	// A pipe holds its note for as long as the key is down: several ranks at once, an octave apart, with a breath at the front.
	auto Pipe=[&S](float At,float Len,int32 Semi,float Amp,bool bPedal=false)
	{
		const float Rank[]={.5f,1,2,3,4,6,8}, Stop[]={.5f,1,.72f,.3f,.42f,.16f,.2f};
		const int32 First=int32(At*S.Rate), Num=int32((Len+.09f)*S.Rate);
		const float F=Note(Semi)/S.Rate;
		float Phase[7]={}, Twin[7]={};
		for(int32 I=0;I<Num;I++)
		{
			const float T=I/S.Rate;
			const float Env=FMath::Min(1.f,T/(bPedal?.03f:.012f))*FMath::Clamp((Len+.09f-T)/.09f,0.f,1.f);
			float V=0;
			for(int32 K=0;K<7;K++)
			{
				if(F*Rank[K]>.4f) break;
				// Two ranks a hair apart make the sound move.
				Phase[K]=FMath::Frac(Phase[K]+F*Rank[K]); Twin[K]=FMath::Frac(Twin[K]+F*Rank[K]*1.0028f);
				V+=(FMath::Sin(Phase[K]*2*PI)+.6f*FMath::Sin(Twin[K]*2*PI))*Stop[K]*(bPedal&&K>3?.3f:1.f);
			}
			S.Put(First+I,V*Env*Amp);
		}
		S.Noise(At,.03f,3000,2000,Amp*.5f);
	};
	// Semitones from D3. A call: turn on the fifth, hold, fall to the leading note, close.
	struct FNoteAt { float At, Len; int32 Semi; };
	const FNoteAt Calls[]={
		{0,.07f,19},{.07f,.07f,17},{.14f,.72f,19},{1.0f,.085f,17},{1.085f,.085f,15},{1.17f,.085f,14},{1.255f,.085f,12},{1.34f,.2f,11},{1.56f,.62f,12},
		{2.4f,.07f,7},{2.47f,.07f,5},{2.54f,.42f,7},{3.05f,.13f,2},{3.18f,.13f,3},{3.31f,.16f,-1},{3.48f,.42f,0},
		{4.1f,.07f,-5},{4.17f,.07f,-7},{4.24f,.5f,-5},{4.82f,.075f,-7},{4.895f,.075f,-9},{4.97f,.075f,-10},{5.045f,.075f,-12},{5.12f,.14f,-13},{5.28f,.5f,-12}};
	for(const FNoteAt& N:Calls) { Pipe(N.At,N.Len,N.Semi,.5f); Pipe(N.At,N.Len,N.Semi+12,.34f); }
	Pipe(5.28f,2.75f,-24,.62f,true);
	// The chord goes up one key at a time, then resolves.
	const int32 Stack[]={-13,-10,-7,-4,-1,2};
	for(int32 K=0;K<6;K++) Pipe(5.86f+K*.13f,1.2f-K*.13f,Stack[K]+12,.36f);
	const int32 Home[]={-12,-5,0,4,7,12};
	for(const int32 K:Home) Pipe(7.12f,.88f,K,.33f);
	// A line that keeps stepping while the A underneath it never moves.
	const int32 Step[]={12,10,14,12,15,14,17,15,19,17,15,14};
	for(int32 K=0;K<12;K++) { Pipe(8.1f+K*.13f,.058f,Step[K],.42f); Pipe(8.165f+K*.13f,.058f,7,.34f); }
	const int32 Last[]={-24,-12,-5,0,3,7,12};
	for(const int32 K:Last) Pipe(9.68f,.95f,K,K<-20?.6f:.34f,K<-20);
	S.Echo(.083f,.2f); S.Echo(.19f,.22f);
	S.Finish(.6f,1.3f);
	FScopeLock Guard(&Lock);
	Bank[int32(ESpireSound::Toccata)]=MoveTemp(Fresh);
}
bool FSpireMixer::Beat(float& At,float& Bpm)
{
	FScopeLock Guard(&Lock);
	static const float Walk[]={0,104,72,132,58,112,108,62,100,138,116,138,78,120,162,70,72}, Foe[]={0,150,132,156,138,154,148,144,150,210,152,168,146,172,196,140,148};
	struct FLead { int32 Layer, Group; float Bpm; };
	const FLead Leads[]={{Halls,1,88},{Roof,1,88},{Cave,1,88},{Boss,2,144},{Local,3,Walk[FMath::Clamp(Place,0,16)]},{LocalBoss,4,Foe[FMath::Clamp(Place,0,16)]}};
	float Best=.02f; Bpm=0;
	for(const FLead& L:Leads)
		if(Layers[L.Layer].Data.Num()&&Layers[L.Layer].Gain>Best&&L.Bpm>0) { Best=Layers[L.Layer].Gain; Bpm=L.Bpm; At=Position[L.Group]/22050.f*L.Bpm/60; }
	return Bpm>0;
}

void FSpireMixer::Play(ESpireSound Sound,float Volume,float Pan,float Pitch)
{
	Pan=FMath::Clamp(Pan,-1.f,1.f);
	FScopeLock Guard(&Lock);
	if(Voices.Num()>=32) Voices.RemoveAt(0);
	// Big moments push the music down for a breath.
	const float Weight=Sound==ESpireSound::BossDeath?1.f:Sound==ESpireSound::Kill||Sound==ESpireSound::Slam||Sound==ESpireSound::BossSlam||Sound==ESpireSound::Verdict||Sound==ESpireSound::Parry?.5f:Sound>=ESpireSound::UltRen&&Sound<ESpireSound::Ghost?.65f:0.f;
	Duck=FMath::Max(Duck,Weight);
	if(Solo(int32(Sound))) { Fade=1; bOnStage=true; Voices.RemoveAll([](const FVoice& V){ return Solo(V.Sound); }); }
	Voices.Add({int32(Sound),0,Pitch,Volume*FMath::Sqrt((1-Pan)*.5f)*1.414f,Volume*FMath::Sqrt((1+Pan)*.5f)*1.414f});
}

void FSpireRoom::Set(float InSize,float InDecay,float InDamp)
{
	const int32 Length[]={1687,2053,2389,2777};
	for(int32 K=0;K<4;K++) { Line[K].Init(0.f,int32(Length[K]*InSize)); At[K]=0; Low[K]=0; }
	Tune(InDecay,InDamp);
}
void FSpireRoom::Step(float InL,float InR,float& OutL,float& OutR)
{
	float D[4], Sum=0;
	for(int32 K=0;K<4;K++) { Low[K]+=(Line[K][At[K]]-Low[K])*(1-Damp); D[K]=Low[K]; Sum+=D[K]; }
	for(int32 K=0;K<4;K++)
	{
		// The tiny constant keeps silence from decaying into very slow arithmetic.
		Line[K][At[K]]=(D[K]-Sum*.5f)*Decay+(K%2?InR:InL)+1e-15f;
		if(++At[K]>=Line[K].Num()) At[K]=0;
	}
	OutL=D[0]+D[2]*.7f; OutR=D[1]+D[3]*.7f;
}

void FSpireMixer::Music(bool bMenu,int32 Storey,float Heat,float Foe,float Anger,float Level)
{
	FScopeLock Guard(&Lock);
	const float Walk=bMenu?0:Level*(1-Foe);
	Layers[Menu].Want=bMenu?Level:0;
	Layers[Roof].Want=Storey<0?Walk:0;
	Layers[Halls].Want=Storey==0?Walk:0;
	Layers[Cave].Want=Storey>0?Walk:0;
	Layers[Battle].Want=Walk*Heat;
	Layers[Boss].Want=Level*Foe;
	Layers[Rage].Want=Level*Foe*Anger;
	if(Place&&!bMenu)
	{
		// The Warden's score waits outside his own halls.
		for(int32 K:{int32(Roof),int32(Halls),int32(Cave),int32(Battle),int32(Boss),int32(Rage)}) Layers[K].Want=0;
	}
	Layers[Local].Want=Place&&!bMenu?Walk:0;
	Layers[LocalBattle].Want=Place&&!bMenu?Walk*Heat:0;
	Layers[LocalBoss].Want=Place&&!bMenu?Level*Foe:0;
	// Open sky, stone hall, deep cave.
	WantWet=bMenu?.16f:Storey<0?.05f:Storey==0?.17f:.34f;
	Room.Tune(Storey<0?.6f:Storey==0?.8f:.89f,Storey>0?.25f:.4f);
}

void FSpireMixer::Perform(bool bPlaying,bool bHeld)
{
	FScopeLock Guard(&Lock);
	bOnStage=bPlaying; bHold=bHeld;
}

void FSpireMixer::Form(int32 Which,float Level)
{
	FScopeLock Guard(&Lock);
	// Until it is written, the place goes on playing.
	OwnNow=Which>=0&&Which<3&&Own[Which].Data.Num()?Which:-1;
	for(int32 K=0;K<3;K++) Own[K].Want=K==OwnNow?Level:0;
}

void FSpireMixer::Mute(bool bInMuted)
{
	FScopeLock Guard(&Lock);
	bMuted=bInMuted;
}

void FSpireMixer::Volume(float InMusic,float InEffects)
{
	FScopeLock Guard(&Lock);
	MusicLevel=InMusic; EffectLevel=InEffects;
}

void FSpireMixer::Render(int16* Out,int32 Frames)
{
	FScopeLock Guard(&Lock);
	for(int32 I=0;I<Frames;I++)
	{
		float L=0, R=0;
		const int32 Group[]={0,1,1,1,1,2,2,3,3,4};
		Duck*=.99996f;
		// Down in a third of a second, back up over a second and a half.
		Stage+=((bOnStage?1.f:0.f)-Stage)*(bOnStage?.0002f:.00004f);
		Fade+=((bOnStage?1.f:0.f)-Fade)*.00012f;
		const float Under=FMath::Min(1-Duck*.62f,1-Stage*.84f)*MusicLevel;
		bool bHeard[5]={};
		for(int32 K=0;K<LayerCount;K++)
		{
			FSpireLayer& Y=Layers[K];
			// The Warden enters at once; everything else drifts in and out over a second or two.
			Y.Gain+=(Y.Want-Y.Gain)*((K==Boss||K==LocalBoss)&&Y.Want>Y.Gain?.0004f:.00003f);
			const int32 N=Y.Data.Num()/2;
			if(!N||(Y.Gain<.0002f&&Y.Want<=0)) continue;
			const int32 G=Group[K], A=int32(Position[G])%N, B=(A+1)%N;
			const float F=Position[G]-FMath::FloorToInt(Position[G]), Loud=Y.Gain*Under*(K==Menu?1.f:1-Yield)/32000.f;
			L+=(Y.Data[A*2]+(Y.Data[B*2]-Y.Data[A*2])*F)*Loud;
			R+=(Y.Data[A*2+1]+(Y.Data[B*2+1]-Y.Data[A*2+1])*F)*Loud;
			bHeard[G]=true;
		}
		// A hero's own piece takes over from the place quickly, and starts from its first bar each time.
		Yield+=((OwnNow>=0?1.f:0.f)-Yield)*.00008f;
		for(int32 K=0;K<3;K++)
		{
			FSpireLayer& Y=Own[K];
			Y.Gain+=(Y.Want-Y.Gain)*(Y.Want>Y.Gain?.0003f:.0001f);
			const int32 N=Y.Data.Num()/2;
			if(!N||(Y.Gain<.0002f&&Y.Want<=0)) { OwnAt[K]=0; continue; }
			const int32 A=int32(OwnAt[K])%N, B=(A+1)%N; const float F=OwnAt[K]-FMath::FloorToInt(OwnAt[K]), Loud=Y.Gain*Under/32000.f;
			L+=(Y.Data[A*2]+(Y.Data[B*2]-Y.Data[A*2])*F)*Loud; R+=(Y.Data[A*2+1]+(Y.Data[B*2+1]-Y.Data[A*2+1])*F)*Loud;
			OwnAt[K]+=.5f; if(OwnAt[K]>=N) OwnAt[K]-=N;
		}
		const int32 Lead[]={Menu,Halls,Boss,Local,LocalBoss};
		for(int32 G=0;G<5;G++)
		{
			Position[G]=bHeard[G]?Position[G]+.5f:0.f;
			const int32 N=Layers[Lead[G]].Data.Num()/2;
			if(N&&Position[G]>=N) Position[G]-=N;
		}
		float SL=0, SR=0;
		for(FVoice& V:Voices)
		{
			const TArray<float>& Data=Bank[V.Sound];
			const int32 At=int32(V.At);
			const bool bPiece=Solo(V.Sound);
			if(At+1>=Data.Num()||(bPiece&&bHold)) continue;
			const float S=FMath::Lerp(Data[At],Data[At+1],V.At-At)*(bPiece?Fade:1.f);
			SL+=S*V.Left; SR+=S*V.Right;
			V.At+=V.Step;
		}
		float EL, ER;
		SL*=EffectLevel; SR*=EffectLevel;
		Room.Step(SL,SR,EL,ER);
		Wet+=(WantWet-Wet)*.00004f;
		L+=SL+EL*Wet; R+=SR+ER*Wet;
		Master+=((bMuted?0.f:1.f)-Master)*.002f;
		// Gentle limiter so stacked hits never crackle.
		auto Limit=[this](float V){ V*=.66f*Master; const float A=FMath::Abs(V); return A<.6f?V:FMath::Sign(V)*(.6f+(A-.6f)/(1+(A-.6f)*2.6f)); };
		Out[I*2]=int16(FMath::Clamp(Limit(L),-1.f,1.f)*32000);
		Out[I*2+1]=int16(FMath::Clamp(Limit(R),-1.f,1.f)*32000);
	}
	Voices.RemoveAll([this](const FVoice& V){ return int32(V.At)+1>=Bank[V.Sound].Num()||(Solo(V.Sound)&&!bOnStage&&Fade<.002f); });
}
