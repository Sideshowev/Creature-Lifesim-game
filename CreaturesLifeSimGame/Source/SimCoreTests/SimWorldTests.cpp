// The world: areas, light, smell, plants, senses, walking and acting
// (scope doc, Step 9: World and ecology, and Step 4: Senses and attention).

#include "SimTest.h"
#include "SimClock.h"
#include "SimWorldKit.h"
#include "SimInspect.h"

#include <cmath>
#include <cstddef>

namespace
{
	constexpr int StepsPerSecond = FSimClock::StepsPerSecond;
	constexpr int StepsPerMinute = 60 * StepsPerSecond;
	constexpr double Pi = 3.14159265358979323846;

	void Run(FWorld& World, int Steps)
	{
		for (int Index = 0; Index < Steps; ++Index)
		{
			World.Step();
		}
	}

	// One big open room, 20 metres square, centred on the origin.
	int AddRoom(FWorld& World, double CentreX = 0.0, double Openness = 1.0)
	{
		FAreaSetup Room;
		Room.Centre = FVec2{CentreX, 0.0};
		Room.HalfSize = FVec2{10.0, 10.0};
		Room.Openness = Openness;
		return World.AddArea(Room);
	}

	// A grown creature with no instincts but the one given, so a test can make it do one thing.
	FCreature CreatureThatWill(int Drive, EObjectKind Kind, EAction Action, std::uint64_t Stream)
	{
		FCreatureGenes Genes;
		FInstinct Instinct;
		Instinct.Drive = Drive;
		Instinct.Kind = static_cast<int>(Kind);
		Instinct.Action = Action;
		Instinct.Strength = 0.75;
		Genes.Instincts.Add(Instinct);
		// No random tries, so the test sees only what the instinct does.
		Genes.Brain.ExploreBase = 0.0;
		Genes.Brain.ExploreWhenBored = 0.0;
		Genes.Brain.ExploreWhenYoung = 0.0;
		return FCreature(Genes, 99, Stream);
	}

	// A grown standard wembit: the first starter, already an adult.
	int AddAdult(FWorld& World, int Area, FVec2 Where, double Facing)
	{
		FCreature Creature(SimGenome::MakeStarter(0), ESex::Female, World.GetSeed(), 50);
		Creature.GetChemistry().Set(EChemical::Age, 0.3);
		const int Id = World.AddCreature(Creature, Area, Where);
		World.FindCreature(Id)->Facing = Facing;
		return Id;
	}

	FChemistry& ChemistryOf(FWorld& World, int Id)
	{
		return World.FindCreature(Id)->Creature.GetChemistry();
	}

	double Gap(FVec2 A, FVec2 B)
	{
		return std::sqrt((A.X - B.X) * (A.X - B.X) + (A.Y - B.Y) * (A.Y - B.Y));
	}
}

SIM_TEST(World_ADayIsAnHourFromDawnToDawn)
{
	FWorld World(1);
	const int Open = AddRoom(World, 0.0, 1.0);
	const int Cave = AddRoom(World, 30.0, 0.0);
	FAreaSetup LitHall;
	LitHall.Centre = FVec2{60.0, 0.0};
	LitHall.Openness = 0.0;
	LitHall.Lamp = 0.4;
	const int Hall = World.AddArea(LitHall);

	SIM_CHECK(World.GetDaylight() == 0.5);                     // A world starts at dawn.
	Run(World, 15 * StepsPerMinute);
	SIM_CHECK(World.GetDaylight() == 1.0);                     // Noon.
	SIM_CHECK(World.GetArea(Open).Light == 1.0);
	SIM_CHECK(World.GetArea(Cave).Light == 0.0);               // No daylight reaches a cave.
	SIM_CHECK(World.GetArea(Hall).Light == 0.4);               // A lamp shines day and night.
	Run(World, 15 * StepsPerMinute);
	SIM_CHECK(std::fabs(World.GetDaylight() - 0.5) < 0.01);    // Dusk.
	Run(World, 15 * StepsPerMinute);
	SIM_CHECK(World.GetDaylight() == 0.0);                     // Midnight.
	SIM_CHECK(World.GetArea(Open).Light == 0.0);
	SIM_CHECK(World.GetArea(Hall).Light == 0.4);
	Run(World, 15 * StepsPerMinute);
	SIM_CHECK(std::fabs(World.GetDaylight() - 0.5) < 0.01);    // Dawn again.
	SIM_CHECK(std::fabs(World.GetSeconds() - 3600.0) < 1e-6);
}

SIM_TEST(World_PlantsFruitByDayAndFruitRots)
{
	FWorld World(2);
	const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
	const int Garden = AddRoom(World, 0.0, 1.0);
	const int Cave = AddRoom(World, 30.0, 0.0);
	const int PlantId = World.AddObject(Types.FruitPlant, Garden, FVec2{0.0, 0.0});
	World.AddObject(Types.FruitPlant, Cave, FVec2{30.0, 0.0});

	// By mid morning the plant in the light has fruit. It never holds more than four.
	Run(World, 10 * StepsPerMinute);
	const int AtTen = World.CountObjectsOfKind(EObjectKind::Fruit);
	SIM_CHECK(AtTen >= 2 && AtTen <= 4);
	Run(World, 15 * StepsPerMinute);
	SIM_CHECK(World.CountObjectsOfKind(EObjectKind::Fruit) == 4);
	SIM_CHECK(World.FindObject(PlantId)->LiveFruit == 4);

	// Every fruit is beside the plant in the light. The plant in the dark grew nothing.
	for (int Index = 0; Index < World.GetObjectCount(); ++Index)
	{
		const FWorldObject& Object = World.GetObjectAt(Index);
		if (World.GetObjectType(Object.Type).Kind == EObjectKind::Fruit)
		{
			SIM_CHECK(Object.Area == Garden);
			SIM_CHECK(Object.ParentId == PlantId);
			SIM_CHECK(Gap(Object.Position, FVec2{0.0, 0.0}) < 2.2);
		}
	}

	// Fruit that nobody eats rots after an hour, and the plant grows more.
	Run(World, 50 * StepsPerMinute);
	for (int Index = 0; Index < World.GetObjectCount(); ++Index)
	{
		const FWorldObject& Object = World.GetObjectAt(Index);
		SIM_CHECK(Object.AgeSeconds < 3600.0 || World.GetObjectType(Object.Type).Kind != EObjectKind::Fruit);
	}
	SIM_CHECK(World.CountObjectsOfKind(EObjectKind::Fruit) >= 1);
	SIM_CHECK(World.CountObjectsOfKind(EObjectKind::Fruit) <= 4);
}

