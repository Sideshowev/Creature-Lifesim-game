#pragma once

#include "CoreMinimal.h"

class FWorld;

// The genome view of developer mode: every gene of one wembit, beside the same
// gene in its parents (scope doc, Step 11).
namespace SimGenePage
{
	TArray<FString> ReadLines(const FWorld& World, int CreatureId);
}
