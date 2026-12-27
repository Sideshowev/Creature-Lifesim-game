// The caretaker's hand: scratch, slap, carry, point and call
// (scope doc, Step 10: The hand, teaching and player screens).

#include "SimTest.h"
#include "SimClock.h"
#include "SimWorldKit.h"

#include <cmath>
#include <cstddef>

namespace
{
	constexpr int StepsPerSecond = FSimClock::StepsPerSecond;
	constexpr double Pi = 3.14159265358979323846;

	void Run(FWorld& World, double Seconds)
	{
		const int Steps = static_cast<int>(Seconds * StepsPerSecond);
		for (int Step = 0; Step < Steps; ++Step)
		{
			World.Step();
		}
	}

	int AddRoom(FWorld& World, double CentreX = 0.0)
	{
		FAreaSetup Room;
		Room.Centre = FVec2{CentreX, 0.0};
		Room.HalfSize = FVec2{10.0, 10.0};
		return World.AddArea(Room);
	}

	// A creature that knows nothing and never tries anything at random, so a
	// test sees only what it has been taught. It may be born with one lesson.
	FCreatureGenes QuietGenes()
	{
		FCreatureGenes Genes;
		Genes.Brain.ExploreBase = 0.0;
		Genes.Brain.ExploreWhenBored = 0.0;
		Genes.Brain.ExploreWhenYoung = 0.0;
		Genes.Brain.ScoreNoise = 0.0;   // With nothing to choose between, it rests.
		return Genes;
	}

	FCreatureGenes BornKnowing(EObjectKind Kind, EAction Action)
	{
		FCreatureGenes Genes = QuietGenes();
		FInstinct Instinct;
		Instinct.Drive = SimBrain::NoDrive;
		Instinct.Kind = static_cast<int>(Kind);
		Instinct.Action = Action;
		Instinct.Strength = 0.75;
		Genes.Instincts.Add(Instinct);
		return Genes;
	}

	// A hungry creature's eye is drawn to fruit, as every starter's is.
	FCreatureGenes HungryFor(FCreatureGenes Genes)
	{
		FAttentionInstinct Pull;
		Pull.Drive = EDrive::Hunger;
		Pull.Kind = EObjectKind::Fruit;
		Genes.Instincts.Add(Pull);
		return Genes;
	}

	void MakeHungry(FWorld& World, int Id)
	{
		FChemistry& Chemistry = World.FindCreature(Id)->Creature.GetChemistry();
		Chemistry.Set(EChemical::Energy, 0.2);
		Chemistry.Set(EChemical::StoredFood, 0.0);
		Chemistry.Set(EChemical::Hunger, 0.8);
	}

	int AddCreatureFacing(FWorld& World, const FCreatureGenes& Genes, int Room, FVec2 Where, double Facing)
	{
		const int Id = World.AddCreature(FCreature(Genes, 99, 1), Room, Where);
		World.FindCreature(Id)->Facing = Facing;
		return Id;
	}

	const FSensedKind& Sees(const FWorld& World, int Id, EObjectKind Kind)
	{
		return World.FindCreature(Id)->Sensed[static_cast<std::size_t>(Kind)];
	}

	double Gap(FVec2 A, FVec2 B)
	{
		return std::sqrt((A.X - B.X) * (A.X - B.X) + (A.Y - B.Y) * (A.Y - B.Y));
	}

	// Keeps the hand just beside a creature, where it can touch it.
	void HandBeside(FWorld& World, int Id)
	{
		const FWorldCreature& Body = *World.FindCreature(Id);
		World.MoveHand(Body.Area, FVec2{Body.Position.X, Body.Position.Y + 0.5});
	}
}

SIM_TEST(Hand_IsKnownOnlyWhenInView)
{
	FWorld World(41);
	const int Room = AddRoom(World);
	const int Id = AddCreatureFacing(World, QuietGenes(), Room, FVec2{0.0, 0.0}, 0.0);

	// No hand in the world.
	Run(World, 1.0);
	SIM_CHECK(Sees(World, Id, EObjectKind::Hand).Nearness == 0.0);

	// Behind the creature: it does not know.
	SIM_CHECK(World.MoveHand(Room, FVec2{-4.0, 0.0}));
	Run(World, 1.0);
	SIM_CHECK(Sees(World, Id, EObjectKind::Hand).Nearness == 0.0);

	// In front: it sees it.
	World.MoveHand(Room, FVec2{4.0, 0.0});
	Run(World, 1.0);
	SIM_CHECK(Sees(World, Id, EObjectKind::Hand).Nearness > 0.5);
	SIM_CHECK(Sees(World, Id, EObjectKind::Hand).bHand);
	SIM_CHECK(World.FindCreature(Id)->Creature.GetFocusKind() == static_cast<int>(EObjectKind::Hand));

	// Taken away again.
	World.HideHand();
	Run(World, 1.0);
	SIM_CHECK(Sees(World, Id, EObjectKind::Hand).Nearness == 0.0);
	SIM_CHECK(World.MoveHand(7, FVec2{0.0, 0.0}) == false);   // No such area.
}

