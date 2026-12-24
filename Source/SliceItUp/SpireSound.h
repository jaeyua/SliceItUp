#pragma once
#include "CoreMinimal.h"
#include "HAL/CriticalSection.h"

// Every sound is synthesised at startup and mixed here, so the game ships without audio files.

enum class ESpireSound : uint8
{
	Swing, Heavy, Bow, Hit, Crunch, Block, Parry, Kill, BossDeath, Hurt, Jump, Land, Roll, Dash, Dive, Slam,
	Bolt, Nova, Throw, Shatter, Pickup, Alert, Cast, BossSlam, Select, Buy, Win, Lose, Step,
	// One attack, skill and ultimate per hero, in the order the heroes are listed.
	SwingRen, SwingIone, SwingVerrine, SwingTessho, SwingJuno, SwingSable, SwingTamsin, SwingBastian, SwingJay, SwingFashion, SwingMovement, SwingLifter, SwingUnmasked, SwingUnanswered, SwingGil, SwingSaffi, SwingDelphine, SwingOren, SwingCochi, SwingIko, SwingDagny, SwingAnselm, SwingHalloran, SwingWren, SwingMarlowe, SwingPilar, SwingBruno, SwingOttilie, SwingCassio, SwingNoor, SwingIsko, SwingDodong, SwingLigaya, SwingSaw, SwingOrganist,
	SkillRen, SkillIone, SkillVerrine, SkillTessho, SkillJuno, SkillSable, SkillTamsin, SkillBastian, SkillJay, SkillFashion, SkillMovement, SkillLifter, SkillUnmasked, SkillUnanswered, SkillGil, SkillSaffi, SkillDelphine, SkillOren, SkillCochi, SkillIko, SkillDagny, SkillAnselm, SkillHalloran, SkillWren, SkillMarlowe, SkillPilar, SkillBruno, SkillOttilie, SkillCassio, SkillNoor, SkillIsko, SkillDodong, SkillLigaya, SkillSaw, SkillOrganist,
	UltRen, UltIone, UltVerrine, UltTessho, UltJuno, UltSable, UltTamsin, UltBastian, UltJay, UltFashion, UltMovement, UltLifter, UltUnmasked, UltUnanswered, UltGil, UltSaffi, UltDelphine, UltOren, UltCochi, UltIko, UltDagny, UltAnselm, UltHalloran, UltWren, UltMarlowe, UltPilar, UltBruno, UltOttilie, UltCassio, UltNoor, UltIsko, UltDodong, UltLigaya, UltSaw, UltOrganist,
	Ghost, Reopen, Zap, Chest, Heartbeat, Clink, Winch, LiftStop, Sever, Verdict, Renew,
	// The newer places, then the moves everyone has.
	Late, Whistle, Express, Freeze, Smash, Toll, Downfall, Snip, Shade, Twang, Skip, Sonata, Toccata, Count
};

/** Four delay lines feeding one another: the echo of a place. */
class FSpireRoom
{
public:
	/** Size scales the delays (1 at full rate), Decay is how much comes back, Damp dulls it. */
	void Set(float InSize,float InDecay,float InDamp);
	void Tune(float InDecay,float InDamp) { Decay=InDecay; Damp=InDamp; }
	void Step(float InL,float InR,float& OutL,float& OutR);
private:
	TArray<float> Line[4];
	int32 At[4]={0,0,0,0};
	float Low[4]={0,0,0,0};
	float Decay=.8f, Damp=.3f;
};
struct FSpireLayer { TArray<int16> Data; float Gain=0, Want=0; };

class FSpireMixer
{
public:
	enum { Menu, Roof, Halls, Cave, Battle, Boss, Rage, Local, LocalBattle, LocalBoss, LayerCount };
	static constexpr int32 Rate=44100;
	void Bake();
	/** The musician's solo, written only once that hero is played. */
	void BakeSolo(); void BakeOrgan();
	/** Slow, and safe to run on another thread while Render plays. */
	void BakeMusic();
	/** Moves to another place; true when its music has to be written with BakePlace, parts 0 to 2. */
	bool Enter(int32 Realm);
	void BakePlace(int32 Realm,int32 Part);
	/** Music a hero brings along, 0 to 2: written once by BakeForm, heard instead of the place while Which says so (-1: nobody's). */
	void BakeForm(int32 Form);
	void Form(int32 Which,float Level);
	/** Pan runs from -1 (left) to 1 (right). */
	void Play(ESpireSound Sound,float Volume=1,float Pan=0,float Pitch=1);
	/** Storey -1 to 1, Heat 0 to 1 for the fight, Foe 0 to 1 for the Warden and Anger for its last stretch. */
	void Music(bool bMenu,int32 Storey,float Heat,float Foe,float Anger,float Level);
	void Mute(bool bInMuted);
	/** While a hero performs, the score keeps low under it. Holding stops the piece where it is; ending early fades it out. */
	void Perform(bool bPlaying,bool bHeld);
	static bool Solo(int32 Sound) { return Sound==int32(ESpireSound::Sonata)||Sound==int32(ESpireSound::Toccata); }
	/** Where the loudest piece is, in beats from its start; false when nothing plays. */
	bool Beat(float& At,float& Bpm);
	void Volume(float InMusic,float InEffects);
	/** Fills interleaved stereo samples. Called from the audio thread. */
	void Render(int16* Out,int32 Frames);

private:
	struct FVoice { int32 Sound; float At, Step, Left, Right; };
	TArray<float> Bank[int32(ESpireSound::Count)];
	FSpireLayer Layers[LayerCount], Own[3];
	float OwnAt[3]={0,0,0}, Yield=0;
	int32 OwnNow=-1;
	TArray<FVoice> Voices;
	FCriticalSection Lock;
	// Menu, exploring and Warden each keep their own place; layers of one group stay in step.
	float Position[5]={0,0,0,0,0}, Master=1, MusicLevel=1, EffectLevel=1, Duck=0, Wet=.2f, WantWet=.2f;
	FSpireRoom Room;
	float Stage=0, Fade=1;
	bool bMuted=false, bOnStage=false, bHold=false;
	int32 Place=0;
};
