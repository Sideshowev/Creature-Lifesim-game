#include "SimFirstEggs.h"
#include "SimGenome.h"

namespace
{
	const TCHAR* WhatItIsLike(int Starter)
	{
		switch (Starter)
		{
			case 1: return TEXT("easily bored, tries things and sees far");
			case 2: return TEXT("big, slow and hungry, and heals fast");
			case 3: return TEXT("calm, and fond of your hand");
			case 4: return TEXT("small and fast, and soon tired");
			default: break;
		}
		return TEXT("the standard wembit");
	}
}

void FFirstEggs::Change(int Egg, bool bNext)
{
	if (Egg < 0 || Egg >= EggCount) { return; }
	const int Total = SimGenome::StarterCount();
	Starters[Egg] = (Starters[Egg] + (bNext ? 1 : Total - 1)) % Total;
}

TArray<FString> FFirstEggs::ReadLines() const
{
	TArray<FString> Lines;
	for (int Egg = 0; Egg < EggCount; ++Egg)
	{
		const TCHAR* Sex = Egg % 2 == 0 ? TEXT("female") : TEXT("male");
		Lines.Add(FString::Printf(TEXT("Egg %d, %s: %s, %s"), Egg + 1, Sex, UTF8_TO_TCHAR(SimGenome::StarterName(Starters[Egg])), WhatItIsLike(Starters[Egg])));
	}
	return Lines;
}