SIM_TEST(Hand_AHatchlingIsDrawnToIt)
{
	FWorld World(42);
	const int Room = AddRoom(World);
	const int Id = World.AddCreature(SimGenome::MakeStarter(0), ESex::Female, Room, FVec2{0.0, 0.0});
	World.FindCreature(Id)->Facing = 0.0;
	World.MoveHand(Room, FVec2{6.0, 0.0});

	double Nearest = 100.0;
	for (int Step = 0; Step < 60 * StepsPerSecond; ++Step)
	{
		World.Step();
		const double Far = Gap(World.FindCreature(Id)->Position, World.GetHand().Position);
		Nearest = Far < Nearest ? Far : Nearest;
	}
	SIM_CHECK(Nearest < 1.5);
}

SIM_TEST(Hand_AScratchRewardsAndCannotBePiledOn)
{
	FWorld World(43);
	const int Room = AddRoom(World);
	const int Id = AddCreatureFacing(World, QuietGenes(), Room, FVec2{0.0, 0.0}, 0.0);
	FChemistry& Chemistry = World.FindCreature(Id)->Creature.GetChemistry();
	Chemistry.Set(EChemical::Boredom, 0.5);

	// Too far away, and with no hand at all.
	SIM_CHECK(World.Scratch(Id) == false);
	World.MoveHand(Room, FVec2{5.0, 0.0});
	SIM_CHECK(World.Scratch(Id) == false);
	SIM_CHECK(World.Scratch(99) == false);

	HandBeside(World, Id);
	SIM_CHECK(World.Scratch(Id));
	SIM_CHECK(std::fabs(Chemistry.Get(EChemical::Reward) - 0.6) < 0.01);
	SIM_CHECK(Chemistry.Get(EChemical::Boredom) < 0.46);
	SIM_CHECK(Chemistry.Get(EChemical::Punishment) == 0.0);

	// Straight after: nothing more.
	World.Step();
	SIM_CHECK(World.Scratch(Id) == false);
	SIM_CHECK(World.Slap(Id) == false);
	SIM_CHECK(World.FindCreature(Id)->TimesScratched == 1);

	// A little later it counts again.
	Run(World, 2.0);
	HandBeside(World, Id);
	SIM_CHECK(World.Scratch(Id));
	SIM_CHECK(World.FindCreature(Id)->TimesScratched == 2);
}

SIM_TEST(Hand_ASlapPunishesAndHurtsALittle)
{
	FWorld World(44);
	const int Room = AddRoom(World);
	const int Id = AddCreatureFacing(World, QuietGenes(), Room, FVec2{0.0, 0.0}, 0.0);
	HandBeside(World, Id);
	SIM_CHECK(World.Slap(Id));
	World.Step();

	const FChemistry& Chemistry = World.FindCreature(Id)->Creature.GetChemistry();
	SIM_CHECK(Chemistry.Get(EChemical::Punishment) > 0.55);
	SIM_CHECK(Chemistry.GetDrive(EDrive::Pain) > 0.1);
	SIM_CHECK(Chemistry.GetDrive(EDrive::Pain) < 0.2);
	SIM_CHECK(Chemistry.GetDrive(EDrive::Fear) > 0.03);
	SIM_CHECK(Chemistry.Get(EChemical::Health) == 1.0);   // A slap never harms.
	SIM_CHECK(Chemistry.Get(EChemical::Reward) == 0.0);
	SIM_CHECK(World.FindCreature(Id)->TimesSlapped == 1);
}

