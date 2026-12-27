#include "SimRandom.h"

namespace
{
	constexpr std::uint64_t PcgMultiplier = 6364136223846793005ULL;
}

FSimRandom::FSimRandom(std::uint64_t Seed, std::uint64_t Stream)
{
	Reseed(Seed, Stream);
}

void FSimRandom::Reseed(std::uint64_t Seed, std::uint64_t Stream)
{
	// The standard PCG32 seeding steps.
	State = 0;
	Increment = (Stream << 1) | 1ULL;
	NextU32();
	State += Seed;
	NextU32();
}

std::uint32_t FSimRandom::NextU32()
{
	const std::uint64_t OldState = State;
	State = OldState * PcgMultiplier + Increment;

	const std::uint32_t XorShifted = static_cast<std::uint32_t>(((OldState >> 18) ^ OldState) >> 27);
	const std::uint32_t Rotation = static_cast<std::uint32_t>(OldState >> 59);
	return (XorShifted >> Rotation) | (XorShifted << ((32u - Rotation) & 31u));
}

double FSimRandom::NextUnit()
{
	// 2^32 possible values, evenly spread over [0, 1).
	return static_cast<double>(NextU32()) / 4294967296.0;
}

std::int32_t FSimRandom::NextInt(std::int32_t Count)
{
	if (Count <= 1)
	{
		return 0;
	}

	// Throw away the few values that would make some results more likely than others.
	const std::uint32_t Bound = static_cast<std::uint32_t>(Count);
	const std::uint32_t Threshold = (0u - Bound) % Bound;
	for (;;)
	{
		const std::uint32_t Value = NextU32();
		if (Value >= Threshold)
		{
			return static_cast<std::int32_t>(Value % Bound);
		}
	}
}

bool FSimRandom::NextChance(double Probability)
{
	// Always draws one number, so the sequence stays in step whatever the chance is.
	const double Roll = NextUnit();
	return Roll < Probability;
}

FSimRandomState FSimRandom::GetState() const
{
	FSimRandomState Result;
	Result.State = State;
	Result.Increment = Increment;
	return Result;
}

void FSimRandom::SetState(const FSimRandomState& InState)
{
	State = InState.State;
	// The increment must be odd for the generator to work.
	Increment = InState.Increment | 1ULL;
}
