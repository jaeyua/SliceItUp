// The music of the ten late places. Included by SpireMusic.cpp, inside its namespace, after Chord.
// Order: salt, bells, aquarium, understage, apiary, archive, observatory, carnival, antlers, the last room.

// Salt Cathedral: a hymn nobody is left to sing.
const FNote SaltTune[]={{12,3},{14,1},{10,3},{7,1},{8,2},{12,2},{10,2},{5,2},{7,3},{12,1},{15,3},{14,1},{14,2},{10,2},{12,3},{Quiet,1}};
// Bell Foundry: three strokes and a long one, over and over.
const FNote ForgeTune[]={{0,1},{7,1},{12,2},{15,1},{14,1},{12,2},{10,1},{5,1},{14,2},{10,1},{12,1},{10,2},{8,1},{3,1},{15,2},{12,1},{10,1},{8,2},{7,1},{11,1},{14,2},{11,3},{Quiet,1}};
// Dry Aquarium: rocks like water that is no longer there.
const FNote TideTune[]={{16,4},{14,2},{11,4},{7,2},{12,3},{9,3},{14,1},{12,1},{9,4},{16,3},{19,3},{23,4},{21,2},{20,4},{15,2},{17,3},{14,3}};
// Understage: footsteps of a dance heard through the boards.
const FNote StageTune[]={{Quiet,.5f},{7,.5f},{8,.5f},{7,.5f},{12,2},{15,.5f},{14,.5f},{12,1},{7,2},{Quiet,.5f},{8,.5f},{7,.5f},{8,.5f},{17,2},{15,.5f},{14,.5f},{12,1},{8,2},
	{Quiet,.5f},{7,.5f},{11,.5f},{14,.5f},{17,2},{15,.5f},{14,.5f},{13,1},{11,2},{12,1},{7,.5f},{3,.5f},{0,2},{7,1},{11,1},{7,2}};
// Wax Apiary: five beats to the bar, so it never quite lands.
const FNote WaxTune[]={{12,1},{13,.5f},{12,.5f},{7,3},{8,1},{10,.5f},{8,.5f},{5,3},{7,1},{12,1},{15,3},{14,1},{12,1},{10,3},{12,.5f},{13,.5f},{15,.5f},{13,.5f},{12,3},{17,1},{13,1},{8,3},{8,1},{12,1},{15,3},{14,1},{11,1},{7,3}};
// Drowned Archive: a page falls, a page falls.
const FNote InkTune[]={{19,1.5f},{17,.5f},{15,2},{14,1},{15,1},{10,2},{10,1.5f},{12,.5f},{14,2},{12,1},{8,1},{5,2},{7,1.5f},{12,.5f},{15,2},{14,1},{12,1},{8,2},{7,1},{11,1},{14,2},{12,3},{Quiet,1}};
// Blind Observatory: seven beats, turning slowly.
const FNote StarTune[]={{16,3},{18,2},{19,2},{18,4},{14,3},{12,3},{16,2},{19,2},{21,4},{18,3},{24,3},{23,2},{21,2},{18,4},{14,3},{19,3},{18,2},{14,2},{11,5},{Quiet,2}};
// Winter Carnival: a barrel organ with cold fingers.
const FNote FairTune[]={{7,.5f},{8,.5f},{7,1},{12,1},{11,.5f},{12,.5f},{11,1},{7,1},{16,.5f},{15,.5f},{16,1},{19,1},{14,2},{Quiet,1},{17,.5f},{15,.5f},{12,1},{8,1},{16,1},{12,1},{7,1},{11,1},{14,1},{17,1},{16,2},{Quiet,1},
	{19,1},{16,1},{12,1},{14,1},{11,1},{7,1},{12,.5f},{14,.5f},{16,1},{19,1},{17,2},{14,1},{20,1},{17,1},{12,1},{19,1},{16,1},{12,1},{14,.5f},{13,.5f},{14,1},{11,1},{12,2},{Quiet,1}};
// Antler Garden: a horn, and the hill that answers.
const FNote HornTune[]={{0,1.5f},{7,2.5f},{10,1},{5,3},{7,1.5f},{12,2.5f},{14,1},{10,3},{15,1.5f},{10,1.5f},{7,1},{14,1},{10,1},{5,2},{7,1},{10,1},{14,2},{12,4}};
// The Room Before Morning: the Spire's own tune as a lullaby, and its last chord is the first light.
const FNote LastTune[]={{0,1.5f},{7,.5f},{8,1},{7,1},{3,2},{5,1},{2,1},{0,1.5f},{3,.5f},{10,1},{8,1},{7,4},{12,1.5f},{10,.5f},{8,1},{7,1},{8,1},{5,1},{3,2},{2,1},{3,1},{5,1},{10,1},{4,4}};