SIM_TEST(Hand_ScratchingTeachesAndSlappingUnteaches)
{
	// A creature that knows nothing, with the hand always beside it. It tries
	// one thing after another. Whenever it speaks, the hand scratches it. It
	// comes to speak to the hand.
	FWorld World(45);
	const int Room = AddRoom(World);
	FCreatureGenes Blank;
	const int Pupil = AddCreatureFacing(World, Blank, Room, FVec2{0.0, 0.0}, 0.0);
	const auto SpeakLink = [&World, Pupil]()
	{
		return World.FindCreature(Pupil)->Creature.GetBrain().GetLink(SimBrain::NoDrive, static_cast<int>(EObjectKind::Hand), EAction::Speak);
	};
	SIM_CHECK(SpeakLink() == 0.0);
	int SpokeAtLast = 0;
	for (int Step = 0; Step < 300 * StepsPerSecond; ++Step)
	{
		HandBeside(World, Pupil);
		World.Step();
		FWorldCreature& Body = *World.FindCreature(Pupil);
		// Kept awake and unbothered, so the lesson is the only thing going on.
		Body.Creature.GetChemistry().Set(EChemical::Tiredness, 0.0);
		Body.Creature.GetChemistry().Set(EChemical::Boredom, 0.0);
		if (Body.Creature.DecidedThisStep() && Body.Creature.GetAction() == EAction::Speak
			&& Body.Creature.GetFocusKind() == static_cast<int>(EObjectKind::Hand))
		{
			HandBeside(World, Pupil);
			World.Scratch(Pupil);
			SpokeAtLast += Step >= 240 * StepsPerSecond ? 1 : 0;
		}
	}
	SIM_CHECK(World.FindCreature(Pupil)->TimesScratched > 10);
	SIM_CHECK(SpeakLink() > 0.3);
	// By the last minute it speaks at more than half of its 240 decisions. By chance it would be 20.
	SIM_CHECK(SpokeAtLast > 120);

	// Another is born believing that hitting toys is good. Whenever it hits
	// one, the hand slaps it. It stops.
	FWorld Second(46);
	const SimWorldKit::FStandardTypes Things = SimWorldKit::AddStandardTypes(Second);
	const int Yard = AddRoom(Second);
	Second.AddObject(Things.Toy, Yard, FVec2{1.0, 0.0});
	const int Rough = AddCreatureFacing(Second, BornKnowing(EObjectKind::Toy, EAction::Hit), Yard, FVec2{0.0, 0.0}, 0.0);
	const auto HitLink = [&Second, Rough]()
	{
		return Second.FindCreature(Rough)->Creature.GetBrain().GetLink(SimBrain::NoDrive, static_cast<int>(EObjectKind::Toy), EAction::Hit);
	};
	SIM_CHECK(HitLink() == 0.75);
	double LowestLink = 1.0;
	for (int Step = 0; Step < 120 * StepsPerSecond; ++Step)
	{
		Second.Step();
		LowestLink = HitLink() < LowestLink ? HitLink() : LowestLink;
		FWorldCreature& Body = *Second.FindCreature(Rough);
		Body.Creature.GetChemistry().Set(EChemical::Tiredness, 0.0);
		Body.Creature.GetChemistry().Set(EChemical::Boredom, 0.0);
		if (Body.Creature.DecidedThisStep() && Body.Creature.GetAction() == EAction::Hit)
		{
			HandBeside(Second, Rough);
			Second.Slap(Rough);
			Second.HideHand();
		}
	}
	// A few slaps are enough. Left alone it would have hit the toy the whole
	// two minutes, and been slapped about sixty times.
	SIM_CHECK(Second.FindCreature(Rough)->TimesSlapped >= 2);
	SIM_CHECK(Second.FindCreature(Rough)->TimesSlapped < 20);
	SIM_CHECK(LowestLink < 0.2);
	SIM_CHECK(Second.FindCreature(Rough)->Creature.GetChemistry().Get(EChemical::Health) == 1.0);
}