SIM_TEST(World_SmellSpreadsFromAreaToArea)
{
	FWorld World(3);
	const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
	const int Near = AddRoom(World, 0.0);
	const int Middle = AddRoom(World, 20.0);
	const int Far = AddRoom(World, 40.0);
	const int Alone = AddRoom(World, 80.0);
	World.LinkAreas(Near, Middle, FVec2{10.0, 0.0}, 1.0, true);
	World.LinkAreas(Middle, Far, FVec2{30.0, 0.0}, 1.0, true);
	const std::size_t Fruit = static_cast<std::size_t>(ESmell::Fruit);

	World.AddObject(Types.Fruit, Near, FVec2{0.0, 0.0});
	World.AddObject(Types.Fruit, Near, FVec2{1.0, 0.0});
	Run(World, 2 * StepsPerMinute);

	// Strongest where the fruit is, weaker one area on, weaker still two areas on.
	SIM_CHECK(World.GetArea(Near).Smell[Fruit] > 0.3);
	SIM_CHECK(World.GetArea(Middle).Smell[Fruit] > 0.05);
	SIM_CHECK(World.GetArea(Middle).Smell[Fruit] < World.GetArea(Near).Smell[Fruit]);
	SIM_CHECK(World.GetArea(Far).Smell[Fruit] > 0.0);
	SIM_CHECK(World.GetArea(Far).Smell[Fruit] < World.GetArea(Middle).Smell[Fruit]);
	// Nothing reaches an area that is not joined on, and no other smell appeared.
	SIM_CHECK(World.GetArea(Alone).Smell[Fruit] == 0.0);
	SIM_CHECK(World.GetArea(Near).Smell[static_cast<std::size_t>(ESmell::Hazard)] == 0.0);

	// Once the fruit has rotted away the smell fades to nothing.
	Run(World, 62 * StepsPerMinute);
	SIM_CHECK(World.CountObjectsOfKind(EObjectKind::Fruit) == 0);
	SIM_CHECK(World.GetArea(Near).Smell[Fruit] < 0.001);
}

SIM_TEST(World_SightIsAConeAndWallsBlockIt)
{
	FWorld World(4);
	const int West = AddRoom(World, 0.0);
	const int East = AddRoom(World, 20.0);
	// A doorway two metres wide in the wall between them, at the middle.
	World.LinkAreas(West, East, FVec2{10.0, 0.0}, 1.0, true);

	const FVec2 Eye{0.0, 0.0};
	const double Range = 12.0;
	const double HalfAngle = 70.0 * Pi / 180.0;
	const double LookEast = 0.0;

	// In front and in range: seen. Behind, or to the side past the cone, or too far: not seen.
	SIM_CHECK(World.CanSee(West, Eye, LookEast, West, FVec2{5.0, 0.0}, Range, HalfAngle));
	SIM_CHECK(World.CanSee(West, Eye, LookEast, West, FVec2{3.0, 3.0}, Range, HalfAngle));
	SIM_CHECK(World.CanSee(West, Eye, LookEast, West, FVec2{-5.0, 0.0}, Range, HalfAngle) == false);
	SIM_CHECK(World.CanSee(West, Eye, LookEast, West, FVec2{0.5, 5.0}, Range, HalfAngle) == false);
	SIM_CHECK(World.CanSee(West, FVec2{-9.0, 0.0}, LookEast, West, FVec2{9.0, 0.0}, Range, HalfAngle) == false);
	// Turned round, it sees what was behind it.
	SIM_CHECK(World.CanSee(West, Eye, Pi, West, FVec2{-5.0, 0.0}, Range, HalfAngle));

	// Into the next area: straight through the doorway yes, through the wall beside it no.
	SIM_CHECK(World.CanSee(West, FVec2{4.0, 0.0}, LookEast, East, FVec2{14.0, 0.0}, Range, HalfAngle));
	SIM_CHECK(World.CanSee(West, FVec2{4.0, 0.0}, LookEast, East, FVec2{14.0, 0.5}, Range, HalfAngle));
	SIM_CHECK(World.CanSee(West, FVec2{4.0, 5.0}, LookEast, East, FVec2{14.0, 5.0}, Range, HalfAngle) == false);
	SIM_CHECK(World.CanSee(West, FVec2{4.0, 0.0}, LookEast, East, FVec2{12.0, 6.0}, Range, HalfAngle) == false);
}

