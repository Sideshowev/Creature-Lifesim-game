// A creature's genome (scope doc, Step 6: Genome and instincts).
//
// A genome is a list of genes, and a creature is built from nothing else.
// Each gene is one small instruction: set one number, or wire in one lesson
// the creature is born knowing. A gene can also say which sex it applies to
// and which stage of life switches it on. A later gene for the same number
// overrides an earlier one, so "walks slower when old" is simply a second
// walking-speed gene that switches on in old age.
//
// Every number has an allowed range, so no genome can build a creature the
// game cannot run, and none is born crippled or short-lived. Mutation is
// gentle: a child differs a little from its parents and no more.
//
// What a creature learns in its life is never in its genome.

#pragma once

#include "SimApi.h"
#include "SimCreatureGenes.h"
#include "SimNumberGenes.h"
#include "SimRandom.h"
#include "SimTypes.h"

#include <array>
#include <cstdint>

// The kinds of gene in the scope doc.
enum class EGeneKind : std::uint8_t
{
	Brain,       // The size of each brain part and how its links learn
	Chemistry,   // How fast each chemical fades and what it turns into
	Reactions,   // What an event does to the creature's chemistry
	Senses,      // How far and how well each sense works
	Body,        // Size, walking speed and energy use
	LifeStages,  // When each stage of life starts
	Looks,       // Colours, markings and proportions
	Instinct     // One lesson the creature is born knowing
};

// What one gene is.
enum class EGeneType : std::uint8_t
{
	Number,      // Sets one number. Which number is in Id.
	Instinct,    // When it feels Drive and attends to Kind, doing Action is good or bad.
	Attention    // When it feels Drive, Kind draws its eye.
};

// Which sex a gene applies to.
enum class EGeneSex : std::uint8_t
{
	Both,
	FemaleOnly,
	MaleOnly
};

struct FGene
{
	EGeneType Type = EGeneType::Number;
	EGeneSex Sex = EGeneSex::Both;
	ELifeStage SwitchOn = ELifeStage::Baby;   // The gene does nothing before this stage.

	// Number genes: which number (an ENumberGene). Unused otherwise.
	std::uint16_t Id = 0;

	// Instinct and attention genes. Drive is an EDrive or SimBrain::NoDrive,
	// Kind is an EObjectKind or SimBrain::AnyKind.
	std::int8_t Drive = -1;
	std::int8_t Kind = -1;
	EAction Action = EAction::Rest;
	bool bGood = true;

	// The number, or the strength of the instinct (0 to 1).
	double Value = 0.0;

	// How easily it mutates. 1 is normal, 0 is never.
	double Mutability = 1.0;
};

namespace SimGenome
{
	constexpr int MaxGenes = 256;

	// Instinct strengths stay inside this range, so breeding can make an
	// instinct fainter or firmer but never remove it or make it unbreakable.
	constexpr double MinInstinctStrength = 0.25;
	constexpr double MaxInstinctStrength = 0.75;
}

struct SIMCORE_API FGenome
{
	std::array<FGene, SimGenome::MaxGenes> Genes{};
	int Count = 0;

	// Adds a gene at the end. Returns false when the genome is full.
	bool Add(const FGene& Gene);
};

// Every number a gene can set, with its allowed range, is listed in SimNumberGenes.h.
struct FNumberGeneInfo
{
	const char* Name = "";
	EGeneKind Kind = EGeneKind::Chemistry;
	double Min = 0.0;
	double Max = 0.0;
	double Default = 0.0;      // The value in a default FCreatureGenes.
	bool bWholeNumber = false; // Rounded to a whole number when the creature is built.
};

// How a child's genome is made from its parents'.
struct FMutationRules
{
	// Runs of genes are taken from one parent and then the other. This is the
	// chance, at each gene, that the run switches to the other parent.
	double SwitchParentChance = 0.08;

	// Each gene's chance to mutate in a child.
	double MutateChance = 0.05;

	// The most one mutation moves a number, as a share of its allowed range.
	double MutateStepShare = 0.05;
};

namespace SimGenome
{
	// The numbers genes can set.
	constexpr int NumberGeneCount = static_cast<int>(ENumberGene::Count);
	SIMCORE_API const FNumberGeneInfo& InfoOf(ENumberGene Number);  // A blank info for a number that does not exist.

	SIMCORE_API FGene MakeNumberGene(ENumberGene Number, double Value, ELifeStage SwitchOn = ELifeStage::Baby, EGeneSex Sex = EGeneSex::Both);
	SIMCORE_API FGene MakeInstinctGene(int Drive, int Kind, EAction Action, bool bGood, double Strength, ELifeStage SwitchOn = ELifeStage::Baby);
	SIMCORE_API FGene MakeAttentionGene(EDrive Drive, EObjectKind Kind, double Strength, ELifeStage SwitchOn = ELifeStage::Baby);

	// The starter genomes a new world offers (scope doc: several, so the first
	// generation already varies). All have the same genes in the same order
	// and differ only in their values, so any two can breed.
	SIMCORE_API int StarterCount();
	SIMCORE_API const char* StarterName(int Starter);
	SIMCORE_API FGenome MakeStarter(int Starter);   // Starter 0 if the number is out of range.

	// Builds the creature's numbers for its sex at one stage of its life.
	// A number with no gene keeps its default. Every value is brought inside
	// its allowed range first, so a damaged genome still builds a healthy creature.
	SIMCORE_API FCreatureGenes Express(const FGenome& Genome, ESex Sex, ELifeStage Stage);

	// Only the lessons that switch on exactly at this stage. Used when a
	// creature grows into a new stage: the lessons it already has stay as it
	// has since reshaped them.
	SIMCORE_API FInstinctSet InstinctsSwitchingOnAt(const FGenome& Genome, ESex Sex, ELifeStage Stage);

	// One number out of a built creature's genes. For tests and the inspection tools.
	SIMCORE_API double NumberOf(const FCreatureGenes& Genes, ENumberGene Number);

	// One number as the genome sets it for this sex and stage. Returns the
	// default if no gene sets it.
	SIMCORE_API double ReadNumber(const FGenome& Genome, ENumberGene Number, ESex Sex, ELifeStage Stage);

	// A child's genome: runs of genes from the mother and then the father,
	// each gene with a small chance of a small nudge. Random numbers come only
	// from Random. If the parents' genomes differ in length, the child is as
	// long as the longer one.
	SIMCORE_API FGenome MakeChild(const FGenome& Mother, const FGenome& Father, FSimRandom& Random, const FMutationRules& Rules = FMutationRules());

	// Brings every value inside its allowed range. Returns how many it changed.
	SIMCORE_API int Repair(FGenome& Genome);

	SIMCORE_API bool AreSame(const FGenome& A, const FGenome& B);
}
