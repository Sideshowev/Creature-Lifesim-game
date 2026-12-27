#include "SimTest.h"
#include "SimCreature.h"

namespace
{
	constexpr int StepsPerHour = 3600 * 20;

	struct FLifeResult
	{
		int Bites = 0;
		int BitesWhileFull = 0;
		int StepsAsleep = 0;
		bool bDead = false;
		double Health = 0.0;
		double Energy = 0.0;
		double EatLink = 0.0;
	};

	// A tiny stand-in for the world. Every 20 seconds a fruit comes within reach
	// for one second. If the creature eats in that second it gets one bite and
	// the fruit is gone. A creature that eats only by chance gets too little to
	// live on; one that eats whenever fruit is there gets plenty.
	// Boredom is held at zero: there is nothing here to play with, and these
	// tests are about hunger and sleep.
	constexpr int FruitEverySteps = 20 * 20;
	constexpr int FruitStaysSteps = 20;
	constexpr double BiteSize = 0.02;

	FLifeResult LiveBesideFruit(bool bInstincts, bool bFruit, int Steps, std::uint64_t Seed)
	{
		FCreature Creature(FCreatureGenes(), Seed, 1);
		if (bInstincts)
		{
			SimBrain::AddStarterInstincts(Creature.GetBrain());
		}

		FCreatureSenses Senses;
		bool bFruitThere = false;

		FLifeResult Result;
		for (int Index = 0; Index < Steps && !Creature.IsDead(); ++Index)
		{
			if (bFruit && Index % FruitEverySteps == 0)
			{
				bFruitThere = true;
			}
			else if (Index % FruitEverySteps == FruitStaysSteps)
			{
				bFruitThere = false;
			}
			// A sleeping creature does not see the fruit.
			Senses.Nearness[static_cast<std::size_t>(EObjectKind::Fruit)] = (bFruitThere && !Creature.IsSleeping()) ? 0.9 : 0.0;

			Creature.GetChemistry().Set(EChemical::Boredom, 0.0);
			// Full means it holds at least the reserve at which hunger is zero.
			const bool bWasFull = Creature.GetChemistry().Get(EChemical::Energy) + Creature.GetChemistry().Get(EChemical::StoredFood)
				>= FChemistryGenes().HungerReserveForNone;
			Creature.Step(Senses);
			if (Creature.IsSleeping())
			{
				++Result.StepsAsleep;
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
		Result.Health = Creature.GetChemistry().Get(EChemical::Health);
		Result.Energy = Creature.GetChemistry().Get(EChemical::Energy);
		Result.EatLink = Creature.GetBrain().GetLink(
			static_cast<int>(EDrive::Hunger), static_cast<int>(EObjectKind::Fruit), EAction::Eat);
		return Result;
	}
}

SIM_TEST(Creature_WithInstinctsFeedsItself)
{
	// Eight hours alone, with nobody teaching it.
	const FLifeResult Life = LiveBesideFruit(true, true, 8 * StepsPerHour, 21);
	SIM_CHECK(Life.bDead == false);
	SIM_CHECK(Life.Health > 0.9);
	SIM_CHECK(Life.Energy > 0.2);
	// Eating by chance alone would give about 290 bites. A creature that eats
	// just what it needs takes a little over 600.
	SIM_CHECK(Life.Bites > 500);
}

SIM_TEST(Creature_BlankBrainLearnsToFeedItself)
{
	// No instincts at all. It has to find out for itself that eating helps.
	const FLifeResult Life = LiveBesideFruit(false, true, 8 * StepsPerHour, 22);
	SIM_CHECK(Life.bDead == false);
	SIM_CHECK(Life.Health > 0.9);
	// Eating by chance alone would give about 290 bites. A creature that eats
	// just what it needs takes a little over 600.
	SIM_CHECK(Life.Bites > 500);
	// What it learned is tied to hunger: the link from "hungry while looking at
	// fruit" to eating has grown from nothing.
	SIM_CHECK(Life.EatLink > 0.005);
}

SIM_TEST(Creature_LeavesFoodAloneWhenFull)
{
	// Eating while full is uncomfortable, so most bites are taken with room to spare.
	const FLifeResult Born = LiveBesideFruit(true, true, 8 * StepsPerHour, 27);
	SIM_CHECK(Born.bDead == false);
	SIM_CHECK(Born.Health > 0.9);
	SIM_CHECK(Born.BitesWhileFull * 3 < Born.Bites);

	const FLifeResult Blank = LiveBesideFruit(false, true, 8 * StepsPerHour, 28);
	SIM_CHECK(Blank.bDead == false);
	SIM_CHECK(Blank.Health > 0.9);
	SIM_CHECK(Blank.BitesWhileFull * 3 < Blank.Bites);
}

SIM_TEST(Creature_StarvesWithoutFood)
{
	const FLifeResult Life = LiveBesideFruit(true, false, 8 * StepsPerHour, 23);
	SIM_CHECK(Life.bDead);
	SIM_CHECK(Life.Bites == 0);
}

SIM_TEST(Creature_SleepsAndWakes)
{
	const FLifeResult Life = LiveBesideFruit(true, true, 4 * StepsPerHour, 24);
	// It slept for part of the time, and not for all of it.
	SIM_CHECK(Life.StepsAsleep > StepsPerHour / 4);
	SIM_CHECK(Life.StepsAsleep < 3 * StepsPerHour);
}

SIM_TEST(Creature_SameSeedSameLife)
{
	const FLifeResult A = LiveBesideFruit(true, true, StepsPerHour, 25);
	const FLifeResult B = LiveBesideFruit(true, true, StepsPerHour, 25);
	SIM_CHECK(A.Bites == B.Bites);
	SIM_CHECK(A.StepsAsleep == B.StepsAsleep);
	SIM_CHECK(A.Energy == B.Energy);
	SIM_CHECK(A.EatLink == B.EatLink);

	const FLifeResult C = LiveBesideFruit(true, true, StepsPerHour, 26);
	SIM_CHECK(A.Bites != C.Bites || A.Energy != C.Energy);
}