SIM_TEST(World_AHungryCreatureWalksToFruitAndEats)
{
	FWorld World(5);
	const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
	const int Room = AddRoom(World);
	const int FruitId = World.AddObject(Types.Fruit, Room, FVec2{6.0, 0.0});
	const int Id = AddAdult(World, Room, FVec2{0.0, 0.0}, 0.0);
	ChemistryOf(World, Id).Set(EChemical::Energy, 0.3);
	ChemistryOf(World, Id).Set(EChemical::StoredFood, 0.0);
	Run(World, 30 * StepsPerSecond);   // Hunger builds.

	// It sees the fruit six metres off, walks to it and eats. Nothing told it to walk:
	// eating a thing out of reach takes it there first.
	Run(World, 60 * StepsPerSecond);
	const FWorldCreature& Body = *World.FindCreature(Id);
	SIM_CHECK(Body.BitesEaten >= 3);
	SIM_CHECK(Body.MetresWalked > 4.0);
	SIM_CHECK(Body.Creature.GetChemistry().Get(EChemical::StoredFood) > 0.1);
	const FWorldObject* Fruit = World.FindObject(FruitId);
	SIM_CHECK(Fruit == nullptr || Fruit->BitesLeft < 5);
}

SIM_TEST(World_AFullCreatureLeavesFruitAlone)
{
	FWorld World(6);
	const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
	const int Room = AddRoom(World);
	World.AddObject(Types.Fruit, Room, FVec2{3.0, 0.0});
	const int Id = AddAdult(World, Room, FVec2{0.0, 0.0}, 0.0);
	ChemistryOf(World, Id).Set(EChemical::Energy, 1.0);
	ChemistryOf(World, Id).Set(EChemical::StoredFood, 0.9);
	Run(World, 3 * StepsPerMinute);
	// A few bites by chance at most: it is not hungry.
	SIM_CHECK(World.FindCreature(Id)->BitesEaten <= 2);
}

SIM_TEST(World_SmellLeadsACreatureToFoodItCannotSee)
{
	// Two rooms joined by a doorway. The fruit is in the far room, round the
	// corner from the door, and the hungry creature faces the other way.
	FWorld World(7);
	const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
	const int West = AddRoom(World, 0.0);
	const int East = AddRoom(World, 20.0);
	World.LinkAreas(West, East, FVec2{10.0, 0.0}, 1.0, true);
	World.AddObject(Types.Fruit, East, FVec2{14.0, 8.0});
	World.AddObject(Types.Fruit, East, FVec2{15.0, 8.0});
	World.AddObject(Types.Fruit, East, FVec2{14.0, 9.0});
	Run(World, 2 * StepsPerMinute);   // The smell spreads.

	const int Id = AddAdult(World, West, FVec2{-6.0, -6.0}, Pi);
	ChemistryOf(World, Id).Set(EChemical::Energy, 0.2);
	ChemistryOf(World, Id).Set(EChemical::StoredFood, 0.0);
	// At first it knows of the fruit by smell alone.
	Run(World, StepsPerSecond);
	const FSensedKind& Sense = World.FindCreature(Id)->Sensed[static_cast<std::size_t>(EObjectKind::Fruit)];
	SIM_CHECK(Sense.Nearness > 0.0);
	SIM_CHECK(Sense.bSmellOnly);

	Run(World, 5 * StepsPerMinute);
	SIM_CHECK(World.FindCreature(Id)->BitesEaten >= 3);
}

SIM_TEST(World_AHazardHurtsAndTheCreatureGetsAway)
{
	FWorld World(8);
	const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
	const int Room = AddRoom(World);
	World.AddObject(Types.Hazard, Room, FVec2{0.0, 0.0});
	const int Id = AddAdult(World, Room, FVec2{0.6, 0.0}, Pi);

	Run(World, 2 * StepsPerSecond);
	SIM_CHECK(ChemistryOf(World, Id).GetDrive(EDrive::Pain) > 0.1);
	SIM_CHECK(ChemistryOf(World, Id).GetDrive(EDrive::Fear) > 0.05);
	SIM_CHECK(ChemistryOf(World, Id).Get(EChemical::Health) < 1.0);
	SIM_CHECK(ChemistryOf(World, Id).Get(EChemical::Punishment) > 0.0);

	// Its instincts take it clear of the hazard, and it is not badly hurt:
	// a hazard hurts and teaches, and does not kill at a touch.
	Run(World, 60 * StepsPerSecond);
	const FWorldCreature& Body = *World.FindCreature(Id);
	SIM_CHECK(Body.Danger == 0.0);
	SIM_CHECK(Gap(Body.Position, FVec2{0.0, 0.0}) > 3.0);
	SIM_CHECK(Body.Creature.GetChemistry().Get(EChemical::Health) > 0.95);
	SIM_CHECK(Body.Creature.IsDead() == false);
}

SIM_TEST(World_ABoredCreaturePlaysWithAToy)
{
	FWorld World(9);
	const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
	const int Room = AddRoom(World);
	const int ToyId = World.AddObject(Types.Toy, Room, FVec2{3.0, 0.0});
	const int Id = AddAdult(World, Room, FVec2{0.0, 0.0}, 0.0);
	ChemistryOf(World, Id).Set(EChemical::Boredom, 0.8);

	Run(World, 60 * StepsPerSecond);
	// It went to the toy and pushed it about, and is less bored for it.
	SIM_CHECK(ChemistryOf(World, Id).GetDrive(EDrive::Boredom) < 0.5);
	SIM_CHECK(Gap(World.FindObject(ToyId)->Position, FVec2{3.0, 0.0}) > 0.3);
}

