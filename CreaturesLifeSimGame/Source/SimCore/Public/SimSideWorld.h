// The side-view world: three levels seen from the side, like a house with its
// front wall taken away. Treetops, ground, and rooms and caves below.
//
// Creatures walk, see and smell on a flat map. So each level is a long strip
// of its own there, side by side with the others, and stairs are strips that
// run between them. The height of a floor says where the picture draws it:
// across is X, up is GetFloorHeight, and Y is only how near the viewer it is.

#pragma once

#include "SimApi.h"
#include "SimWorldKit.h"

#include <cstdint>

namespace SimSideWorld
{
	enum class EPlace : std::uint8_t
	{
		Cradle,     // Below the Green. Warm and safe: where life starts.
		Green,      // Two cottages with beds, and toys.
		Terraces,   // Hills where most of the fruit grows.
		Reedwater,  // Low ground by the water, with a narrow bridge.
		Tangle,     // The dark wood at the far end. Much fruit, and thorns.
		Treetops,   // Walks in the trees with two tree houses.
		Works,      // Below the Terraces. Holds the food machine.
		Caves,      // Lit by their own glow. The back way to the Tangle.
		Den,        // Where the Snaggle sleeps.
		Stairs,
		Count
	};

	struct FSideWorld
	{
		SimWorldKit::FStandardTypes Types;
		int Cradle = SimWorld::NoArea;
		int Green = SimWorld::NoArea;      // The part above the Cradle.
		int HomeCottage = SimWorld::NoArea;
		int Terraces = SimWorld::NoArea;   // The middle one.
		int Works = SimWorld::NoArea;
		int Treetops = SimWorld::NoArea;   // The first deck, over the Green.
		int Caves = SimWorld::NoArea;
		int Tangle = SimWorld::NoArea;     // The far end.
		int Den = SimWorld::NoArea;
	};

	constexpr double TreetopHeight = 6.0;    // Metres above the ground.
	constexpr double BelowHeight = -6.0;
	constexpr double Width = 192.0;          // Of the whole world, from its west end at 0.

	// Builds the side-view world in an empty world.
	SIMCORE_API FSideWorld Build(FWorld& World);

	// Gives it its Snaggle, asleep in the den. Returns its id.
	SIMCORE_API int AddSnaggle(FWorld& World, const FSideWorld& Side);

	// Which place an area of this world belongs to. Count for an area that it does not have.
	SIMCORE_API EPlace PlaceOf(int Area);
	SIMCORE_API const char* NameOf(EPlace Place);
}
