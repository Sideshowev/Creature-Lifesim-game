// The open valley: the world a new game starts in. Wide meadows, with three
// cottages standing at their edges, a tree house in the south and the Tangle
// at the far end.
//
// The open ground is made of joined meadows of twenty metres by sixteen. A
// creature that follows a smell walks to the middle of an area and looks
// round, so in a much larger one it could smell
// food and never find it. In wider meadows a crowd of sixteen went hungry.

#pragma once

#include "SimApi.h"
#include "SimWorldKit.h"

namespace SimOpenValley
{
	struct FOpenValley
	{
		// The four places with names, for whatever is laid out in either
		// valley. The Cradle and the Works are cottages here.
		SimWorldKit::FTestValley Places;

		int Green = SimWorld::NoArea;         // The meadow between the cottages.
		int SouthMeadow = SimWorld::NoArea;
		int EastMeadow = SimWorld::NoArea;    // South of the Terraces.
		int NorthMeadow = SimWorld::NoArea;   // North of the Terraces.
		int FarMeadow = SimWorld::NoArea;     // South of the Tangle.
		int RestCottage = SimWorld::NoArea;   // Beds and a toy, west of the south meadow.
		int Ramp = SimWorld::NoArea;          // Up from the south meadow to the deck.
		int Deck = SimWorld::NoArea;          // In front of the tree house, with a fruit plant.
		int TreeHouse = SimWorld::NoArea;     // A bed and a toy, up in a tree.
	};

	// Builds the open valley in an empty world. Its fourteen plants feed about
	// sixteen creatures.
	SIMCORE_API FOpenValley Build(FWorld& World);

	// Gives the valley its Snaggle, asleep in a den at the far corner of the Tangle. Returns its id.
	SIMCORE_API int AddSnaggle(FWorld& World, const FOpenValley& Valley);

	// How high the tree house stands, in metres.
	constexpr double TreeHouseHeight = 2.4;

	// Is this area a cottage or a tree house: indoors, and reached through a doorway?
	SIMCORE_API bool IsCottage(const FWorld& World, int Area);

	// What a place is called, with its article, as in "the Green". Works for the old
	// test valley too. "a hall" for an added room, "nowhere" for an area that does not exist.
	SIMCORE_API const char* NameOfPlace(const FWorld& World, int Area);
}
