// A tiny stand-in for the world, shared by the tests that let a creature live.
//
// Every 20 seconds (or as the setup says) a fruit comes within reach for one second. If the creature
// eats in that second it gets one bite and the fruit is gone. A creature that
// eats only by chance gets too little to live on; one that eats whenever fruit
// is there gets plenty.
// Boredom is held at zero: there is nothing here to play with, and these
// tests are about hunger and sleep.

#pragma once

#include "SimCreature.h"

#include <cstddef>
#include <cstdint>

namespace TestLife
{
	constexpr int StepsPerHour = 3600 * 20;
	constexpr int FruitEverySteps = 20 * 20;
	constexpr int FruitStaysSteps = 20;
	constexpr double BiteSize = 0.02;

	struct FLifeSetup
	{
		FCreatureGenes Genes;             // Any instincts in here are wired in by the creature itself.
		bool bStarterInstincts = false;   // Also wire in SimBrain::AddStarterInstincts.
		bool bFruit = true;
		int FruitGapSteps = FruitEverySteps;   // Steps from one fruit to the next. A smaller number is a richer world.
		double Maturity = 1.0;            // 0 for a hatchling, 1 for an adult. Only without a genome.

		// A creature that grows: built from this genome, and already this old
		// when the test starts (the age chemical, 0 to 1).
		bool bFromGenome = false;
		FGenome Genome;
		ESex Sex = ESex::Female;
		double StartAge = 0.0;
	};

	struct FLifeResult
	{
		int Bites = 0;
		int BitesWhileFull = 0;
		int StepsAsleep = 0;
		bool bDead = false;
		double Health = 0.0;
		double Energy = 0.0;
		double LowestEnergy = 1.0;
		double EatLink = 0.0;
		int StepsLived = 0;
		double Age = 0.0;
		ELifeStage Stage = ELifeStage::Adult;
	};

	inline FLifeResult LiveBesideFruit(const FLifeSetup& Setup, int Steps, std::uint64_t Seed)
	{
		FCreature Creature = Setup.bFromGenome
			? FCreature(Setup.Genome, Setup.Sex, Seed, 1)
			: FCreature(Setup.Genes, Seed, 1);
		if (Setup.StartAge > 0.0)
		{
			Creature.GetChemistry().Set(EChemical::Age, Setup.StartAge);
		}
		if (Setup.bStarterInstincts)
		{
			SimBrain::AddStarterInstincts(Creature.GetBrain());
		}

		FCreatureSenses Senses;
		Senses.Maturity = Setup.Maturity;
		bool bFruitThere = false;

		FLifeResult Result;
		for (int Index = 0; Index < Steps && !Creature.IsDead(); ++Index)
		{
			if (Setup.bFruit && Index % Setup.FruitGapSteps == 0)
			{
				bFruitThere = true;
			}
			else if (Index % Setup.FruitGapSteps == FruitStaysSteps)
			{
				bFruitThere = false;
			}
			// A sleeping creature does not see the fruit.
			Senses.Nearness[static_cast<std::size_t>(EObjectKind::Fruit)] = (bFruitThere && !Creature.IsSleeping()) ? 0.9 : 0.0;

			Creature.GetChemistry().Set(EChemical::Boredom, 0.0);
			// Full means it holds at least the reserve at which hunger is zero.
			const bool bWasFull = Creature.GetChemistry().Get(EChemical::Energy) + Creature.GetChemistry().Get(EChemical::StoredFood)
				>= Creature.GetGenes().Chemistry.HungerReserveForNone;
			Creature.Step(Senses);
			++Result.StepsLived;
			if (Creature.IsSleeping())
			{
				++Result.StepsAsleep;
			}
			const double Energy = Creature.GetChemistry().Get(EChemical::Energy);
			if (Energy < Result.LowestEnergy)
			{
				Result.LowestEnergy = Energy;
			}
			const bool bAteFruit = bFruitThere && Creature.DecidedThisStep()
				&& Creature.GetAction() == EAction::Eat
				&& Creature.GetFocusKind() == static_cast<int>(EObjectKind::Fruit);
			if (bAteFruit)
			{
				Creature.GetChemistry().Add(EChemical::StoredFood, BiteSize);
				++Result.Bites;
				if (bWasFull)
				{
					++Result.BitesWhileFull;
				}
				bFruitThere = false;
			}
		}

		Result.bDead = Creature.IsDead();
		Result.Age = Creature.GetChemistry().Get(EChemical::Age);
		Result.Stage = Creature.GetStage();
		Result.Health = Creature.GetChemistry().Get(EChemical::Health);
		Result.Energy = Creature.GetChemistry().Get(EChemical::Energy);
		Result.EatLink = Creature.GetBrain().GetLink(
			static_cast<int>(EDrive::Hunger), static_cast<int>(EObjectKind::Fruit), EAction::Eat);
		return Result;
	}
}
