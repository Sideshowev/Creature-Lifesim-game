// Everything a creature's genome sets (scope doc, Step 6: Kinds of gene).
//
// FCreatureGenes is one creature's numbers at one moment of its life: the
// genome read for its sex and its stage of life. SimGenome.h turns a genome
// into this. Nothing here is scripted behaviour: these are sizes, speeds and
// amounts, and the lessons a creature is born knowing.
//
// The numbers are starting values for tuning.

#pragma once

#include "SimApi.h"
#include "SimBrain.h"
#include "SimChemistry.h"
#include "SimTypes.h"

#include <array>
#include <cstdint>

// A hatchling's sex is random. It is not in the genome.
enum class ESex : std::uint8_t
{
	Female,
	Male
};

// The stages of a life after hatching (scope doc, Step 8). An egg is an object
// in the world, not a stage of a creature. Never reorder: genes store these numbers.
enum class ELifeStage : std::uint8_t
{
	Baby,   // Small and slow. Learns fastest and tries new things most.
	Child,  // Full speed. Still learns quickly.
	Adult,  // Can breed. Learning settles to its normal speed.
	Old,    // Walks slower, tires sooner, heals more slowly, can no longer breed.

	Count = 4
};

// What an event does to the creature's chemistry. Amounts are 0 to 1.
struct FReactionGenes
{
	// The hand. It is the strongest source of reward and punishment.
	double ScratchReward = 0.6;
	double ScratchBoredomRelief = 0.05;    // A scratch is also attention.
	double SlapPunishment = 0.6;
	double SlapPain = 0.15;                // Fear follows from the pain.

	// Words. They are the weakest source.
	double PraiseReward = 0.2;
	double ScoldPunishment = 0.2;

	// Hunger takes the joy out of kindness. From this much hunger on, a
	// scratch or a word of praise rewards less, down to nothing at the most
	// hunger there is. Without this, a creature that was scratched again and
	// again could stay by the hand until it starved.
	double JoyFadesFromHunger = 0.6;

	// Being hit by another creature. It never lowers health.
	double HitPain = 0.2;

	// Wariness: what has hurt a creature becomes frightening to have near.
	// It builds with each hurt, fades over days and is eased by kindness from
	// the same thing. A little of it does nothing, so a slap now and then
	// among scratches never makes a creature fear the hand. Heavy slapping does.
	double WarinessPerPain = 0.7;          // Added for each unit of pain. A slap's pain is 0.15, so about a tenth a slap.
	double WarinessTolerated = 0.3;        // Wariness up to this causes no fear.
	double WarinessHalfLifeHours = 24.0;   // Left alone, it halves in this many hours of play.
	double WarinessEasedPerScratch = 0.05; // A scratch from the hand wins a little trust back.
	double WaryPull = 0.5;                 // A creature keeps an eye on what it dreads: extra pull on its attention at full dread.

	// Weakness (scope doc, Step 8: "A creature close to death shows it: it
	// walks slowly, rests often, and says its words for hunger or pain").
	// A creature is weak when its health is under WeakBelowHealth, and
	// wholly weak when it has none left. These are things its body does,
	// whatever its brain has chosen: it walks slower, it has to stop for
	// breath, and it calls out its hunger or its pain without stopping to.
	// The weaker it is, the more of each.
	double WeakBelowHealth = 0.5;
	double WeakWalkSlowdown = 0.3;         // Of its walking speed, lost when wholly weak.
	double WeakBreathSeconds = 3.0;        // How long it stops each time it is out of breath.
	double WeakWalkSecondsAtWorst = 6.0;   // How long it can walk between stops when wholly weak. Half as weak, twice as long.
	double WeakCallSecondsAtWorst = 15.0;  // The time between its calls when wholly weak. Half as weak, twice as long.

	// Acting on a thing that does nothing in return is a small disappointment:
	// eating what cannot be eaten, pushing what does not move, pushing an empty machine.
	// Without this a creature that learned to push a toy pushes everything.
	double FutileActPunishment = 0.05;

	// Play, exploring and company lower boredom.
	double PlayBoredomRelief = 0.15;                       // For each push or pull of a toy.
	double WanderBoredomRelief = 0.1;                      // Each time it reaches the place it set out to wander to.
	double CompanyBoredomReliefPerSecond = 1.0 / 1200.0;   // While another creature is close.
};

// Having young (scope doc, Step 8: Breeding). Breeding is slow on purpose:
// a mother has only a few children in her life.
struct FBreedingGenes
{
	double MateUrgeNeeded = 0.5;               // The urge to mate must be at least this for a creature to be ready.
	double CarryEggSeconds = 7200.0;           // A mother carries her egg for a couple of hours of play.
	double RestAfterLayingSeconds = 36000.0;   // After laying she cannot conceive again for about ten hours of play.

