#include "SimWorldKit.h"

SimWorldKit::FStandardTypes SimWorldKit::AddStandardTypes(FWorld& World)
{
	FStandardTypes Result;

	// Fruit: five bites, and it rots in an hour, a whole day, if nobody eats it.
	FObjectType Fruit;
	Fruit.Kind = EObjectKind::Fruit;
	Fruit.Radius = 0.1;
	Fruit.bLoose = true;
	Fruit.Bites = 5;
	Fruit.FoodPerBite = 0.06;
	Fruit.RotSeconds = 3600.0;
	Result.Fruit = World.AddObjectType(Fruit);

	// A plant bears a fruit every three minutes of full light and warmth, and holds up to four.
	FObjectType Plant;
	Plant.Kind = EObjectKind::Plant;
	Plant.Radius = 0.5;
	Plant.BearsType = Result.Fruit;
	Plant.BearSeconds = 180.0;
	Plant.MaxFruit = 4;
	Plant.DropRadius = 1.5;
	Result.FruitPlant = World.AddObjectType(Plant);

	// Made food: the same size as a fruit, and it keeps for two hours.
	FObjectType Food;
	Food.Kind = EObjectKind::Food;
	Food.Radius = 0.1;
	Food.bLoose = true;
	Food.Bites = 5;
	Food.FoodPerBite = 0.06;
	Food.RotSeconds = 7200.0;
	Result.Food = World.AddObjectType(Food);

	// A machine gives one food when a creature pushes it, then needs five minutes.
	FObjectType Machine;
	Machine.Kind = EObjectKind::Machine;
	Machine.Radius = 0.5;
	Machine.DispensesType = Result.Food;
	Machine.RefillSeconds = 300.0;
	Result.FoodMachine = World.AddObjectType(Machine);

	FObjectType Toy;
	Toy.Kind = EObjectKind::Toy;
	Toy.Radius = 0.2;
	Toy.bLoose = true;
	Toy.PlayValue = 1.0;
	Result.Toy = World.AddObjectType(Toy);

	FObjectType Bed;
	Bed.Kind = EObjectKind::Bed;
	Bed.Radius = 0.8;
	Result.Bed = World.AddObjectType(Bed);

	// An egg is loose, so it can be carried somewhere safe. It does nothing else.
	FObjectType Egg;
	Egg.Kind = EObjectKind::Egg;
	Egg.Radius = 0.15;
	Egg.bLoose = true;
	Result.Egg = World.AddObjectType(Egg);

	// A hazard hurts and teaches. It does not kill at a touch: a creature
	// would have to stay on it for most of an hour.
	FObjectType Hazard;
	Hazard.Kind = EObjectKind::Hazard;
	Hazard.Radius = 0.5;
	Hazard.TouchPainPerSecond = 0.3;
	Hazard.TouchHealthPerSecond = 1.0 / 3000.0;
	Hazard.DangerRange = 2.5;
	Result.Hazard = World.AddObjectType(Hazard);

	return Result;
}

