// One creature: a body chemistry, a brain, and its own stream of chance.
//
// This is the core loop of the scope doc: the chemistry makes the creature
// feel something, the brain picks an action, the body acts, and the world
// answers by changing the chemistry, which teaches the brain.
//
// The creature does not know the world. The world tells it what it can sense
// each step, reads the action it chose, and applies what that action does
// through GetChemistry().Add(): food for eating, pain for a hazard, reward
// for a scratch from the hand.

#pragma once

#include "SimApi.h"
#include "SimBrain.h"
#include "SimChemistry.h"
#include "SimCreatureGenes.h"
#include "SimGenome.h"
#include "SimRandom.h"
#include "SimTypes.h"
#include "SimWords.h"

#include <array>
#include <cstdint>

// What the world tells a creature each step.
struct FCreatureSenses
{
	// For each kind of object: 0 if it cannot be sensed, up to 1 when right beside the creature.
	// The world leaves out what a sleeping creature cannot sense.
	std::array<double, SimTypes::ObjectKindCount> Nearness{};
	std::array<double, SimTypes::ObjectKindCount> ExtraPull{};
	std::array<double, SimTypes::ObjectKindCount> AttentionNudge{};
	std::array<double, SimTypes::ActionCount> ActionNudge{};

	bool bOnBed = false;

	// Set by the world. Without it the creature goes by its own action: it
	// counts as walking whenever it chooses to come, run or wander, and fears
	// a hazard by how near it looks.
	bool bInWorld = false;
	bool bWalked = false;      // It walked during the last step.
	bool bMaySleep = true;     // False while it is still on its way to the bed it chose to sleep on.
	double Danger = 0.0;       // 0 when no hazard is close, up to 1 when it touches one.
	double Darkness = 0.0;     // 0 in full light, 1 in the dark.

	// Only for a creature made without a genome, which does not grow by
	// itself: 0 for a hatchling, 1 for an adult. A creature made from a
	// genome works out its own maturity from its age and ignores this.
	double Maturity = 1.0;
};

struct FSaveFields;

class SIMCORE_API FCreature
{
public:
	// A creature with fixed numbers and no genome. It does not grow or grow
	// old. Mostly for tests.
	// Seed is the world's seed. Stream must be different for every creature.
	FCreature(const FCreatureGenes& InGenes, std::uint64_t Seed, std::uint64_t Stream);

	// A hatchling built from a genome (scope doc, Step 8: Life). It grows
	// through the stages of life as its age chemical rises: each stage
	// switches on the genes for that stage and changes nothing else, so
	// everything the creature has learned stays.
	FCreature(const FGenome& InGenome, ESex InSex, std::uint64_t Seed, std::uint64_t Stream);

	// Runs one simulation step. Does nothing once the creature is dead.
	void Step(const FCreatureSenses& Senses);

	// What the creature is doing now, and to what kind of object.
	EAction GetAction() const;
	int GetFocusKind() const;              // An EObjectKind, or SimBrain::NoFocus.
	bool DecidedThisStep() const;
	bool IsSleeping() const;
	bool IsDead() const;

	// The creature's numbers as they are now, at its present stage of life.
	const FCreatureGenes& GetGenes() const;

	bool HasGenome() const;
	const FGenome& GetGenome() const;      // Empty if it was made without one.
	ESex GetSex() const;
	ELifeStage GetStage() const;

	// 0 at hatching, rising to 1 when it becomes an adult.
	double GetMaturity() const;

	// 0 until old age starts, then rising to 1 at the end of a full life.
	double GetOldAge() const;

	// An adult that is not yet old. Whether it is ready to breed also depends on its urge to mate.
	bool IsBreedingAge() const;

	// Breeding (scope doc, Step 8). The world decides when two creatures have
	// mated: the creature only knows whether it is ready, and a mother carries
	// her egg until it is time to lay it.
	//
	// Ready: awake, of breeding age, healthy, well fed, and feeling the urge.
	// A female is not ready while she carries an egg or rests after laying one.
	bool IsReadyToMate() const;

	// Mating lowers the urge to nothing. That fall is the reward for it.
	void Mated();

	// A mother conceives a child of hers and the father's. Its genome is mixed
	// from both with gentle mutation, and its sex is chance: FemaleChance says
	// how likely a daughter is. Returns false, and
	// changes nothing, if she cannot: not a female made from a genome, already
	// carrying, or still resting.
	bool Conceive(const FGenome& Father, double FemaleChance = 0.5);

	bool IsCarryingEgg() const;
	double GetCarrySecondsLeft() const;        // Until she lays the egg she carries.
	double GetRestSecondsLeft() const;         // Until she can conceive again.

