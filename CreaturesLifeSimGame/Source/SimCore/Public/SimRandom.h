// The simulation's only source of chance.
//
// Same seed and same stream give the same numbers on every PC and every run,
// so a test world can be replayed exactly. Simulation code must never use
// rand(), <random> or the clock for chance.
//
// The generator is PCG32 (pcg-random.org): small, fast and well tested.

#pragma once

#include "SimApi.h"

#include <cstdint>

// Everything needed to save a generator and carry on from the same place.
struct FSimRandomState
{
	std::uint64_t State = 0;
	std::uint64_t Increment = 1;
};

struct FSaveFields;

class SIMCORE_API FSimRandom
{
public:
	// Stream picks one of many independent sequences for the same seed. Give
	// each creature its own stream so one creature's luck never depends on
	// how many others exist.
	explicit FSimRandom(std::uint64_t Seed = 0, std::uint64_t Stream = 0);

	void Reseed(std::uint64_t Seed, std::uint64_t Stream = 0);

	// A whole number from 0 to 4,294,967,295.
	std::uint32_t NextU32();

	// A number from 0 up to but not including 1.
	double NextUnit();

	// A whole number from 0 up to but not including Count. Returns 0 if Count is 1 or less.
	std::int32_t NextInt(std::int32_t Count);

	// True with the given chance. 0 or less is never, 1 or more is always.
	bool NextChance(double Probability);

	FSimRandomState GetState() const;
	void SetState(const FSimRandomState& InState);

private:
	friend struct FSaveFields;             // Lists every field for the save file.

	std::uint64_t State = 0;
	std::uint64_t Increment = 1;
};
