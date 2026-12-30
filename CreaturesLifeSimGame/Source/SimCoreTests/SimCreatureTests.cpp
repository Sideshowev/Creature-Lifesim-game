#include "SimTest.h"
#include "TestLife.h"

namespace
{
	using namespace TestLife;

	FLifeResult LiveBesideFruit(bool bInstincts, bool bFruit, int Steps, std::uint64_t Seed)
	{
		FLifeSetup Setup;
		Setup.bStarterInstincts = bInstincts;
		Setup.bFruit = bFruit;
		return TestLife::LiveBesideFruit(Setup, Steps, Seed);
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

SIM_TEST(Creature_PainDoesNotMakeItSleepAndWakeOverAndOver)
{
	// One that was tired and hurt fell asleep and woke at every other step.
	for (int Case = 0; Case < 3; ++Case)
	{
		FCreature Creature(SimGenome::MakeStarter(Case), ESex::Female, 31, static_cast<std::uint64_t>(Case) + 1);
		Creature.GetChemistry().Set(EChemical::Energy, 1.0);
		Creature.GetChemistry().Set(EChemical::Tiredness, 0.6);
		int Changes = 0;
		int WornOut = 0;
		for (int Step = 0; Step < StepsPerHour / 2; ++Step)
		{
			// The pain stays as it is, a little more than it can sleep with.
			Creature.GetChemistry().Set(EChemical::Pain, Creature.GetGenes().WakeWhenPainAbove + 0.05);
			const bool bWas = Creature.IsSleeping();
			const bool bMust = Creature.GetChemistry().MustSleep();
			Creature.Step(FCreatureSenses());
			Changes += bWas != Creature.IsSleeping() ? 1 : 0;
			WornOut += bMust && !bWas ? 1 : 0;
			SIM_CHECK(bWas || !Creature.IsSleeping() || bMust);
		}
		SIM_CHECK(Changes <= 2 * WornOut + 1);
		SIM_CHECK(Changes < 60);

		// Once the pain is gone, it sleeps as it always did.
		Creature.GetChemistry().Set(EChemical::Tiredness, 0.96);
		for (int Step = 0; Step < 200; ++Step)
		{
			Creature.GetChemistry().Set(EChemical::Pain, 0.0);
			Creature.Step(FCreatureSenses());
		}
		SIM_CHECK(Creature.IsSleeping());
		// And a slap in an ordinary sleep still wakes it at once.
		Creature.GetChemistry().Set(EChemical::Tiredness, 0.5);
		Creature.GetChemistry().Set(EChemical::Pain, 0.9);
		Creature.Step(FCreatureSenses());
		SIM_CHECK(!Creature.IsSleeping());
	}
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
