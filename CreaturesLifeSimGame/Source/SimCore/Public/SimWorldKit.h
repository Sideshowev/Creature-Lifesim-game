// Ready-made parts for a world: the standard kinds of object, and a small
// valley to test with.
//
// The valley is the Hollow in miniature, four areas with the names from the
// lore: the Cradle (nursery), the Terraces (garden), the Works (workshop) and
// the Tangle (the wilder edge). It is a stand-in until the real layout is
// drawn, and every number in it is a starting value for tuning.

#pragma once

#include "SimWorld.h"

namespace SimWorldKit
{
	struct FStandardTypes
	{
		int Fruit = SimWorld::NoType;
		int FruitPlant = SimWorld::NoType;
		int Food = SimWorld::NoType;
		int FoodMachine = SimWorld::NoType;
		int Toy = SimWorld::NoType;
		int Bed = SimWorld::NoType;
		int Hazard = SimWorld::NoType;
		int Egg = SimWorld::NoType;
	};

	// Adds the standard object types to a world and says which is which.
	FStandardTypes AddStandardTypes(FWorld& World);

	struct FTestValley
	{
		FStandardTypes Types;
		int Cradle = SimWorld::NoArea;     // Safe, with a bed, a toy and a fruit plant close by.
		int Terraces = SimWorld::NoArea;   // Open ground east of the Cradle. Grows most of the fruit.
		int Works = SimWorld::NoArea;      // Indoors, through a doorway north of the Cradle. Holds the food machine.
		int Tangle = SimWorld::NoArea;     // East of the Terraces. Has the one hazard.
	};

	// Builds the test valley in an empty world. Its nine plants feed about
	// ten creatures.
	FTestValley BuildTestValley(FWorld& World);

	// Makes the test valley richer: this many more fruit plants, spread over
	// the Terraces and the Tangle, and a bed for every six. Each plant feeds
	// about one more creature. With eighteen more, the valley feeds about
	// thirty, the number the design aims to run.
	void PlantMore(FWorld& World, const FTestValley& Valley, int Plants);
}
