#pragma once
#include "CoreMinimal.h"

// The playable cast: numbers and words for each hero. What their skills do lives in SpireHeroes.cpp.

/** How many places the road has; test builds go further than what is finished. */
#ifndef SPIRE_STOPS
#define SPIRE_STOPS 17
#endif
/** The places, in the order they were built. */
namespace SpireRealm { enum { Halls, Nursery, Hills, Station, Hush, Orchard, Laundry, Saltworks, Bells, Aquarium, Understage, Apiary, Archive, Observatory, Carnival, Bonegarden, Throne, Count, Stops=SPIRE_STOPS }; }

namespace SpireHero { enum { Ren, Ione, Verrine, Tessho, Juno, Sable, Tamsin, Bastian, Jay, Fashion, Movement, Lifter, Unmasked, Unanswered, Gil, Saffi, Delphine, Oren, Cochi, Iko, Dagny, Anselm, Halloran, Wren, Marlowe, Pilar, Bruno, Ottilie, Cassio, Noor, Isko, Dodong, Ligaya, Saw, Organist, Count, First=8, Late=33 }; }

struct FSpireHeroInfo
{
	const TCHAR* Name;
	const TCHAR* Role;
	const TCHAR* Weapon;
	const TCHAR* Passive[2];
	const TCHAR* Skill;
	const TCHAR* SkillText;
	const TCHAR* Ultimate;
	const TCHAR* UltimateText;
	uint32 Tone, Edge;
	int32 Health;
	float Speed;
	// Attack: damage per hit, extra on the third, reach, frames per swing, frames until the next.
	int32 Damage, Finisher;
	float Reach;
	int32 Time, Cool;
	bool bPierce;
	float Power;
	int32 SkillWait, UltimateWait;
	// Shown as bars on the select screen, out of five.
	int32 Bars[4];
};
const FSpireHeroInfo& SpireHeroInfo(int32 Hero);

struct FSpireTier
{
	const TCHAR* Name;
	int32 Price;
	uint32 Tone;
};
constexpr int32 SpireTierCount=5;
/** Looks a hero can buy: the first eight stop at mythical, later ones have a Titan. */
inline int32 SpireLooks(int32 Hero) { return Hero<SpireHero::First?4:Hero==SpireHero::Saw?SpireTierCount+1:SpireTierCount; }
/** What a skin does to cuts, hits, kills and dashes: a theme, two colours and how much of it. */
namespace SpireTheme { enum { Plain, Sawdust, Paper, Voltage, Gearwork, Spores, Meltdown, Rage }; }
struct FSpireFlair { int32 Theme; uint32 A, B; float Much; };
const FSpireFlair& SpireFlair(int32 Hero,int32 Look);
/** One form of the sawhand: its words and the numbers of its swing. */
struct FSpireSawForm { const TCHAR* Name; const TCHAR* Skill; const TCHAR* Ultimate; uint32 Tone, Edge; int32 Damage, Finisher; float Reach; int32 Time, Cool; bool bPierce; float Power; int32 SkillWait; };
const FSpireSawForm& SpireSawForm(int32 Form);
/** Vanguard, reaper, conductor, omen, and one that belongs to its maker. */
constexpr int32 SpireClassCount=5;
int32 SpireClassOf(int32 Hero);
const TCHAR* SpireClassName(int32 Class);
const FSpireTier& SpireTierInfo(int32 Tier);
/** Look 0 is the hero's usual one. */
const TCHAR* SpireLookName(int32 Hero,int32 Look);