constexpr int32 FirstLate=6, LateCount=10;
const FPlace LatePlaces[LateCount]={
	{62,144,4,8,{0,-2,-4,-2,0,3,-5,0},{3,4,4,4,3,4,3,3},SaltTune,int32(UE_ARRAY_COUNT(SaltTune))},
	{100,150,4,8,{0,0,-2,-2,-4,-4,-5,-5},{3,3,4,4,4,4,4,4},ForgeTune,int32(UE_ARRAY_COUNT(ForgeTune))},
	{138,210,6,8,{0,-5,-3,-7,0,-5,-4,-2},{4,4,3,4,4,4,4,4},TideTune,int32(UE_ARRAY_COUNT(TideTune))},
	{116,152,4,8,{0,0,5,5,-5,-5,0,-5},{3,3,3,3,4,4,3,4},StageTune,int32(UE_ARRAY_COUNT(StageTune))},
	{138,168,5,8,{0,1,0,-2,0,1,-4,-5},{3,4,3,4,3,4,4,4},WaxTune,int32(UE_ARRAY_COUNT(WaxTune))},
	{78,146,4,8,{0,3,-2,-7,0,-4,-5,0},{3,4,4,3,3,4,4,3},InkTune,int32(UE_ARRAY_COUNT(InkTune))},
	{120,172,7,8,{0,2,0,2,-3,2,-5,-5},{4,4,4,4,3,4,4,4},StarTune,int32(UE_ARRAY_COUNT(StarTune))},
	{162,196,3,16,{0,-5,0,-5,5,0,-5,0},{4,4,4,4,3,4,4,4},FairTune,int32(UE_ARRAY_COUNT(FairTune))},
	{70,140,4,8,{0,-2,0,-2,3,-2,-5,0},{3,4,3,4,4,4,3,3},HornTune,int32(UE_ARRAY_COUNT(HornTune))},
	{72,148,4,8,{0,-4,-7,-5,0,-4,-2,0},{3,4,3,4,3,4,4,4},LastTune,int32(UE_ARRAY_COUNT(LastTune))}};
const FPlace& PlaceOf(int32 Place) { return Place<FirstLate?Places[Place]:LatePlaces[Place-FirstLate]; }
/** Slow places go round once, so that no loop outgrows a phone. */
int32 LateRounds(int32 Place) { return PlaceOf(Place).Bpm<90?1:2; }

/** The beats a fight has to lean on where a bar is not three or four long. */
bool LateBack(int32 Metre,int32 K) { return Metre==5?K==3:Metre==6?K==3:K==3||K==5; }

