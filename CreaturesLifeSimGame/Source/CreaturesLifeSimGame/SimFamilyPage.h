#pragma once

#include "CoreMinimal.h"

class FWorld;

// What the family log says of one wembit, from the records of all that ever lived.
namespace SimFamilyPage
{
	TArray<FString> ReadLines(const FWorld& World, int CreatureId);
}
