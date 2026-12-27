#pragma once

#include "SimApi.h"

#include <cstdint>

// Turns real time into whole simulation steps of a fixed length.
class SIMCORE_API FSimClock
{
public:
	// Simulation steps in one second of play time.
	static constexpr std::int32_t StepsPerSecond = 20;

	// Length of one step, in seconds. 0.05.
	static constexpr double StepSeconds = 1.0 / StepsPerSecond;

	// The most steps one call to Advance may return.
	static constexpr std::int32_t MaxStepsPerAdvance = 5;

	// Adds real time and returns how many steps the simulation must run now.
	// The returned steps are already counted in GetStepCount().
	std::int32_t Advance(double RealDeltaSeconds);

	void SetPaused(bool bInPaused);
	bool IsPaused() const;

	// Total steps since the world was created.
	std::int64_t GetStepCount() const;

	// Play time in seconds: GetStepCount() * StepSeconds.
	double GetPlaySeconds() const;

	// How far real time has gone into the next step: 0 up to 1. For drawing
	// smooth movement between steps.
	double GetPartStep() const;

	// Used when a saved world is loaded. Sets the total step count and
	// throws away any stored part-step.
	void RestoreStepCount(std::int64_t InStepCount);

private:
	std::int64_t StepCount = 0;
	double Accumulator = 0.0;
	bool bPaused = false;
};