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