	// A mother recovers only while she is well fed (scope doc, Step 9: "a
	// crowded world breeds more slowly long before anyone starves"). While
	// her energy is at least RecoverNeedsEnergy her rest runs down faster
	// than the clock, and while it is not, some of it comes back. In a
	// valley with food to spare she is that well fed nine tenths of the
	// time, and her rest takes its ten hours. However she fares, she can
	// conceive again after RestAtMostTimes that long, so a crowded world
	// still has a few young and does not lose a whole generation.
	double RecoverNeedsEnergy = 0.9;
	double RecoverWhenFed = 1.3;               // Seconds of rest that pass in each second she is that well fed.
	double RecoverLostWhenNot = 1.0;           // Seconds of rest that come back in each second she is not.
	double RestAtMostTimes = 3.5;

	// A young female comes of age with this share of a mother's rest still
	// to get through, on the same terms. With food to spare that is five
	// hours. In a crowded valley it is up to seventeen, so the young of one
	// season do not all have young of their own at once.
	double ComingOfAgeShare = 0.5;
	double EggHatchSeconds = 3600.0;           // Read from the child's own genes: how long its egg takes to hatch.
};

// How far and how well each sense works. Distances are in metres.
struct FSenseGenes
{
	double SightRange = 18.0;
	double SightHalfAngleDegrees = 70.0;   // Sees this far to each side of where it faces.
	double HearingRange = 15.0;
	double SmellThreshold = 0.05;          // The faintest smell it notices, 0 to 1.
};

struct FBodyGenes
{
	double Size = 1.0;                     // Height, where 1 is a standard adult.
	double WalkSpeed = 1.2;                // Metres per second.
	double Reach = 0.6;                    // How close it must be to work, eat or pick up a thing. Metres.
};

// When each stage of life starts, as a level of the age chemical (0 at
// hatching, 1 at the end of a full life). Of about 80 hours a creature spends
// roughly 5 as a baby, 12 as a child, 45 as an adult and 18 in old age.
struct FLifeStageGenes
{
	double ChildAtAge = 5.0 / 80.0;
	double AdultAtAge = 17.0 / 80.0;
	double OldAtAge = 62.0 / 80.0;
};

// How a creature looks. The picture is drawn later, with the art: these are
// the dials it will read. Every value is 0 to 1 unless noted.
struct FLooksGenes
{
	double CoatHue = 0.11;                 // Round the colour wheel. Cream sits near 0.11.
	double CoatRichness = 0.25;            // 0 is grey, 1 is the full colour.
	double CoatLightness = 0.85;
	double MarkingHue = 0.30;              // The colour of its dapples.
	double MarkingRichness = 0.35;
	double MarkingAmount = 0.3;            // The share of the coat that is dappled.
	double EyeHue = 0.08;
	double EarSize = 1.0;                  // 1 is standard.
	double TailFluff = 1.0;                // 1 is standard.
	double FurLength = 1.0;                // 1 is standard.
	double AntennaLength = 1.0;            // 1 is standard.
	double Build = 0.5;                    // 0 is slim, 1 is stocky.
};

// A born pull of attention: when it feels this drive, this kind of object draws its eye.
struct FAttentionInstinct
{
	EDrive Drive = EDrive::Hunger;
	EObjectKind Kind = EObjectKind::Food;
	double Strength = 0.5;
};

// The lessons a creature is born knowing, or comes to know at a later stage of life.
struct SIMCORE_API FInstinctSet
{
	static constexpr int MaxAttentionPulls = 16;

	std::array<FInstinct, SimBrain::MaxInstincts> Instincts{};
	int InstinctCount = 0;

	std::array<FAttentionInstinct, MaxAttentionPulls> AttentionPulls{};
	int AttentionPullCount = 0;

	// Each returns false when there is no room left.
	bool Add(const FInstinct& Instinct);
	bool Add(const FAttentionInstinct& Pull);
};

struct FCreatureGenes
{
	FChemistryGenes Chemistry;
	FBrainGenes Brain;

	// Falling asleep and waking.
	double WakeWhenTirednessBelow = 0.1;
	double WakeWhenPainAbove = 0.5;
	double SleepNeedsTiredness = 0.2;      // Choosing to sleep does nothing when the creature is not tired.
	double RestToSleepSeconds = 30.0;      // A tired creature that rests this long dozes off.

	FReactionGenes Reactions;
	FSenseGenes Senses;
	FBodyGenes Body;
	FLifeStageGenes Stages;
	FBreedingGenes Breeding;
	FLooksGenes Looks;

	// Empty unless a genome filled it. The creature wires these into its brain when it is made.
	FInstinctSet Instincts;
};
