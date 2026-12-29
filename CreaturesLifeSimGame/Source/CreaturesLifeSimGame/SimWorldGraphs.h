#pragma once

#include "CoreMinimal.h"

class FWorld;

// One graph of developer mode: a number for each hour of play, the oldest first.
struct FWorldGraph
{
	FString Name;
	TArray<double> Levels;
	double Highest = 0.0;
};

// The world graphs of developer mode: population, births, deaths and their
// causes, and food over time (scope doc, Step 11).
namespace SimWorldGraphs
{
	constexpr int MostHours = 240;     // The newest ones. About three lives long.

	// No graph at all before the first hour is over.
	TArray<FWorldGraph> ReadGraphs(const FWorld& World);
}