SimWorldKit::FTestValley SimWorldKit::BuildTestValley(FWorld& World)
{
	FTestValley Valley;
	Valley.Types = AddStandardTypes(World);
	const FStandardTypes& Types = Valley.Types;

	// The Cradle: sheltered, with a little light of its own.
	FAreaSetup Cradle;
	Cradle.Centre = FVec2{0.0, 0.0};
	Cradle.HalfSize = FVec2{6.0, 6.0};
	Cradle.Openness = 0.7;
	Cradle.Warmth = 0.8;
	Cradle.Lamp = 0.2;
	Valley.Cradle = World.AddArea(Cradle);

	// The Terraces: open sky, warm, east of the Cradle.
	FAreaSetup Terraces;
	Terraces.Centre = FVec2{16.0, 0.0};
	Terraces.HalfSize = FVec2{10.0, 8.0};
	Terraces.Openness = 1.0;
	Terraces.Warmth = 0.8;
	Valley.Terraces = World.AddArea(Terraces);

	// The Works: indoors, north of the Cradle, lit by its own lamps.
	FAreaSetup Works;
	Works.Centre = FVec2{0.0, 12.0};
	Works.HalfSize = FVec2{6.0, 6.0};
	Works.Openness = 0.1;
	Works.Warmth = 0.6;
	Works.Lamp = 0.4;
	Valley.Works = World.AddArea(Works);

	// The Tangle: the wilder edge, east of the Terraces.
	FAreaSetup Tangle;
	Tangle.Centre = FVec2{36.0, 0.0};
	Tangle.HalfSize = FVec2{10.0, 8.0};
	Tangle.Openness = 0.9;
	Tangle.Warmth = 0.6;
	Valley.Tangle = World.AddArea(Tangle);

	// Open ground from the Cradle to the Terraces and on to the Tangle. A doorway into the Works.
	World.LinkAreas(Valley.Cradle, Valley.Terraces, FVec2{6.0, 0.0}, 5.0, false);
	World.LinkAreas(Valley.Terraces, Valley.Tangle, FVec2{26.0, 0.0}, 6.0, false);
	World.LinkAreas(Valley.Cradle, Valley.Works, FVec2{0.0, 6.0}, 1.0, true);

	// The Cradle has food, a bed and a toy close by.
	World.AddObject(Types.Bed, Valley.Cradle, FVec2{-4.0, -4.0});
	World.AddObject(Types.Toy, Valley.Cradle, FVec2{3.0, -3.0});
	World.AddObject(Types.FruitPlant, Valley.Cradle, FVec2{3.0, 3.5});
	World.AddObject(Types.Fruit, Valley.Cradle, FVec2{2.0, 2.5});
	World.AddObject(Types.Fruit, Valley.Cradle, FVec2{4.0, 2.5});

	// The Terraces grow most of the fruit.
	const FVec2 Plants[6] = {
		FVec2{10.0, -5.0}, FVec2{10.0, 5.0}, FVec2{16.0, -5.0},
		FVec2{16.0, 5.0}, FVec2{22.0, -5.0}, FVec2{22.0, 5.0}};
	for (const FVec2& Where : Plants)
	{
		World.AddObject(Types.FruitPlant, Valley.Terraces, Where);
	}
	World.AddObject(Types.Bed, Valley.Terraces, FVec2{16.0, 0.0});

	// The Works holds the machine, with a bed and a toy.
	World.AddObject(Types.FoodMachine, Valley.Works, FVec2{0.0, 16.0});
	World.AddObject(Types.Bed, Valley.Works, FVec2{-4.0, 14.0});
	World.AddObject(Types.Toy, Valley.Works, FVec2{3.0, 10.0});

	// The Tangle has the hazard, set well away from the way in, and a little fruit.
	World.AddObject(Types.Hazard, Valley.Tangle, FVec2{41.0, 4.0});
	World.AddObject(Types.FruitPlant, Valley.Tangle, FVec2{32.0, -5.0});
	World.AddObject(Types.FruitPlant, Valley.Tangle, FVec2{40.0, -5.0});
	World.AddObject(Types.Toy, Valley.Tangle, FVec2{34.0, 3.0});

	return Valley;
}

void SimWorldKit::PlantMore(FWorld& World, const FTestValley& Valley, int Plants)
{
	for (int Plant = 0; Plant < Plants; ++Plant)
	{
		// Two in three go to the Terraces, at places that do not line up.
		const int Area = Plant % 3 == 0 ? Valley.Tangle : Valley.Terraces;
		const FVec2 Centre = World.GetArea(Area).Setup.Centre;
		const FVec2 Half = World.GetArea(Area).Setup.HalfSize;
		const double AcrossShare = static_cast<double>(Plant * 37 % 17) / 17.0;
		const double UpShare = static_cast<double>(Plant * 53 % 13) / 13.0;
		World.AddObject(Valley.Types.FruitPlant, Area, FVec2{
			Centre.X - Half.X + 1.0 + AcrossShare * (2.0 * Half.X - 2.0),
			Centre.Y - Half.Y + 1.0 + UpShare * (2.0 * Half.Y - 2.0)});
		if (Plant % 6 == 0)
		{
			World.AddObject(Valley.Types.Bed, Area, FVec2{Centre.X + static_cast<double>(Plant % 5) - 2.0, Centre.Y + static_cast<double>(Plant % 3) - 1.0});
		}
	}
}

