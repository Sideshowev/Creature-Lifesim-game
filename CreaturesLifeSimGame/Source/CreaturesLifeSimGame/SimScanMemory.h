#pragma once

#include "CoreMinimal.h"
#include "SimInspect.h"

// The level of every chemical of one wembit at one moment, in the order of EChemical.
struct FChemSample
{
	float Level[SimTypes::ChemicalCount] = {};
};

// What the chem scanner and the brain scanner have read so far. It is not
// saved, and it stays empty until the caretaker has the tool or developer mode is on.
class FScanMemory
{
public:
	static constexpr double SecondsBetweenSamples = 5.0;   // Of the world's time.
	static constexpr int MostSamples = 120;
	static constexpr int MostDecisions = 8;

	void Clear();
	void Update(const FWorld& World, int ChosenId, bool bEverything);

	const TArray<FChemSample>& GetSamples(int CreatureId) const;    // Oldest first.
	const TArray<FDecisionLine>& GetDecisions() const { return Decisions; }   // Of the chosen wembit, oldest first.

private:
	void TakeSamples(const FWorld& World, bool bEverything);
	void WatchDecisions(const FWorld& World, int ChosenId, bool bEverything);

	TMap<int, TArray<FChemSample>> Samples;   // By creature id.
	TArray<FChemSample> NoSamples;
	double NextSampleAt = 0.0;

	TArray<FDecisionLine> Decisions;
	int WatchedId = SimWorld::NoCreature;
};