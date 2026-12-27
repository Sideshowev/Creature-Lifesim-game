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

#include "SimBrain.h"
#include "SimChemistry.h"
#include "SimRandom.h"
#include "SimTypes.h"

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

	// 0 for a hatchling, 1 for an adult. Life stages (Step 8) will set this.
	double Maturity = 1.0;
};

struct FCreatureGenes
{
	FChemistryGenes Chemistry;
	FBrainGenes Brain;

	double WakeWhenTirednessBelow = 0.1;
	double WakeWhenPainAbove = 0.5;
	double SleepNeedsTiredness = 0.2;      // Choosing to sleep does nothing when the creature is not tired.
	double RestToSleepSeconds = 30.0;      // A tired creature that rests this long dozes off.
};

class FCreature
{
public:
	// Seed is the world's seed. Stream must be different for every creature.
	FCreature(const FCreatureGenes& InGenes, std::uint64_t Seed, std::uint64_t Stream);

	// Runs one simulation step. Does nothing once the creature is dead.
	void Step(const FCreatureSenses& Senses);

	// What the creature is doing now, and to what kind of object.
	EAction GetAction() const;
	int GetFocusKind() const;              // An EObjectKind, or SimBrain::NoFocus.
	bool DecidedThisStep() const;
	bool IsSleeping() const;
	bool IsDead() const;

	FChemistry& GetChemistry();
	const FChemistry& GetChemistry() const;
	FBrain& GetBrain();
	const FBrain& GetBrain() const;

private:
	FCreatureGenes Genes;
	FChemistry Chemistry;
	FBrain Brain;
	FSimRandom Random;
	bool bSleeping = false;
	bool bDecidedThisStep = false;
	int TiredRestSteps = 0;
};