SimWorldKit::FToolTypes SimWorldKit::AddToolTypes(FWorld& World)
{
	FToolTypes Result;
	Result.Tool.fill(SimWorld::NoType);
	for (int Tool = 1; Tool < SimWorld::ToolCount; ++Tool)
	{
		// Not loose: the hand can take a tool, and a creature cannot move one.
		FObjectType Type;
		Type.Kind = EObjectKind::Gadget;
		Type.Radius = 0.15;
		Type.Tool = static_cast<ETool>(Tool);
		Result.Tool[static_cast<std::size_t>(Tool)] = World.AddObjectType(Type);
	}

	// The case opens only with the caretaker's hand at it and a creature
	// working its lever, which is stiff: four pushes in a row. A creature is
	// born knowing nothing about levers, so getting one to do that takes
	// teaching.
	FObjectType Case;
	Case.Kind = EObjectKind::Switch;
	Case.Radius = 0.4;
	Case.DispensesType = Result.Tool[static_cast<std::size_t>(ETool::BrainScanner)];
	Case.GivesAtMost = 1;
	Case.PushesNeeded = 4;
	Case.bNeedsHand = true;
	Result.Case = World.AddObjectType(Case);

	FObjectType Gate;
	Gate.Kind = EObjectKind::Door;
	Gate.Radius = 0.5;
	Gate.bGate = true;
	Gate.PushesNeeded = 4;
	Gate.bNeedsHand = true;
	Result.Gate = World.AddObjectType(Gate);
	return Result;
}

SimWorldKit::FHall SimWorldKit::AddHall(FWorld& World, const FTestValley& Valley, const FToolTypes& Types)
{
	const FAreaSetup Terraces = World.GetArea(Valley.Terraces).Setup;
	const double Border = Terraces.Centre.Y + Terraces.HalfSize.Y;

	FAreaSetup Setup;
	Setup.HalfSize = FVec2{5.0, 5.0};
	Setup.Centre = FVec2{Terraces.Centre.X + 2.0, Border + Setup.HalfSize.Y};
	Setup.Openness = 0.0;
	Setup.Warmth = 0.5;
	Setup.Lamp = 0.3;
	Setup.bSealed = true;

	FHall Hall;
	Hall.Area = World.AddArea(Setup);
	Hall.Link = World.LinkAreas(Valley.Terraces, Hall.Area, FVec2{Setup.Centre.X, Border}, 1.0, true);
	Hall.GateId = World.AddGate(Types.Gate, Hall.Link);
	return Hall;
}

SimWorldKit::FPlacedTools SimWorldKit::PlaceTools(FWorld& World, const FTestValley& Valley, const FToolTypes& Types)
{
	FPlacedTools Placed;
	Placed.Object.fill(SimWorld::NoObject);
	const auto Lay = [&World, &Types, &Placed](ETool Tool, int Area, double OffX, double OffY)
	{
		const FVec2 Centre = World.GetArea(Area).Setup.Centre;
		Placed.Object[static_cast<std::size_t>(Tool)] =
			World.AddObject(Types.Tool[static_cast<std::size_t>(Tool)], Area, FVec2{Centre.X + OffX, Centre.Y + OffY});
	};
	Lay(ETool::HealthScanner, Valley.Cradle, -4.0, 4.0);
	Lay(ETool::DriveScanner, Valley.Cradle, 4.0, -4.5);
	Lay(ETool::WordLog, Valley.Terraces, -2.0, 6.5);
	Lay(ETool::FamilyLog, Valley.Terraces, 7.0, -6.5);
	Lay(ETool::Beacon, Valley.Works, 4.0, 4.5);
	Lay(ETool::ChemScanner, Valley.Tangle, 0.0, 6.5);
	const FVec2 Far = World.GetArea(Valley.Tangle).Setup.Centre;
	Placed.CaseId = World.AddObject(Types.Case, Valley.Tangle, FVec2{Far.X + 8.5, Far.Y - 6.5});
	return Placed;
}