SIM_TEST(Hand_CarriesLooseThingsAndNothingElse)
{
	FWorld World(47);
	const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
	const int Room = AddRoom(World);
	const int Fruit = World.AddObject(Types.Fruit, Room, FVec2{0.0, 0.0});
	const int Toy = World.AddObject(Types.Toy, Room, FVec2{0.5, 0.0});
	const int Bed = World.AddObject(Types.Bed, Room, FVec2{0.0, 1.0});
	const int Id = AddCreatureFacing(World, QuietGenes(), Room, FVec2{0.5, 0.5}, 0.0);

	SIM_CHECK(World.PickUp(Fruit) == false);           // No hand yet.
	World.MoveHand(Room, FVec2{0.2, 0.2});
	SIM_CHECK(World.PickUp(Bed) == false);             // Not loose.
	SIM_CHECK(World.PickUp(12345) == false);
	SIM_CHECK(World.PickUp(Fruit));
	SIM_CHECK(World.GetHand().CarryingId == Fruit);
	SIM_CHECK(World.PickUp(Toy) == false);             // One thing at a time.
	SIM_CHECK(World.Scratch(Id) == false);             // A hand that is carrying cannot scratch,
	SIM_CHECK(World.Slap(Id) == false);                // or slap,
	SIM_CHECK(World.PointAtObject(Toy) == false);      // or point.

	// What it carries goes with it, into another area too.
	const int Next = AddRoom(World, 20.0);
	World.MoveHand(Next, FVec2{18.0, 3.0});
	SIM_CHECK(World.FindObject(Fruit)->Area == Next);
	SIM_CHECK(World.FindObject(Fruit)->Position.X == 18.0 && World.FindObject(Fruit)->Position.Y == 3.0);
	SIM_CHECK(World.PutDown());
	SIM_CHECK(World.GetHand().CarryingId == SimWorld::NoObject);
	SIM_CHECK(World.PutDown() == false);
	World.MoveHand(Next, FVec2{25.0, -5.0});
	SIM_CHECK(World.FindObject(Fruit)->Position.X == 18.0);   // It stays where it was put.
	SIM_CHECK(World.PickUp(Fruit) == false);                   // Too far to reach now.

	// Taking the hand out of the world puts down what it holds.
	World.MoveHand(Room, FVec2{0.5, 0.0});
	SIM_CHECK(World.PickUp(Toy));
	World.HideHand();
	SIM_CHECK(World.GetHand().CarryingId == SimWorld::NoObject);
	SIM_CHECK(World.FindObject(Toy)->bInHand == false);
}

SIM_TEST(Hand_ACreatureCanEatFromItButNotTakeFromIt)
{
	FWorld World(48);
	const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
	const int Room = AddRoom(World);
	const int Fruit = World.AddObject(Types.Fruit, Room, FVec2{3.0, 0.0});
	World.MoveHand(Room, FVec2{3.0, 0.0});
	SIM_CHECK(World.PickUp(Fruit));

	// Born knowing to pick fruit up. It walks to the fruit in the hand and cannot have it.
	const int Grabber = AddCreatureFacing(World, HungryFor(BornKnowing(EObjectKind::Fruit, EAction::Get)), Room, FVec2{0.0, 0.0}, 0.0);
	MakeHungry(World, Grabber);
	Run(World, 15.0);
	SIM_CHECK(World.FindCreature(Grabber)->CarryingId == SimWorld::NoObject);
	SIM_CHECK(World.GetHand().CarryingId == Fruit);
	SIM_CHECK(Gap(World.FindCreature(Grabber)->Position, World.GetHand().Position) < 1.5);

	// Born knowing to eat fruit. It eats from the hand until the fruit is gone.
	FWorld Second(49);
	const SimWorldKit::FStandardTypes Things = SimWorldKit::AddStandardTypes(Second);
	const int Yard = AddRoom(Second);
	const int Snack = Second.AddObject(Things.Fruit, Yard, FVec2{3.0, 0.0});
	Second.MoveHand(Yard, FVec2{3.0, 0.0});
	SIM_CHECK(Second.PickUp(Snack));
	const int Eater = AddCreatureFacing(Second, HungryFor(BornKnowing(EObjectKind::Fruit, EAction::Eat)), Yard, FVec2{0.0, 0.0}, 0.0);
	MakeHungry(Second, Eater);
	Run(Second, 30.0);
	SIM_CHECK(Second.FindCreature(Eater)->BitesEaten == 5);
	SIM_CHECK(Second.FindObject(Snack) == nullptr);
	SIM_CHECK(Second.GetHand().CarryingId == SimWorld::NoObject);
}