SIM_TEST(World_PlayWithNoBoredomToChaseOffWearsThin)
{
	// Born believing that pushing toys is always good, whatever it feels.
	// Kept free of boredom, each push is a very small disappointment and the
	// belief wears off. Kept bored, each push is fun and the belief holds.
	double LinkAfter[2] = {0.0, 0.0};
	for (int Pass = 0; Pass < 2; ++Pass)
	{
		const bool bBored = Pass == 1;
		FWorld World(10);
		const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
		const int Room = AddRoom(World);
		World.AddObject(Types.Toy, Room, FVec2{1.0, 0.0});
		const int Id = World.AddCreature(CreatureThatWill(SimBrain::NoDrive, EObjectKind::Toy, EAction::Push, 2), Room, FVec2{0.0, 0.0});
		World.FindCreature(Id)->Facing = 0.0;
		for (int Second = 0; Second < 10 * 60; ++Second)
		{
			ChemistryOf(World, Id).Set(EChemical::Boredom, bBored ? 0.15 : 0.0);
			Run(World, StepsPerSecond);
		}
		LinkAfter[Pass] = World.FindCreature(Id)->Creature.GetBrain().GetLink(SimBrain::NoDrive, static_cast<int>(EObjectKind::Toy), EAction::Push);
	}
	SIM_CHECK(LinkAfter[0] < 0.4);    // From 0.75.
	SIM_CHECK(LinkAfter[1] > 0.7);
	// A fifth of the disappointment of an act that fails outright.
	SIM_CHECK(FWorldRules().IdlePlayShare == 0.2);
}

SIM_TEST(World_ATiredCreatureWalksToTheBedAndSleepsOnIt)
{
	FWorld World(10);
	const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
	const int Room = AddRoom(World);
	World.AddObject(Types.Bed, Room, FVec2{5.0, 0.0});
	const int Id = AddAdult(World, Room, FVec2{0.0, 0.0}, 0.0);
	ChemistryOf(World, Id).Set(EChemical::Tiredness, 0.6);

	Run(World, 30 * StepsPerSecond);
	const FWorldCreature& Body = *World.FindCreature(Id);
	SIM_CHECK(Body.Creature.IsSleeping());
	SIM_CHECK(Gap(Body.Position, FVec2{5.0, 0.0}) < 1.5);
	SIM_CHECK(Body.Sensed[static_cast<std::size_t>(EObjectKind::Bed)].bTouching);
}

SIM_TEST(World_AMachineGivesFoodWhenPushedAndThenNeedsTime)
{
	FWorld World(11);
	const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
	const int Room = AddRoom(World);
	const int MachineId = World.AddObject(Types.FoodMachine, Room, FVec2{3.0, 0.0});
	const int Id = World.AddCreature(CreatureThatWill(SimBrain::NoDrive, EObjectKind::Machine, EAction::Push, 1), Room, FVec2{0.0, 0.0});
	World.FindCreature(Id)->Facing = 0.0;

	Run(World, 20 * StepsPerSecond);
	SIM_CHECK(World.CountObjectsOfKind(EObjectKind::Food) == 1);
	SIM_CHECK(World.FindObject(MachineId)->TimerSeconds > 200.0);

	// It goes on pushing. Nothing more comes until the machine has filled again.
	Run(World, 60 * StepsPerSecond);
	SIM_CHECK(World.CountObjectsOfKind(EObjectKind::Food) == 1);
}

SIM_TEST(World_AnActThatDoesNothingIsGivenUp)
{
	// Born believing that pushing plants is good. A plant does nothing when
	// pushed, and each try is a small disappointment.
	FWorld World(12);
	const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
	const int Room = AddRoom(World, 0.0, 0.0);   // Dark, so the plant bears no fruit to distract it.
	World.AddObject(Types.FruitPlant, Room, FVec2{2.0, 0.0});
	const int Id = World.AddCreature(CreatureThatWill(SimBrain::NoDrive, EObjectKind::Plant, EAction::Push, 2), Room, FVec2{0.0, 0.0});
	World.FindCreature(Id)->Facing = 0.0;

	const auto Link = [&World, Id]()
	{
		return World.FindCreature(Id)->Creature.GetBrain().GetLink(SimBrain::NoDrive, static_cast<int>(EObjectKind::Plant), EAction::Push);
	};
	SIM_CHECK(Link() == 0.75);
	Run(World, 3 * StepsPerMinute);
	SIM_CHECK(Link() < 0.3);
}

SIM_TEST(World_BeingHitHurtsAndFrightensButDoesNotHarm)
{
	FWorld World(13);
	const int Room = AddRoom(World);
	const int Bully = World.AddCreature(CreatureThatWill(SimBrain::NoDrive, EObjectKind::Creature, EAction::Hit, 3), Room, FVec2{0.0, 0.0});
	World.FindCreature(Bully)->Facing = 0.0;
	FCreatureGenes Still;
	Still.Brain.ExploreBase = 0.0;
	Still.Brain.ExploreWhenBored = 0.0;
	const int Victim = World.AddCreature(FCreature(Still, 99, 4), Room, FVec2{2.0, 0.0});

	Run(World, 20 * StepsPerSecond);
	SIM_CHECK(ChemistryOf(World, Victim).GetDrive(EDrive::Pain) > 0.1);
	SIM_CHECK(ChemistryOf(World, Victim).GetDrive(EDrive::Fear) > 0.02);
	SIM_CHECK(ChemistryOf(World, Victim).Get(EChemical::Health) == 1.0);
	// The one that hits gets nothing for it.
	SIM_CHECK(ChemistryOf(World, Bully).Get(EChemical::Reward) == 0.0);
}

