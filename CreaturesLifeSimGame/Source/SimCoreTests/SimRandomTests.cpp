#include "SimTest.h"
#include "SimRandom.h"

SIM_TEST(Random_MatchesPcgReference)
{
	// The published PCG32 demo values for seed 42, stream 54.
	FSimRandom Random(42, 54);
	SIM_CHECK(Random.NextU32() == 0xa15c02b7u);
	SIM_CHECK(Random.NextU32() == 0x7b47f409u);
	SIM_CHECK(Random.NextU32() == 0xba1d3330u);
	SIM_CHECK(Random.NextU32() == 0x83d2f293u);
	SIM_CHECK(Random.NextU32() == 0xbfa4784bu);
	SIM_CHECK(Random.NextU32() == 0xcbed606eu);
}

SIM_TEST(Random_SameSeedSameNumbers)
{
	FSimRandom A(1234, 7);
	FSimRandom B(1234, 7);
	for (int Index = 0; Index < 1000; ++Index)
	{
		SIM_CHECK(A.NextU32() == B.NextU32());
	}
}

SIM_TEST(Random_DifferentStreamsDiffer)
{
	FSimRandom A(1234, 1);
	FSimRandom B(1234, 2);
	int Same = 0;
	for (int Index = 0; Index < 100; ++Index)
	{
		if (A.NextU32() == B.NextU32())
		{
			++Same;
		}
	}
	SIM_CHECK(Same < 3);
}

SIM_TEST(Random_UnitIsInRange)
{
	FSimRandom Random(99);
	double Sum = 0.0;
	for (int Index = 0; Index < 100000; ++Index)
	{
		const double Value = Random.NextUnit();
		SIM_CHECK(Value >= 0.0);
		SIM_CHECK(Value < 1.0);
		Sum += Value;
	}
	const double Mean = Sum / 100000.0;
	SIM_CHECK(Mean > 0.49);
	SIM_CHECK(Mean < 0.51);
}

SIM_TEST(Random_IntIsInRangeAndEven)
{
	FSimRandom Random(5);
	int Counts[6] = {};
	for (int Index = 0; Index < 60000; ++Index)
	{
		const std::int32_t Value = Random.NextInt(6);
		SIM_CHECK(Value >= 0);
		SIM_CHECK(Value < 6);
		if (Value >= 0 && Value < 6)
		{
			++Counts[Value];
		}
	}
	for (int Face = 0; Face < 6; ++Face)
	{
		SIM_CHECK(Counts[Face] > 9500);
		SIM_CHECK(Counts[Face] < 10500);
	}
}

SIM_TEST(Random_IntEdgeCases)
{
	FSimRandom Random(5);
	SIM_CHECK(Random.NextInt(1) == 0);
	SIM_CHECK(Random.NextInt(0) == 0);
	SIM_CHECK(Random.NextInt(-3) == 0);
}

SIM_TEST(Random_Chance)
{
	FSimRandom Random(11);
	int Hits = 0;
	for (int Index = 0; Index < 100000; ++Index)
	{
		SIM_CHECK(Random.NextChance(0.0) == false);
		SIM_CHECK(Random.NextChance(1.0) == true);
		if (Random.NextChance(0.25))
		{
			++Hits;
		}
	}
	SIM_CHECK(Hits > 24000);
	SIM_CHECK(Hits < 26000);
}

SIM_TEST(Random_SaveAndRestore)
{
	FSimRandom Random(77, 3);
	for (int Index = 0; Index < 10; ++Index)
	{
		Random.NextU32();
	}
	const FSimRandomState Saved = Random.GetState();
	const std::uint32_t Expected1 = Random.NextU32();
	const std::uint32_t Expected2 = Random.NextU32();

	FSimRandom Restored;
	Restored.SetState(Saved);
	SIM_CHECK(Restored.NextU32() == Expected1);
	SIM_CHECK(Restored.NextU32() == Expected2);
}
