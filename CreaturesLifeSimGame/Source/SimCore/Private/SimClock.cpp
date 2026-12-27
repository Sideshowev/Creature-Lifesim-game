#include "SimClock.h"

std::int32_t FSimClock::Advance(double RealDeltaSeconds)
{
	// Step 1: If the clock is paused, return 0. Do not change `Accumulator` or `StepCount`.
	if (bPaused)
	{
		return 0;
	}

	// Step 2: If `RealDeltaSeconds` is not greater than 0, return 0 and change nothing.
	if (!(RealDeltaSeconds > 0.0))
	{
		return 0;
	}

	// Step 3: Add `RealDeltaSeconds` to `Accumulator`.
	Accumulator += RealDeltaSeconds;

	// Step 4 & 5: Calculate steps and cap if necessary
	std::int32_t Steps = 0;
	while (Accumulator >= StepSeconds && Steps < MaxStepsPerAdvance)
	{
		Accumulator -= StepSeconds;
		Steps++;
	}

	// Step 5: If `Steps == MaxStepsPerAdvance`, set `Accumulator` to 0.
	if (Steps == MaxStepsPerAdvance)
	{
		Accumulator = 0;
	}

	// Step 6: Add `Steps` to `StepCount`. Return `Steps`.
	StepCount += Steps;
	return Steps;
}

void FSimClock::SetPaused(bool bInPaused)
{
	bPaused = bInPaused;
}

bool FSimClock::IsPaused() const
{
	return bPaused;
}

std::int64_t FSimClock::GetStepCount() const
{
	return StepCount;
}

double FSimClock::GetPlaySeconds() const
{
	return static_cast<double>(StepCount) * StepSeconds;
}

double FSimClock::GetPartStep() const
{
	const double Part = Accumulator / StepSeconds;
	return Part < 1.0 ? Part : 1.0;
}

void FSimClock::RestoreStepCount(std::int64_t InStepCount)
{
	if (InStepCount < 0)
	{
		InStepCount = 0;
	}
	StepCount = InStepCount;
	Accumulator = 0;
}