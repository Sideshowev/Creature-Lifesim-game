#pragma once

#include "CoreMinimal.h"

class FWorld;

// What the pages of developer mode say. They show what no caretaker's tool does,
// and change nothing (scope doc, Step 11: Two kinds of view).
namespace SimDeveloperPages
{
	constexpr int MostEvents = 200;    // The page is written again each frame, so it does not hold the whole log.

	TArray<FString> ReadAreas(const FWorld& World);     // Two lines for each area.
	TArray<FString> ReadEvents(const FWorld& World);    // The newest first.
}