SIM_TEST(World_ACreatureCanCarryALooseThing)
{
	FWorld World(14);
	const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
	const int Room = AddRoom(World);
	const int ToyId = World.AddObject(Types.Toy, Room, FVec2{3.0, 0.0});
	const int BedId = World.AddObject(Types.Bed, Room, FVec2{3.0, 4.0});
	const int Id = World.AddCreature(CreatureThatWill(SimBrain::NoDrive, EObjectKind::Toy, EAction::Get, 5), Room, FVec2{0.0, 0.0});
	World.FindCreature(Id)->Facing = 0.0;

	Run(World, 20 * StepsPerSecond);
	FWorldCreature& Body = *World.FindCreature(Id);
	SIM_CHECK(Body.CarryingId == ToyId);
	SIM_CHECK(World.FindObject(ToyId)->CarriedById == Id);
	SIM_CHECK(Gap(World.FindObject(ToyId)->Position, Body.Position) < 1e-9);
	// A bed is not loose: nothing can pick it up.
	SIM_CHECK(World.FindObject(BedId)->CarriedById == SimWorld::NoCreature);

	// If it dies, what it carried is left where it fell.
	Body.Creature.GetChemistry().Set(EChemical::Health, 0.0);
	Run(World, 2);
	SIM_CHECK(World.FindObject(ToyId)->CarriedById == SimWorld::NoCreature);
}

SIM_TEST(World_GoesRightUpToAThingAndPutsItDownBeforeItsFeet)
{
	FWorld World(14);
	const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
	const int Room = AddRoom(World);
	const int ToyId = World.AddObject(Types.Toy, Room, FVec2{3.0, 0.0});
	const int Id = World.AddCreature(CreatureThatWill(SimBrain::NoDrive, EObjectKind::Toy, EAction::Get, 5), Room, FVec2{0.0, 0.0});
	World.FindCreature(Id)->Facing = 0.0;

	double Before = 100.0;
	for (int Step = 0; Step < 20 * StepsPerSecond && World.FindCreature(Id)->CarryingId != ToyId; ++Step)
	{
		Before = Gap(World.FindObject(ToyId)->Position, World.FindCreature(Id)->Position);
		World.Step();
	}
	FWorldCreature& Body = *World.FindCreature(Id);
	SIM_CHECK(Body.CarryingId == ToyId);
	SIM_CHECK(Before < 0.5); // Its reach alone is 0.8.

	Body.Creature.GetChemistry().Set(EChemical::Health, 0.0);
	Run(World, 2);
	const FVec2 Lies = World.FindObject(ToyId)->Position;
	SIM_CHECK(World.FindObject(ToyId)->CarriedById == SimWorld::NoCreature);
	SIM_CHECK(Gap(Lies, Body.Position) > 0.3 && Gap(Lies, Body.Position) < 0.5);
	SIM_CHECK((Lies.X - Body.Position.X) * std::cos(Body.Facing) + (Lies.Y - Body.Position.Y) * std::sin(Body.Facing) > 0.3);
}

SIM_TEST(World_ABodyStaysAWhileAndThenFades)
{
	FWorld World(15);
	const int Room = AddRoom(World);
	const int First = AddAdult(World, Room, FVec2{0.0, 0.0}, 0.0);
	const int Second = AddAdult(World, Room, FVec2{5.0, 5.0}, 0.0);
	ChemistryOf(World, First).Set(EChemical::Health, 0.0);

	Run(World, 4 * StepsPerMinute);
	SIM_CHECK(World.GetCreatureCount() == 2);
	SIM_CHECK(World.GetLivingCreatureCount() == 1);
	Run(World, 2 * StepsPerMinute);
	SIM_CHECK(World.GetCreatureCount() == 1);
	SIM_CHECK(World.FindCreature(First) == nullptr);
	// The other keeps its id, though its place in the list has changed.
	SIM_CHECK(World.FindCreature(Second) != nullptr);
	SIM_CHECK(World.GetCreatureAt(0).Id == Second);
	// A place that does not exist gives a blank creature, not a crash.
	SIM_CHECK(World.GetCreatureAt(5).Id == SimWorld::NoCreature);
}

SIM_TEST(World_BadSetupIsRefused)
{
	FWorld World(16);
	FAreaSetup Flat;
	Flat.HalfSize = FVec2{0.0, 5.0};
	SIM_CHECK(World.AddArea(Flat) == SimWorld::NoArea);
	const int Room = AddRoom(World);
	SIM_CHECK(World.LinkAreas(Room, Room, FVec2{0.0, 0.0}, 1.0, false) == -1);
	SIM_CHECK(World.LinkAreas(Room, 7, FVec2{0.0, 0.0}, 1.0, false) == -1);
	SIM_CHECK(World.AddObject(3, Room, FVec2{0.0, 0.0}) == SimWorld::NoObject);
	SIM_CHECK(World.AddCreature(SimGenome::MakeStarter(0), ESex::Male, 9, FVec2{0.0, 0.0}) == SimWorld::NoCreature);
	SIM_CHECK(World.FindObject(0) == nullptr);
	SIM_CHECK(World.FindCreature(0) == nullptr);
	// A thing put outside its area is brought inside it.
	const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
	const int ToyId = World.AddObject(Types.Toy, Room, FVec2{500.0, -500.0});
	SIM_CHECK(World.FindObject(ToyId)->Position.X == 10.0);
	SIM_CHECK(World.FindObject(ToyId)->Position.Y == -10.0);
	World.Step();   // An almost empty world still runs.
}

SIM_TEST(World_TheValleyRaisesHatchlingsWithNobodyHelping)
{
	// Three hatchlings from three starters, four hours, nobody teaching or feeding them.
	FWorld World(17);
	const SimWorldKit::FTestValley Valley = SimWorldKit::BuildTestValley(World);
	for (int Index = 0; Index < 3; ++Index)
	{
		World.AddCreature(SimGenome::MakeStarter(Index), Index == 1 ? ESex::Male : ESex::Female, Valley.Cradle,
			FVec2{-2.0 + 2.0 * Index, 0.0});
	}
	Run(World, 4 * 60 * StepsPerMinute);

	SIM_CHECK(World.GetLivingCreatureCount() == 3);
	int Bites = 0;
	double Walked = 0.0;
	for (int Index = 0; Index < World.GetCreatureCount(); ++Index)
	{
		const FWorldCreature& Body = World.GetCreatureAt(Index);
		SIM_CHECK(Body.Creature.GetChemistry().Get(EChemical::Health) > 0.6);
		SIM_CHECK(Body.Creature.GetStage() == ELifeStage::Baby);
		Bites += Body.BitesEaten;
		Walked += Body.MetresWalked;
	}
	// A creature needs about 27 bites an hour. Twelve creature-hours.
	SIM_CHECK(Bites > 200);
	SIM_CHECK(Walked > 1000.0);
}

