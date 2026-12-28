#pragma once

#include "CoreMinimal.h"

// The starter genomes the player chooses for the first eggs of a new world.
class FFirstEggs
{
public:
	static constexpr int EggCount = 6;

	// To the next starter or the one before, round and round. An egg that is not there changes nothing.
	void Change(int Egg, bool bNext);

	const int* GetStarters() const { return Starters; }
	TArray<FString> ReadLines() const;   // One for each egg.

private:
	int Starters[EggCount] = { 0, 1, 2, 3, 4, 0 };
};
