#pragma once

#include "CoreMinimal.h"

class FWorld;

// What the World settings page says, and the one setting it changes.
namespace SimSettingsPage
{
	constexpr int LimitLine = 0;       // The line that Left and Right change.
	constexpr int LimitStep = 10;
	constexpr int HighestLimit = 200;

	TArray<FString> ReadLines(const FWorld& World);

	// One step up or down: no limit, 10, 20 and so on to HighestLimit. Living wembits
	// over the limit stay. Eggs wait to hatch until there is room.
	void ChangeLimit(FWorld& World, bool bUp);
}