SIM_TEST(World_SameSeedSameWorld)
{
	const auto Live = [](std::uint64_t Seed, double& Energy, double& X, int& Bites, int& Fruit)
	{
		FWorld World(Seed);
		const SimWorldKit::FTestValley Valley = SimWorldKit::BuildTestValley(World);
		World.AddCreature(SimGenome::MakeStarter(1), ESex::Female, Valley.Cradle, FVec2{0.0, 0.0});
		World.AddCreature(SimGenome::MakeStarter(2), ESex::Male, Valley.Cradle, FVec2{1.0, 1.0});
		for (int Index = 0; Index < 30 * StepsPerMinute; ++Index)
		{
			World.Step();
		}
		Energy = World.GetCreatureAt(0).Creature.GetChemistry().Get(EChemical::Energy);
		X = World.GetCreatureAt(1).Position.X;
		Bites = World.GetCreatureAt(0).BitesEaten + World.GetCreatureAt(1).BitesEaten;
		Fruit = World.CountObjectsOfKind(EObjectKind::Fruit);
	};
	double EnergyA = 0.0, EnergyB = 0.0, EnergyC = 0.0, XA = 0.0, XB = 0.0, XC = 0.0;
	int BitesA = 0, BitesB = 0, BitesC = 0, FruitA = 0, FruitB = 0, FruitC = 0;
	Live(18, EnergyA, XA, BitesA, FruitA);
	Live(18, EnergyB, XB, BitesB, FruitB);
	Live(19, EnergyC, XC, BitesC, FruitC);
	SIM_CHECK(EnergyA == EnergyB && XA == XB && BitesA == BitesB && FruitA == FruitB);
	SIM_CHECK(EnergyA != EnergyC || XA != XC);
}

SIM_TEST(World_HungerPangsBreakAHabitThatKeepsACreatureFromEating)
{
	// Born knowing to eat fruit when hungry, as every starter is, but with a
	// stronger habit of resting whenever it looks at fruit. The habit wins,
	// so it sits beside its food and goes hungry.
	const auto BitesInTwentyMinutes = [](bool bPangs)
	{
		FCreatureGenes Genes;
		Genes.Brain.ExploreBase = 0.0;
		Genes.Brain.ExploreWhenBored = 0.0;
		Genes.Brain.ExploreWhenYoung = 0.0;
		FInstinct Eat;
		Eat.Drive = static_cast<int>(EDrive::Hunger);
		Eat.Kind = static_cast<int>(EObjectKind::Fruit);
		Eat.Action = EAction::Eat;
		Eat.Strength = 0.5;
		Genes.Instincts.Add(Eat);
		FInstinct Habit = Eat;
		Habit.Action = EAction::Rest;
		Habit.Strength = 0.75;
		Genes.Instincts.Add(Habit);
		Habit.Drive = SimBrain::NoDrive;
		Genes.Instincts.Add(Habit);
		if (!bPangs)
		{
			Genes.Chemistry.HungerPangFrom = 1.0;   // Switched off.
		}

		FWorld World(13);
		const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
		const int Room = AddRoom(World, 0.0, 0.0);
		for (int Fruit = 0; Fruit < 4; ++Fruit)
		{
			World.AddObject(Types.Fruit, Room, FVec2{1.0, -0.6 + 0.4 * Fruit});
		}
		const int Id = World.AddCreature(FCreature(Genes, 99, 3), Room, FVec2{0.0, 0.0});
		World.FindCreature(Id)->Facing = 0.0;
		ChemistryOf(World, Id).Set(EChemical::Energy, 0.15);
		ChemistryOf(World, Id).Set(EChemical::StoredFood, 0.0);
		ChemistryOf(World, Id).Set(EChemical::Hunger, 1.0);
		Run(World, 20 * StepsPerMinute);
		return World.FindCreature(Id)->BitesEaten;
	};
	SIM_CHECK(BitesInTwentyMinutes(false) == 0);
	SIM_CHECK(BitesInTwentyMinutes(true) >= 3);
}

SIM_TEST(World_ARicherValleyHasMorePlantsInsideItsAreas)
{
	FWorld World(91);
	const SimWorldKit::FTestValley Valley = SimWorldKit::BuildTestValley(World);
	const int PlantsBefore = World.CountObjectsOfKind(EObjectKind::Plant);
	const int BedsBefore = World.CountObjectsOfKind(EObjectKind::Bed);
	SimWorldKit::PlantMore(World, Valley, 18);
	SIM_CHECK(World.CountObjectsOfKind(EObjectKind::Plant) == PlantsBefore + 18);
	SIM_CHECK(World.CountObjectsOfKind(EObjectKind::Bed) == BedsBefore + 3);
	// Every new thing stands inside the area it was put in, and none in the Cradle or the Works.
	for (int Index = 0; Index < World.GetObjectCount(); ++Index)
	{
		const FWorldObject& Object = World.GetObjectAt(Index);
		const FAreaSetup& Area = World.GetArea(Object.Area).Setup;
		SIM_CHECK(std::fabs(Object.Position.X - Area.Centre.X) <= Area.HalfSize.X);
		SIM_CHECK(std::fabs(Object.Position.Y - Area.Centre.Y) <= Area.HalfSize.Y);
	}
}

