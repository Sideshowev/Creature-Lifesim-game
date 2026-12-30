#pragma once

#include "CoreMinimal.h"

class FWorld;

// What the World settings page says, and the setting of the world that it changes.
namespace SimSettingsPage
{
	constexpr int LimitLine = 0;       // The line that Left and Right change.
	constexpr int SnaggleLine = 1;     // So do they this one: Snaggles in this world, or not.
	constexpr int DeveloperLine = 2;   // And this one. It is the game's, and is not saved with the world.
	constexpr int LimitStep = 10;
	constexpr int HighestLimit = 200;

	TArray<FString> ReadLines(const FWorld& World, bool bDeveloperMode);

	// One step up or down: no limit, 10, 20 and so on to HighestLimit. Living wembits
	// over the limit stay. Eggs wait to hatch until there is room.
	void ChangeLimit(FWorld& World, bool bUp);
	void ChangeSnaggles(FWorld& World, bool bUp);
}
