// Ready-made parts for a world: the standard kinds of object, and a small
// valley to test with.
//
// The valley is the Hollow in miniature, four areas with the names from the
// lore: the Cradle (nursery), the Terraces (garden), the Works (workshop) and
// the Tangle (the wilder edge). It is a stand-in until the real layout is
// drawn, and every number in it is a starting value for tuning.

#pragma once

#include "SimApi.h"
#include "SimWorld.h"

#include <array>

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
	SIMCORE_API FStandardTypes AddStandardTypes(FWorld& World);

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
	SIMCORE_API FTestValley BuildTestValley(FWorld& World);

	// Makes the test valley richer: this many more fruit plants, spread over
	// the Terraces and the Tangle, and a bed for every six. Each plant feeds
	// about one more creature. With eighteen more, the valley feeds about
	// thirty, the number the design aims to run.
	SIMCORE_API void PlantMore(FWorld& World, const FTestValley& Valley, int Plants);

	// The caretaker's tools as things in the world (scope doc, Step 10).
	struct FToolTypes
	{
		// A thing for each tool. Tool[0], for no tool, is NoType.
		std::array<int, SimWorld::ToolCount> Tool{};

		// A case with a stiff lever. With the caretaker's hand at the case,
		// a creature that pushes the lever four times in a row makes it give
		// up the brain scanner, once. Neither can open it alone.
		int Case = SimWorld::NoType;

		// An old gate. It opens the same way the case does, for good.
		int Gate = SimWorld::NoType;
	};

	SIMCORE_API FToolTypes AddToolTypes(FWorld& World);

	struct FPlacedTools
	{
		// The object that is each tool, or NoObject for one that is not lying about.
		std::array<int, SimWorld::ToolCount> Object{};
		int CaseId = SimWorld::NoObject;
	};

	// Lays the tools out in the test valley, the plainest nearest the
	// nursery: the health and drive scanners in the Cradle, the word log and
	// the family log on the Terraces, the beacon in the Works, the chem
	// scanner in the Tangle, and the brain scanner inside its case at the far
	// end of the Tangle.
	SIMCORE_API FPlacedTools PlaceTools(FWorld& World, const FTestValley& Valley, const FToolTypes& Types);

	struct FHall
	{
		int Area = SimWorld::NoArea;
		int Link = -1;
		int GateId = SimWorld::NoObject;   // The face of the gate on the valley's side.
	};

	// Adds a sealed hall to the test valley, behind an old gate in the north
	// wall of the Terraces. It is dim and empty: what lies in it is for
	// whoever adds it to choose.
	SIMCORE_API FHall AddHall(FWorld& World, const FTestValley& Valley, const FToolTypes& Types);
}
