#include "SimTest.h"
#include "SimClock.h"

#include <cmath>

SIM_TEST(Clock_StartsAtZero)
{
	FSimClock Clock;
	SIM_CHECK(Clock.GetStepCount() == 0);
	SIM_CHECK(Clock.IsPaused() == false);
	SIM_CHECK(Clock.GetPlaySeconds() == 0.0);
}

SIM_TEST(Clock_OneStep)
{
	FSimClock Clock;
	SIM_CHECK(Clock.Advance(0.05) == 1);
	SIM_CHECK(Clock.GetStepCount() == 1);
}

SIM_TEST(Clock_KeepsPartSteps)
{
	FSimClock Clock;
	SIM_CHECK(Clock.Advance(0.03) == 0);
	SIM_CHECK(Clock.Advance(0.03) == 1);
	SIM_CHECK(Clock.Advance(0.045) == 1);
	SIM_CHECK(Clock.GetStepCount() == 2);
}

SIM_TEST(Clock_SeveralSteps)
{
	FSimClock Clock;
	SIM_CHECK(Clock.Advance(0.125) == 2);
	SIM_CHECK(Clock.Advance(0.03) == 1);
	SIM_CHECK(Clock.GetStepCount() == 3);
}

SIM_TEST(Clock_CapsSteps)
{
	FSimClock Clock;
	SIM_CHECK(Clock.Advance(10.0) == 5);
	SIM_CHECK(Clock.Advance(0.03) == 0);
	SIM_CHECK(Clock.GetStepCount() == 5);
}

SIM_TEST(Clock_ZeroAndNegative)
{
	FSimClock Clock;
	SIM_CHECK(Clock.Advance(0.0) == 0);
	SIM_CHECK(Clock.Advance(-1.0) == 0);
	SIM_CHECK(Clock.GetStepCount() == 0);
}

SIM_TEST(Clock_NaN)
{
	FSimClock Clock;
	SIM_CHECK(Clock.Advance(std::nan("")) == 0);
	SIM_CHECK(Clock.Advance(0.05) == 1);
}

SIM_TEST(Clock_Paused)
{
	FSimClock Clock;
	Clock.SetPaused(true);
	SIM_CHECK(Clock.IsPaused());
	SIM_CHECK(Clock.Advance(1.0) == 0);
	Clock.SetPaused(false);
	SIM_CHECK(Clock.Advance(0.03) == 0);
	SIM_CHECK(Clock.GetStepCount() == 0);
}

SIM_TEST(Clock_Restore)
{
	FSimClock Clock;
	Clock.Advance(0.03);
	Clock.RestoreStepCount(72000);
	SIM_CHECK(Clock.GetStepCount() == 72000);
	SIM_CHECK(Clock.GetPlaySeconds() == 3600.0);
	SIM_CHECK(Clock.Advance(0.03) == 0);
}

SIM_TEST(Clock_RestoreNegative)
{
	FSimClock Clock;
	Clock.RestoreStepCount(-5);
	SIM_CHECK(Clock.GetStepCount() == 0);
}
