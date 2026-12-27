// The watch page: one HTML file with the nine views of the scope doc's
// Step 11 in it, made by SimCheck --watch. It opens in any browser, on its
// own and without a network. The Unreal screens will draw the same readings.

#pragma once

#include "SimWorld.h"

#include <cstdint>
#include <string>

class FWatchPage
{
public:
	// Call once, before the first step. Hours is how long the run will be:
	// a long one is sampled less often, so that the page stays small.
	FWatchPage(const FWorld& World, int InCreatureId, double Hours);

	// Call after every step, whether or not the creature still lives.
	void Tick(const FWorld& World);

	// Call while the creature's body is in the world: when it dies, or at
	// the end of the run. Its brain, words and genes are read then.
	void ReadMind(const FWorld& World);

	// Returns false if the file cannot be written.
	bool Finish(const FWorld& World, const std::string& Path);

private:
	void Sample(const FWorld& World);

	int CreatureId = -1;
	std::int64_t StartStep = 0;
	int SampleEverySteps = 20;
	std::int64_t LastSerial = 0;
	int LastAction = -1;
	int LastFocus = -2;
	bool bWasAsleep = false;
	bool bMindRead = false;

	// Parts of the page's data, each written out as JSON.
	std::string About;
	std::string Areas;
	std::string Links;
	std::string Fixed;       // Things that never move: plants, beds, machines.
	std::string Frames;      // Who and what is where, over time.
	std::string Body;        // The followed creature's chemicals, with each frame.
	std::string Decisions;
	std::string Events;
	std::string Brain;
	std::string Words;
	std::string Genes;
};