SIM_TEST(World_AWeakCreatureWalksSlowlyAndStopsForBreath)
{
	// A creature that follows the hand, with its health held where the test wants it.
	struct FWalk
	{
		double Metres = 0.0;
		int StepsStopped = 0;
		int Stops = 0;
		bool bCardShowedIt = false;
	};
	const auto Walk = [](double Health, double Seconds)
	{
		FWorld World(92);
		SimWorldKit::AddStandardTypes(World);
		FAreaSetup Long;
		Long.HalfSize = FVec2{60.0, 5.0};
		const int Room = World.AddArea(Long);
		const int Id = World.AddCreature(CreatureThatWill(SimBrain::NoDrive, EObjectKind::Hand, EAction::Come, 1), Room, FVec2{-55.0, 0.0});
		World.FindCreature(Id)->Facing = 0.0;
		FWalk Seen;
		bool bWasStopped = false;
		for (int Step = 0; Step < static_cast<int>(Seconds * StepsPerSecond); ++Step)
		{
			ChemistryOf(World, Id).Set(EChemical::Health, Health);
			ChemistryOf(World, Id).Set(EChemical::Energy, 1.0);
			// The hand keeps eight metres ahead of it, in plain sight.
			World.MoveHand(Room, FVec2{World.FindCreature(Id)->Position.X + 8.0, 0.0});
			World.Step();
			const bool bStopped = World.FindCreature(Id)->BreathStepsLeft > 0;
			Seen.StepsStopped += bStopped ? 1 : 0;
			Seen.Stops += bStopped && !bWasStopped ? 1 : 0;
			bWasStopped = bStopped;
			FCreatureCard Card;
			Seen.bCardShowedIt = Seen.bCardShowedIt || (bStopped && SimInspect::ReadCard(World, Id, Card) && Card.bCatchingBreath);
		}
		Seen.Metres = World.FindCreature(Id)->MetresWalked;
		return Seen;
	};
	const FWalk Well = Walk(1.0, 60.0);
	const FWalk Half = Walk(0.5, 60.0);
	const FWalk Weak = Walk(0.25, 60.0);
	const FWalk Dying = Walk(0.01, 60.0);
	SIM_CHECK(Well.Metres > 50.0 && Well.Stops == 0);

	// At half its health it is not yet weak.
	SIM_CHECK(Half.Metres == Well.Metres && Half.Stops == 0);

	// With a quarter of its health it walks at 85% of its speed, and after
	// each twelve seconds of walking it stands for three to get its breath.
	SIM_CHECK(Weak.Stops == 4);
	SIM_CHECK(Weak.StepsStopped > 11 * StepsPerSecond && Weak.StepsStopped <= 12 * StepsPerSecond);
	SIM_CHECK(Weak.Metres > Well.Metres * 0.66 && Weak.Metres < Well.Metres * 0.70);
	SIM_CHECK(Weak.bCardShowedIt);

	// Close to death it walks at 70% of its speed and stops after every six seconds: half as far in the minute.
	SIM_CHECK(Dying.Stops >= 6 && Dying.Stops <= 7);
	SIM_CHECK(Dying.Metres > Well.Metres * 0.45 && Dying.Metres < Well.Metres * 0.50);
}

SIM_TEST(World_NoHungerPangsWhileItIsGoingAfterFood)
{
	// A starving creature that does one thing for eight seconds. Its pangs
	// come every second, so that eight seconds show them. Counts the pangs.
	const auto Pangs = [](int Kind, EAction Action, bool bFruitInTheRoom)
	{
		FWorld World(94);
		const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
		const int Room = AddRoom(World);
		if (Kind == static_cast<int>(EObjectKind::Toy))
		{
			World.AddObject(Types.Toy, Room, FVec2{-5.0, 0.0});   // Four metres ahead.
		}
		if (bFruitInTheRoom)
		{
			World.AddObject(Types.Fruit, Room, FVec2{2.0, 0.5});   // Eleven metres ahead, in view.
		}
		FCreatureGenes Genes;
		FInstinct Instinct;
		Instinct.Drive = static_cast<int>(EDrive::Hunger);
		Instinct.Kind = Kind;
		Instinct.Action = Action;
		Instinct.Strength = 0.75;
		Genes.Instincts.Add(Instinct);
		Genes.Brain.ExploreBase = 0.0;
		Genes.Brain.ExploreWhenBored = 0.0;
		Genes.Brain.ExploreWhenYoung = 0.0;
		Genes.Chemistry.HungerPangEverySeconds = 1.0;
		const int Id = World.AddCreature(FCreature(Genes, 99, 1), Room, FVec2{-9.0, 0.0});
		World.FindCreature(Id)->Facing = 0.0;
		int Count = 0;
		int StepsDoingIt = 0;
		for (int Step = 0; Step < 8 * StepsPerSecond; ++Step)
		{
			ChemistryOf(World, Id).Set(EChemical::Hunger, 1.0);
			ChemistryOf(World, Id).Set(EChemical::Energy, 0.5);
			ChemistryOf(World, Id).Set(EChemical::Pain, 0.0);
			ChemistryOf(World, Id).Set(EChemical::Fear, 0.0);
			const double Before = ChemistryOf(World, Id).Get(EChemical::Punishment);
			World.Step();
			Count += ChemistryOf(World, Id).Get(EChemical::Punishment) - Before > 0.001 ? 1 : 0;
			StepsDoingIt += World.FindCreature(Id)->Creature.GetAction() == Action ? 1 : 0;
		}
		SIM_CHECK(StepsDoingIt > 7 * StepsPerSecond);
		return Count;
	};
	const int Toy = static_cast<int>(EObjectKind::Toy);
	const int Fruit = static_cast<int>(EObjectKind::Fruit);

	// Going up to a toy while it starves: a pang every second.
	const int Idling = Pangs(Toy, EAction::Come, false);
	SIM_CHECK(Idling == 7 || Idling == 8);

	// Wandering in search, with no food to see or smell: none.
	SIM_CHECK(Pangs(SimBrain::AnyKind, EAction::Wander, false) == 0);

	// Wandering off while there is fruit in plain view: pangs again.
	SIM_CHECK(Pangs(SimBrain::AnyKind, EAction::Wander, true) >= 5);

	// On its way to the fruit to eat it: none.
	SIM_CHECK(Pangs(Fruit, EAction::Eat, true) == 0);

	// Trying to eat the toy is not going after food.
	SIM_CHECK(Pangs(Toy, EAction::Eat, false) >= 7);
}