	// True once she has carried her egg long enough. The world then takes it
	// with LayEgg() and puts it where she stands.
	bool HasEggToLay() const;
	bool LayEgg(FGenome& OutChild, ESex& OutSex);

	// She keeps still for a few seconds before she lays her egg, and for a few after.
	static constexpr double SettleToLaySeconds = 5.0;
	static constexpr double StaysByEggSeconds = 5.0;
	bool IsLaying() const;

	// Wariness (see FReactionGenes). The world tells the creature what hurt
	// it and what was kind to it. Kinds of thing, not single things: a
	// creature cannot tell one hand, or one hazard, from another.
	void HurtBy(EObjectKind Kind, double Pain);
	void SoothedBy(EObjectKind Kind);
	double GetWariness(EObjectKind Kind) const;
	double GetDread() const;               // How frightening its surroundings were to it on the last step, 0 to 1.

	// Words (scope doc, Step 7). The creature hears one word in the moment it
	// is in: what it attends to, what it is doing, what it feels most. The
	// word is tied a little to each, and a word it already knows nudges it.
	// A dead or sleeping creature hears nothing.
	FHeardResult HearWord(const char* Text, bool bPraised = false, bool bScolded = false, bool bOwnName = false, bool bShown = false);

	// How weak it is: 0 while its health is at least WeakBelowHealth, rising
	// to 1 as its health runs out. The game shows this in how it moves.
	double GetWeakness() const;

	// How much a scratch or praise pleases it: 1, falling to 0 as it starves.
	double GetJoy() const;

	// How readily it follows requests, 0 to 1. It grows when a reward comes
	// just after it did, or looked at, what a word it knows asked for, and
	// shrinks when a punishment does. It makes every known word nudge harder.
	// No word ever becomes a command.
	double GetHeeding() const;
	bool IsFollowingRequest() const;       // It is doing or looking at what a word it has just heard asked for.

	// What it says when it chooses to speak. With a strong need: its name, if
	// it knows it, and its word for the need, or a babble if it has no word.
	// Otherwise what it is about to do: its word for the act and its word
	// for the thing, whichever of the two it has. A creature with a need
	// takes turns between the two. Returns how many words, and counts them
	// as said.
	int ComposeSpeech(FWordText* Out, int Max, bool& bOutBabble);

	// What a weak creature calls out: its hunger or its pain, whichever is
	// worse, when that is strong enough to speak of. Its name and its word
	// for the need, or a babble when it has no word. Returns how many words.
	int ComposeCall(FWordText* Out, int Max, bool& bOutBabble);

	FWordMemory& GetWords();
	const FWordMemory& GetWords() const;
	const FWordRules& GetWordRules() const;

	FChemistry& GetChemistry();
	const FChemistry& GetChemistry() const;
	FBrain& GetBrain();
	const FBrain& GetBrain() const;

private:
	friend struct FSaveFields;             // Lists every field for the save file.

	void WireInstincts(const FInstinctSet& Lessons);
	void UpdateStage();
	int SayNeed(int Need, FWordText* Out, int Max, bool& bOutBabble);

	FCreatureGenes Genes;
	FChemistry Chemistry;
	FBrain Brain;
	FSimRandom Random;
	FGenome Genome;
	bool bHasGenome = false;
	ESex Sex = ESex::Female;
	ELifeStage Stage = ELifeStage::Adult;
	double Maturity = 1.0;
	double OldAge = 0.0;
	bool bSleeping = false;
	bool bDecidedThisStep = false;
	int TiredRestSteps = 0;

	// Words: what it knows, and the nudges of words it has just heard.
	FWordMemory Words;
	FWordRules WordRules;
	std::array<double, SimTypes::ObjectKindCount> HeardKindPull{};
	std::array<double, SimTypes::ObjectKindCount> Wariness{};
	double Dread = 0.0;
	std::array<double, SimTypes::ActionCount> HeardActionNudge{};
	int StepsSinceWordFade = 0;

	// Following requests. What it has just been asked to do or to look at,
	// fading like the nudges. Only a word heard when it was not doing so already asks.
	std::array<double, SimTypes::ObjectKindCount> AskedKind{};
	std::array<double, SimTypes::ActionCount> AskedAction{};
	double Heeding = 0.0;
	double RequestMark = 0.0;              // 1 while it follows a request, fading afterwards.
	double RewardSeen = 0.0;               // The reward and punishment levels on the last step, to see them rise.
	double PunishmentSeen = 0.0;
	bool bSpokeOfNeedLast = false;

	// The egg a mother carries.
	bool bCarryingEgg = false;
	FGenome EggGenome;
	ESex EggSex = ESex::Female;
	double CarrySecondsLeft = 0.0;
	double RestSecondsLeft = 0.0;
	double RestLongestSecondsLeft = 0.0;       // However she fares, her rest ends when this runs out.
};