void LateWalking(int32 Place,FSpireLayer& Out)
{
	const FPlace& P=PlaceOf(Place);
	const int32 Turns=LateRounds(Place), Bars=P.Bars*Turns, M=P.Metre, Late=Place-FirstLate;
	FScore S(P.Bpm,Bars*M);
	for(int32 B=0;B<Bars;B++)
	{
		const float At=float(B*M), Len=float(M); const int32 Q=P.Root[B%8], T=P.Third[B%8];
		switch(Late)
		{
		case 0:
			// A choir far down the nave, and grains of salt letting go of the ceiling.
			S.Hold(2,At,Len,Q,.07f,1.2f,1.8f,16,.8f,.6f); S.Hold(2,At,Len,Q+7,.05f,1.5f,1.8f,16,.9f,.6f); S.Hold(1,At,Len,Q-24,.22f,.8f,1.2f,5,.2f);
			for(int32 K=0;K<3;K++) S.Bell(At+.75f+K*1.25f,Chord(P,B,(K*2+B)%5)+36,.022f,1.6f,(K-1)*.8f);
			break;
		case 1:
			// Hammers in the next room keep the time; every fourth bar somebody misses the anvil.
			S.Drum(At,86,40,.7f,.6f,.2f); S.Drum(At+2,86,42,.6f,.4f,.2f);
			for(int32 K=0;K<4;K++) if(K||B%4!=3) S.Bell(At+K+.5f,K%2?31.f:26.f,.05f,.35f,K%2?.6f:-.5f);
			S.Hold(0,At,Len,Q-12,.2f,.3f,.6f,9,.3f); S.Hold(0,At,Len,Q+T,.05f,.7f,.8f,10,.8f,.4f);
			for(int32 K=0;K<8;K++) S.Pluck(At+K*.5f,Q-12+(K%4==3?7:0),K%2?.12f:.24f,.4f,0,.7f);
			break;
		case 2:
			// Ripples up and back down again in every bar.
			for(int32 K=0;K<6;K++) { const int32 Up[]={0,1,2,3,2,1}; S.Pluck(At+K,Chord(P,B,Up[K])+(B%2?12:0),K?.17f:.26f,1.8f,(K-2.5f)*.3f,.5f); }
			S.Hold(1,At,Len,Q-12,.17f,.6f,.9f,5,.3f); S.Hold(2,At,Len,Q+T,.04f,1,1.2f,14,.9f,.9f);
			if(B%2) S.Slide(At+3,2.4f,Q+31.f,Q+24.f,.022f,.7f,.1f);
			break;
		case 3:
			// The bass steps, waits, and steps again; a heel taps after it.
			S.Pluck(At,Q-12,.46f,.8f,-.1f,.7f); S.Pluck(At+1.5f,Q-12,.34f,.5f,-.1f,.7f); S.Pluck(At+2,Q-5,.4f,.6f,-.1f,.7f); S.Pluck(At+3,Q-12+T,.36f,.5f,-.1f,.7f);
			for(int32 K=0;K<2;K++) for(int32 N:{0,T,7}) S.Hold(0,At+1+K*2,.22f,Q+N,.07f,.01f,.08f,14,.6f);
			S.Drum(At+1.5f,320,250,.05f,.22f,.9f,.5f); S.Drum(At+3.5f,320,250,.05f,.16f,.9f,-.5f); if(B%4==3) S.Drum(At+3.75f,320,250,.05f,.2f,.9f,.2f);
			break;
		case 4:
			// Wings: one held chord that trembles, louder towards the middle of each bar.
			for(int32 K=0;K<20;K++) { const float Up=1-FMath::Abs(K-10)/12.f; S.Hold(0,At+K*.25f,.11f,Q+(K%2?1:0)+12,.035f+.05f*Up,.012f,.05f,13,.8f); }
			S.Pluck(At,Q-12,.42f,.9f,0,.65f); S.Pluck(At+3,Q-5,.34f,.8f,0,.65f);
			S.Hold(1,At,Len,Q,.07f,.5f,.5f,6,.5f,.8f); S.Drum(At,98,48,.4f,.42f,.25f); S.Drum(At+3,98,54,.3f,.3f,.25f);
			break;
		case 5:
			// A clock behind the shelves, drips, and a cello that has read everything.
			for(int32 K=0;K<8;K++) S.Drum(At+K*.5f,K%2?520.f:640.f,K%2?480.f:600.f,.03f,.09f,.6f,K%2?.3f:-.3f);
			S.Hold(0,At,Len,Q-12,.19f,.5f,1,9,.3f,.4f); S.Hold(0,At+2,2,Q+T,.06f,.6f,.9f,10,.7f,.5f);
			S.Slide(At+1.7f,.35f,Q+38.f,Q+31.f,.03f,B%2?.7f:-.7f,.05f);
			for(int32 K=0;K<4;K++) S.Pluck(At+K+.5f,Chord(P,B,3-K)+12,.13f,1.4f,(K-1.5f)*.4f,.55f);
			break;
		case 6:
			// Two wheels of different sizes: seven steps below, and a bell every third one above.
			for(int32 K=0;K<7;K++) { const int32 Up[]={0,2,3,5,3,2,1}; S.Pluck(At+K,Chord(P,B,Up[K]),.17f,1.5f,FMath::Sin((B*7+K)*.45f)*.8f,.4f); }
			for(int32 K=0;K<7;K++) if((B*7+K)%3==0) S.Bell(At+K,Chord(P,B,2)+24,.03f,2.4f,FMath::Cos((B*7+K)*.3f)*.9f);
			S.Hold(0,At,Len,Q-12,.12f,.8f,1.2f,7,.3f); S.Hold(2,At,Len,Q+T+12,.03f,1.6f,1.6f,14,1,.5f);
			break;
		case 7:
			// Oom, pah, pah on cold pipes.
			S.Hold(1,At,.6f,Q-12,.3f,.02f,.1f,9,.1f);
			for(int32 K=1;K<3;K++) for(int32 N:{T,7}) S.Hold(1,At+K,.35f,Q+N,.09f,.015f,.08f,11,.6f,1.6f);
			S.Drum(At,100,50,.25f,.4f,.3f); for(int32 K=1;K<3;K++) S.Hiss(At+K,.05f,.07f,false,.4f);
			if(B%2==0) for(int32 K=0;K<6;K++) S.Hiss(At+K*.5f,.035f,K%2?.05f:.08f,false,-.6f);
			if(B%8==7) S.Bell(At+1,36,.05f,1.4f,.7f);
			break;
		case 8:
			// A slow heart under the grass. The hill breathes in for a bar and out for a bar.
			S.Drum(At,64,36,1.1f,.6f,.08f); S.Drum(At+.45f,58,34,1,.36f,.06f);
			S.Hold(0,At,Len,Q-24,.2f,1.2f,1.6f,7,.2f); S.Hold(0,At,Len,Q-12+7,.11f,1.4f,1.6f,8,.6f); S.Hold(0,At,Len,Q+T,.05f,1.6f,1.6f,10,.9f,.4f);
			S.Hiss(At+.5f,3,B%2?.022f:.035f,B%2==0,B%2?.4f:-.4f);
			if(B%2) for(int32 K=0;K<3;K++) S.Pluck(At+2+K*.33f,Chord(P,B,K+1)+12,.13f,1.6f,.5f-K*.4f,.4f);
			break;
		default:
			// A lamp, a pendulum, and somebody breathing in the next bed.
			S.Bell(At,B%2?7:12,.05f,1.1f,-.5f); S.Drum(At,440,400,.03f,.1f,.4f,-.4f); S.Drum(At+2,400,360,.03f,.08f,.4f,.4f);
			S.Hold(2,At,Len,Q,.045f,1.3f,1.8f,15,.9f,.5f); S.Hold(0,At,Len,Q-12,.12f,1,1.5f,7,.3f); S.Hold(0,At,Len,Q+T,.045f,1.3f,1.5f,10,.8f,.5f);
			for(int32 K=0;K<8;K++) { const int32 Up[]={0,2,3,4,5,4,3,2}; S.Pluck(At+K*.5f,Chord(P,B,Up[K]),.13f,1.7f,(K-3.5f)*.15f,.6f); }
			if(B==7) for(int32 K=0;K<5;K++) S.Bell(At+K*.5f,24.f+(K==0?0:K==1?4:K==2?7:K==3?12:16),.045f,3,(K-2)*.35f);
			break;
		}
	}
	Whistle(P,Turns,[&](float At,int32 N,float Len,int32 R)
	{
		switch(Late)
		{
		case 0: S.Hold(2,At,Len*.95f,N,.15f,.2f,.9f,18,.3f,.8f); S.Bell(At,N+24,.035f,3.5f,.4f); break;
		case 1: S.Bell(At,N,.17f,2.6f,-.1f); S.Bell(At,N+12,.06f,1.8f,.3f); if(R) S.Hold(0,At,Len*.9f,N,.1f,.05f,.3f,13,.5f,.4f); break;
		case 2: S.Slide(At,Len*.95f,N-.8f,float(N),.12f,-.1f,.25f); if(R) S.Bell(At,N+12,.06f,2.4f,.4f); break;
		case 3: S.Hold(0,At,Len*.75f,N,.17f,.02f,.12f,16,.2f,1.2f); if(R) S.Pluck(At,N+12,.18f,.5f,.4f,.2f); break;
		case 4: S.Hold(1,At,Len*.9f,N,.16f,.04f,.2f,12,.25f,1.4f); if(R) S.Pluck(At,N+12,.16f,.8f,-.4f,.25f); break;
		case 5: S.Pluck(At,N,.34f,2.4f,-.15f,.35f); S.Bell(At,N+12,.045f,2.6f,.35f); break;
		case 6: S.Hold(1,At,Len*.95f,N,.13f,.12f,.6f,8,.4f,.7f); if(R) S.Bell(At,N+12,.055f,3,-.3f); break;
		case 7: S.Hold(1,At,Len*.7f,N,.17f,.015f,.07f,13,.2f,1.8f); if(R) { S.Hold(1,At,Len*.6f,N+12.12f,.07f,.015f,.07f,9,.5f,1.8f); S.Bell(At,N+24,.03f,.8f,.6f); } break;
		case 8:
			// The horn, then the same call from the other side of the valley.
			S.Hold(0,At,Len*.95f,N-12,.24f,.09f,.4f,10,.2f,.3f); S.Hold(1,At,Len*.95f,N,.09f,.09f,.4f,6,.2f); S.Hold(1,At+2,Len*.8f,N,.03f,.2f,1.2f,5,1);
			break;
		default: S.Bell(At,N+12,.14f,2.8f,.1f); S.Hold(1,At,Len*.95f,N,.05f,.15f,.6f,7,.3f,.9f); break;
		}
	});
	const float Size[LateCount]={.94f,.84f,.88f,.68f,.76f,.88f,.93f,.78f,.92f,.86f}, Wet[LateCount]={.7f,.34f,.46f,.17f,.24f,.42f,.6f,.26f,.52f,.4f};
	const float Loud[LateCount]={.09f,.108f,.1f,.108f,.104f,.095f,.095f,.106f,.098f,.092f};
	S.Finish(Out,Size[Late],Wet[Late],Loud[Late]);
}
/** What a place adds to the drums while people are fighting in it, one beat at a time. */
void LateAccent(int32 Place,FScore& S,const FPlace& P,int32 B,int32 K,float At,bool bBoss)
{
	const int32 Q=P.Root[B%8], T=P.Third[B%8]; const float G=bBoss?1.f:.7f;
	switch(Place-FirstLate)
	{
	case 0: if(K==0) S.Hold(2,At,float(P.Metre)*.9f,Q+12,.09f*G,.1f,.4f,17,1,.8f); S.Bell(At+.5f,Chord(P,B,K%4)+24,.03f*G,.7f,K%2?.7f:-.7f); break;
	case 1: S.Bell(At,K%2?31.f:26.f,.09f*G,.3f,K%2?.5f:-.5f); if(K==2) S.Bell(At+.5f,38,.07f*G,.25f,.2f); break;
	case 2: for(int32 J=0;J<2;J++) S.Pluck(At+J*.5f,Chord(P,B,K<3?K+J:6-K-J)+12,.17f*G,.6f,(K-2.5f)*.3f,.3f); break;
	case 3: S.Drum(At+.5f,330,250,.05f,.34f*G,1,.5f); if(K%2) for(int32 N:{0,T,7}) S.Hold(0,At,.2f,Q+N+12,.08f*G,.01f,.06f,17,.6f); break;
	case 4: for(int32 J=0;J<4;J++) S.Hold(0,At+J*.25f,.1f,Q+(J%2?13:12),.08f*G,.01f,.04f,16,.9f); break;
	case 5: S.Drum(At,620,560,.03f,.26f*G,.8f,-.4f); S.Drum(At+.5f,500,460,.03f,.2f*G,.8f,.4f); if(K==3) S.Slide(At,.4f,Q+31.f,Q+19.f,.05f*G,.6f,.1f); break;
	case 6: if((B*P.Metre+K)%3==0) S.Bell(At,Chord(P,B,2)+24,.07f*G,1.3f,K%2?.7f:-.7f); S.Pluck(At+.5f,Chord(P,B,K%4)+12,.18f*G,.5f,.4f,.25f); break;
	case 7: if(K) for(int32 N:{T,7}) S.Hold(1,At,.3f,Q+N+12,.1f*G,.012f,.06f,12,.7f,1.8f); S.Hiss(At+.5f,.04f,.1f*G,false,-.6f); break;
	case 8: S.Drum(At+.66f,84,44,.5f,.5f*G,.2f,-.4f); if(K==0) { S.Hold(0,At,1.6f,Q-12,.2f*G,.06f,.4f,12,.4f); S.Hold(0,At,1.6f,Q-5,.16f*G,.06f,.4f,12,.4f); } break;
	default:
		if(K==0) S.Bell(At,Q+24,.07f*G,1.6f,-.4f);
		S.Pluck(At+.25f,Chord(P,B,K+1)+12,.15f*G,.6f,.5f,.25f); S.Pluck(At+.75f,Chord(P,B,K+2)+12,.13f*G,.6f,-.5f,.25f);
		break;
	}
}