SIM_TEST(World_SightAgreesWithTheAngleRightToTheEdge)
{
	// Sight takes a short cut that leaves most angles unworked. It must give
	// the answer the angle gives, for things anywhere and for things right on
	// the edge of what the creature can see.
	FWorld World(95);
	const int Room = AddRoom(World);
	FSimRandom Random(95, 1);
	const double Range = 12.0;
	int Wrong = 0;
	int Seen = 0;
	const int Tries = 60000;
	for (int Try = 0; Try < Tries; ++Try)
	{
		const double Facing = (Random.NextUnit() * 4.0 - 2.0) * Pi;
		const double HalfAngle = Try % 7 == 0 ? Pi * Random.NextUnit() * 1.2 : Pi / 3.0;
		const FVec2 From{Random.NextUnit() * 4.0 - 2.0, Random.NextUnit() * 4.0 - 2.0};
		double Bearing = (Random.NextUnit() * 2.0 - 1.0) * Pi;
		if (Try % 2 == 0)
		{
			// Within a hair of the edge, on one side or the other.
			const double Off = (Random.NextUnit() * 2.0 - 1.0) * (Try % 4 == 0 ? 1e-5 : 1e-9);
			Bearing = Facing + (Try % 8 < 4 ? HalfAngle : -HalfAngle) + Off;
		}
		const double Far = 0.01 + Random.NextUnit() * 7.0;
		const FVec2 To{From.X + Far * std::cos(Bearing), From.Y + Far * std::sin(Bearing)};
		const double Angle = std::remainder(std::atan2(To.Y - From.Y, To.X - From.X) - Facing, 2.0 * Pi);
		const bool bShould = !(std::fabs(Angle) > HalfAngle);
		const bool bSees = World.CanSee(Room, From, Facing, Room, To, Range, HalfAngle);
		Wrong += bSees != bShould ? 1 : 0;
		Seen += bSees ? 1 : 0;
	}
	SIM_CHECK(Wrong == 0);
	SIM_CHECK(Seen > Tries / 5 && Seen < Tries * 4 / 5);
}

SIM_TEST(World_APushedToyGoesAwayFromTheBodyAndOutOfACorner)
{
	for (int Pass = 0; Pass < 2; ++Pass)
	{
		FWorld World(6);
		const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
		const int Room = AddRoom(World);
		const FAreaSetup Setup = World.GetArea(Room).Setup;
		const FVec2 Start = Pass == 0 ? Setup.Centre : FVec2{Setup.Centre.X + Setup.HalfSize.X - 0.3, Setup.Centre.Y + Setup.HalfSize.Y - 0.3};
		const int ToyId = World.AddObject(Types.Toy, Room, Start);
		const int Id = World.AddCreature(CreatureThatWill(SimBrain::NoDrive, EObjectKind::Toy, EAction::Push, 2), Room, FVec2{Start.X - 0.5, Start.Y});
		double Farthest = 0.0;
		int Pushes = 0;
		for (int Step = 0; Step < 30 * StepsPerSecond; ++Step)
		{
			const FVec2 Before = World.FindObject(ToyId)->Position;
			World.Step();
			const FVec2 After = World.FindObject(ToyId)->Position;
			const FWorldCreature& Body = *World.FindCreature(Id);
			Farthest = std::fmax(Farthest, Gap(After, Start));
			if (Gap(Before, After) > 0.45)
			{
				++Pushes;
				// In the middle of the room nothing turns it aside.
				SIM_CHECK(Pass == 1 || Pushes > 3 || Gap(After, Body.Position) > Gap(Before, Body.Position) + 0.45);
			}
		}
		SIM_CHECK(Pushes > 0);
		SIM_CHECK(Farthest > 0.4);
	}
}

SIM_TEST(World_TurnsToWhatItPicksUp)
{
	FWorld World(14);
	const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
	const int Room = AddRoom(World);
	const int ToyId = World.AddObject(Types.Toy, Room, FVec2{0.0, 0.4});
	const int Id = World.AddCreature(CreatureThatWill(SimBrain::NoDrive, EObjectKind::Toy, EAction::Get, 5), Room, FVec2{0.0, 0.0});
	bool bTook = false;
	for (int Step = 0; Step < 20 * StepsPerSecond && !bTook; ++Step)
	{
		World.FindCreature(Id)->Facing = 0.5; // Not quite at it, whatever it did before.
		const FVec2 Lay = World.FindObject(ToyId)->Position;
		World.Step();
		const FWorldCreature& Body = *World.FindCreature(Id);
		bTook = Body.CarryingId == ToyId;
		SIM_CHECK(!bTook || std::cos(Body.Facing - std::atan2(Lay.Y - Body.Position.Y, Lay.X - Body.Position.X)) > 0.999);
	}
	SIM_CHECK(bTook);
}