SIM_TEST(Hand_PointingShowsACreatureOneThing)
{
	FWorld World(50);
	const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
	const int Room = AddRoom(World);
	const int NearToy = World.AddObject(Types.Toy, Room, FVec2{2.0, -1.0});
	const int FarToy = World.AddObject(Types.Toy, Room, FVec2{7.0, 2.0});
	World.AddObject(Types.Bed, Room, FVec2{1.5, 1.5});
	const int Id = AddCreatureFacing(World, QuietGenes(), Room, FVec2{0.0, 0.0}, 0.0);

	// By itself it looks at the nearest thing, and the toy it knows of is the near one.
	Run(World, 2.0);
	SIM_CHECK(Sees(World, Id, EObjectKind::Toy).ObjectId == NearToy);
	SIM_CHECK(World.FindCreature(Id)->Creature.GetFocusKind() == static_cast<int>(EObjectKind::Bed));

	// The hand goes to the far toy and points at it. Now that toy is the one, and it looks at toys.
	SIM_CHECK(World.PointAtObject(FarToy) == false);   // The hand is not there yet.
	World.MoveHand(Room, FVec2{7.0, 2.5});
	SIM_CHECK(World.PointAtObject(FarToy));
	Run(World, 2.0);
	SIM_CHECK(Sees(World, Id, EObjectKind::Toy).ObjectId == FarToy);
	SIM_CHECK(World.FindCreature(Id)->PointedKind == static_cast<int>(EObjectKind::Toy));
	SIM_CHECK(World.FindCreature(Id)->Creature.GetFocusKind() == static_cast<int>(EObjectKind::Toy));

	// A creature that cannot see the hand is shown nothing.
	const int Away = AddCreatureFacing(World, QuietGenes(), Room, FVec2{0.0, -3.0}, Pi);
	Run(World, 1.0);
	SIM_CHECK(World.FindCreature(Away)->PointedKind == -1);

	// Pointing ends when the hand moves away.
	World.MoveHand(Room, FVec2{-5.0, 5.0});
	Run(World, 1.0);
	SIM_CHECK(World.GetHand().PointingAtObjectId == SimWorld::NoObject);
	SIM_CHECK(World.FindCreature(Id)->PointedKind == -1);
	SIM_CHECK(Sees(World, Id, EObjectKind::Toy).ObjectId == NearToy);
}

SIM_TEST(Hand_ACalledCreatureKnowsWhereTheHandIs)
{
	FWorld World(51);
	const int Room = AddRoom(World);
	// A hatchling, facing away from the hand.
	const int Id = World.AddCreature(SimGenome::MakeStarter(0), ESex::Male, Room, FVec2{0.0, 0.0});
	World.FindCreature(Id)->Facing = Pi;
	World.MoveHand(Room, FVec2{8.0, 0.0});
	World.Step();
	SIM_CHECK(Sees(World, Id, EObjectKind::Hand).Nearness == 0.0);

	SIM_CHECK(World.Call(Id));
	World.Step();
	SIM_CHECK(Sees(World, Id, EObjectKind::Hand).Nearness > 0.0);
	World.Step();
	SIM_CHECK(World.FindCreature(Id)->Creature.GetFocusKind() == static_cast<int>(EObjectKind::Hand)
		|| World.FindCreature(Id)->Creature.DecidedThisStep() == false);

	// It turns and comes: its born liking for the hand does the rest.
	double Nearest = 100.0;
	for (int Step = 0; Step < 40 * StepsPerSecond; ++Step)
	{
		World.Step();
		const double Far = Gap(World.FindCreature(Id)->Position, World.GetHand().Position);
		Nearest = Far < Nearest ? Far : Nearest;
	}
	SIM_CHECK(Nearest < 4.0);

	// Too far away to hear.
	const int Other = World.AddCreature(SimGenome::MakeStarter(1), ESex::Male, Room, FVec2{-9.0, -9.0});
	World.MoveHand(Room, FVec2{9.0, 9.0});
	SIM_CHECK(World.Call(Other) == false);
	World.HideHand();
	SIM_CHECK(World.Call(Id) == false);
}

SIM_TEST(Hand_CannotReachThroughAWall)
{
	FWorld World(52);
	const int West = AddRoom(World, 0.0);
	const int East = AddRoom(World, 20.0);
	World.LinkAreas(West, East, FVec2{10.0, 0.0}, 1.0, true);   // A doorway at the middle of the wall.
	const int Id = AddCreatureFacing(World, QuietGenes(), East, FVec2{10.3, 6.0}, 0.0);

	// Half a metre away, with the wall between.
	World.MoveHand(West, FVec2{9.8, 6.0});
	SIM_CHECK(World.Scratch(Id) == false);
	SIM_CHECK(World.Slap(Id) == false);

	// Through the doorway it can.
	World.FindCreature(Id)->Position = FVec2{10.3, 0.0};
	World.MoveHand(West, FVec2{9.8, 0.0});
	SIM_CHECK(World.Scratch(Id));
}
