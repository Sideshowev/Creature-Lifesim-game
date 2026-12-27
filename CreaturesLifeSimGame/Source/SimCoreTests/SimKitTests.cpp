// The caretaker's tools and kit (scope doc, Step 10: Caretaker tools).

#include "SimTest.h"
#include "SimClock.h"
#include "SimInspect.h"
#include "SimWorldKit.h"

#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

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

	std::size_t At(ETool Tool)
	{
		return static_cast<std::size_t>(Tool);
	}

	// A creature that knows nothing and never tries anything at random. It may be born with one lesson.
	FCreatureGenes QuietGenes()
	{
		FCreatureGenes Genes;
		Genes.Brain.ExploreBase = 0.0;
		Genes.Brain.ExploreWhenBored = 0.0;
		Genes.Brain.ExploreWhenYoung = 0.0;
		Genes.Brain.ScoreNoise = 0.0;
		return Genes;
	}

	FCreatureGenes BornKnowing(int Drive, EObjectKind Kind, EAction Action)
	{
		FCreatureGenes Genes = QuietGenes();
		FInstinct Instinct;
		Instinct.Drive = Drive;
		Instinct.Kind = static_cast<int>(Kind);
		Instinct.Action = Action;
		Instinct.Strength = 0.75;
		Genes.Instincts.Add(Instinct);
		return Genes;
	}

	int AddCreatureFacing(FWorld& World, const FCreatureGenes& Genes, int Area, FVec2 Where, double Facing, std::uint64_t Stream = 1)
	{
		const int Id = World.AddCreature(FCreature(Genes, 99, Stream), Area, Where);
		World.FindCreature(Id)->Facing = Facing;
		return Id;
	}

	double Gap(FVec2 A, FVec2 B)
	{
		return std::sqrt((A.X - B.X) * (A.X - B.X) + (A.Y - B.Y) * (A.Y - B.Y));
	}

	int CountEvents(const FWorld& World, EWorldEvent Type)
	{
		int Found = 0;
		for (int Index = 0; Index < World.GetEventCount(); ++Index)
		{
			Found += World.GetEventAt(Index).Type == Type ? 1 : 0;
		}
		return Found;
	}

	int CountObjectsOfType(const FWorld& World, int Type)
	{
		int Found = 0;
		for (int Index = 0; Index < World.GetObjectCount(); ++Index)
		{
			Found += !World.GetObjectAt(Index).bRemoved && World.GetObjectAt(Index).Type == Type ? 1 : 0;
		}
		return Found;
	}
}

SIM_TEST(Kit_AToolIsFoundByPickingItUp)
{
	FWorld World(301);
	const SimWorldKit::FTestValley Valley = SimWorldKit::BuildTestValley(World);
	const SimWorldKit::FToolTypes Types = SimWorldKit::AddToolTypes(World);
	const SimWorldKit::FPlacedTools Placed = SimWorldKit::PlaceTools(World, Valley, Types);

	// The caretaker starts with the bare hand.
	SIM_CHECK(World.CountTools() == 0);
	SIM_CHECK(!World.HasTool(ETool::HealthScanner) && !World.HasTool(ETool::None));

	// Six tools lie about, the plainest in the Cradle. The seventh is in its case.
	const int Scanner = Placed.Object[At(ETool::HealthScanner)];
	SIM_CHECK(Scanner != SimWorld::NoObject && World.FindObject(Scanner)->Area == Valley.Cradle);
	SIM_CHECK(World.FindObject(Placed.Object[At(ETool::ChemScanner)])->Area == Valley.Tangle);
	SIM_CHECK(Placed.Object[At(ETool::BrainScanner)] == SimWorld::NoObject && Placed.CaseId != SimWorld::NoObject);

	// Out of reach, the hand cannot take it.
	World.MoveHand(Valley.Cradle, FVec2{4.0, 4.0});
	SIM_CHECK(!World.PickUp(Scanner));
	SIM_CHECK(World.CountTools() == 0);

	// Picked up, it leaves the world and stays in the kit. The hand is left free.
	World.MoveHand(Valley.Cradle, World.FindObject(Scanner)->Position);
	SIM_CHECK(World.PickUp(Scanner));
	SIM_CHECK(World.HasTool(ETool::HealthScanner) && World.CountTools() == 1);
	SIM_CHECK(World.GetHand().CarryingId == SimWorld::NoObject);
	Run(World, 1.0);
	SIM_CHECK(World.FindObject(Scanner) == nullptr || World.FindObject(Scanner)->bRemoved);
	SIM_CHECK(CountEvents(World, EWorldEvent::ToolFound) == 1);
	SIM_CHECK(!World.PickUp(Scanner));

	// The kit is saved with the world.
	std::vector<std::uint8_t> Saved;
	World.Save(Saved);
	FWorld Loaded(1);
	SIM_CHECK(Loaded.Load(Saved.data(), Saved.size()) == ELoadResult::Ok);
	SIM_CHECK(Loaded.HasTool(ETool::HealthScanner) && Loaded.CountTools() == 1);
	SIM_CHECK(!Loaded.HasTool(ETool::DriveScanner));
}

SIM_TEST(Kit_EachToolShowsTheCaretakerMore)
{
	FWorld World(302);
	const SimWorldKit::FTestValley Valley = SimWorldKit::BuildTestValley(World);
	const int Mother = World.AddCreature(SimGenome::MakeStarter(0), ESex::Female, Valley.Cradle, FVec2{0.0, 0.0});
	World.SetName(Mother, "Mossy");
	World.FindCreature(Mother)->Creature.GetChemistry().Set(EChemical::Hunger, 0.7);
	for (int Lesson = 0; Lesson < 14; ++Lesson)
	{
		FHearingContext Context;
		Context.FocusKind = static_cast<int>(EObjectKind::Toy);
		Context.Action = 1 + Lesson % 4;
		World.FindCreature(Mother)->Creature.GetWords().Hear("toy", Context, FWordRules());
	}

	// With the bare hand: its name, stage and sex, and where it is. Nothing else.
	FCaretakerCard Card;
	SIM_CHECK(SimInspect::ReadCaretakerCard(World, Mother, Card));
	SIM_CHECK(std::string(Card.Name.data()) == "Mossy" && Card.Sex == ESex::Female && Card.Stage == ELifeStage::Baby);
	SIM_CHECK(Card.Area == Valley.Cradle);
	SIM_CHECK(!Card.bHasHealth && Card.Health == 0.0 && Card.AgeHours == 0.0);
	SIM_CHECK(!Card.bHasDrives && Card.Drives[static_cast<std::size_t>(EDrive::Hunger)] == 0.0);
	SIM_CHECK(!Card.bHasFamily && !Card.bHasWords && Card.WordsKnown == 0);
	FWordLine Lines[4];
	FDecisionLine Decision;
	SIM_CHECK(SimInspect::ReadCaretakerWords(World, Mother, Lines, 4) == -1);
	SIM_CHECK(!SimInspect::ReadCaretakerDecision(World, Mother, Decision));
	SIM_CHECK(SimInspect::ReadCaretakerChemical(World, Mother, EChemical::Health) == -1.0);

	// Each tool adds its part and no other.
	World.GiveTool(ETool::HealthScanner);
	SIM_CHECK(SimInspect::ReadCaretakerCard(World, Mother, Card));
	SIM_CHECK(Card.bHasHealth && Card.Health > 0.9 && !Card.bHasDrives);

	World.GiveTool(ETool::DriveScanner);
	SIM_CHECK(SimInspect::ReadCaretakerCard(World, Mother, Card));
	SIM_CHECK(Card.bHasDrives && Card.Drives[static_cast<std::size_t>(EDrive::Hunger)] > 0.6 && !Card.bHasWords);

	World.GiveTool(ETool::WordLog);
	SIM_CHECK(SimInspect::ReadCaretakerCard(World, Mother, Card));
	SIM_CHECK(Card.bHasWords && Card.WordsKnown == 1);
	SIM_CHECK(SimInspect::ReadCaretakerWords(World, Mother, Lines, 4) == 1 && Lines[0].Meaning == EWordMeaning::Kind);

	World.GiveTool(ETool::FamilyLog);
	SIM_CHECK(SimInspect::ReadCaretakerCard(World, Mother, Card) && Card.bHasFamily);

	SIM_CHECK(!SimInspect::ReadCaretakerDecision(World, Mother, Decision));
	World.GiveTool(ETool::BrainScanner);
	SIM_CHECK(SimInspect::ReadCaretakerDecision(World, Mother, Decision));

	World.GiveTool(ETool::ChemScanner);
	SIM_CHECK(SimInspect::ReadCaretakerChemical(World, Mother, EChemical::Health) > 0.9);
	SIM_CHECK(World.CountTools() == 6 && !World.HasTool(ETool::Beacon));

	// No such creature: nothing to show.
	SIM_CHECK(!SimInspect::ReadCaretakerCard(World, 999, Card));
}

SIM_TEST(Kit_TheCaretakerKnowsOnlyTheWordsItHasHeard)
{
	// A weak, hungry creature, which calls out its hunger every fifteen seconds, and has a word for it.
	FWorld World(303);
	SimWorldKit::AddStandardTypes(World);
	FAreaSetup Long;
	Long.HalfSize = FVec2{30.0, 5.0};
	const int Room = World.AddArea(Long);
	const int Id = AddCreatureFacing(World, QuietGenes(), Room, FVec2{-20.0, 0.0}, 0.0);
	FWordMemory& Words = World.FindCreature(Id)->Creature.GetWords();
	for (int Lesson = 0; Lesson < 14; ++Lesson)
	{
		FHearingContext Context;
		Context.FocusKind = Lesson % 3 == 0 ? static_cast<int>(EObjectKind::Toy) : static_cast<int>(EObjectKind::Bed);
		Context.Action = Lesson % 4;
		Context.Drive = static_cast<int>(EDrive::Hunger);
		Words.Hear("hungry", Context, FWordRules());
	}
	const auto SpeakFor = [&World, Id](double Seconds)
	{
		const int Before = World.FindCreature(Id)->TimesSpoken;
		for (int Step = 0; Step < static_cast<int>(Seconds * StepsPerSecond); ++Step)
		{
			World.FindCreature(Id)->Creature.GetChemistry().Set(EChemical::Hunger, 0.7);
			World.FindCreature(Id)->Creature.GetChemistry().Set(EChemical::Health, 0.01);
			World.FindCreature(Id)->Creature.GetChemistry().Set(EChemical::Energy, 0.5);
			World.Step();
		}
		return World.FindCreature(Id)->TimesSpoken - Before;
	};

	// It says the word with the hand far off: the caretaker has not heard it.
	World.MoveHand(Room, FVec2{20.0, 0.0});
	SIM_CHECK(SpeakFor(40.0) >= 2);
	FCaretakerCard Card;
	FWordText Heard[4];
	SIM_CHECK(SimInspect::ReadCaretakerCard(World, Id, Card) && Card.WordsHeard == 0);
	SIM_CHECK(SimInspect::ReadWordsHeard(World, Id, Heard, 4) == 0);

	// With the hand close by, the caretaker hears it. No tool is needed for that.
	World.MoveHand(Room, FVec2{World.FindCreature(Id)->Position.X + 5.0, 0.0});
	SIM_CHECK(SpeakFor(40.0) >= 2);
	SIM_CHECK(SimInspect::ReadCaretakerCard(World, Id, Card) && Card.WordsHeard == 1);
	SIM_CHECK(SimInspect::ReadWordsHeard(World, Id, Heard, 4) == 1 && std::string(Heard[0].data()) == "hungry");
	SIM_CHECK(World.CountTools() == 0);
}

SIM_TEST(Kit_TheCaseTakesTheHandAndACreatureTogether)
{
	FWorld World(304);
	const SimWorldKit::FTestValley Valley = SimWorldKit::BuildTestValley(World);
	const SimWorldKit::FToolTypes Types = SimWorldKit::AddToolTypes(World);
	const SimWorldKit::FPlacedTools Placed = SimWorldKit::PlaceTools(World, Valley, Types);
	const int BrainScannerType = Types.Tool[At(ETool::BrainScanner)];
	const FVec2 CaseAt = World.FindObject(Placed.CaseId)->Position;

	// The hand alone can do nothing with the case.
	World.MoveHand(Valley.Tangle, CaseAt);
	SIM_CHECK(!World.PickUp(Placed.CaseId));
	Run(World, 5.0);
	SIM_CHECK(CountObjectsOfType(World, BrainScannerType) == 0);

	// A creature that pushes levers, with the hand away: it pushes and nothing comes of it.
	const int Id = AddCreatureFacing(World, BornKnowing(SimBrain::NoDrive, EObjectKind::Switch, EAction::Push),
		Valley.Tangle, FVec2{CaseAt.X - 3.0, CaseAt.Y}, 0.0);
	World.MoveHand(Valley.Tangle, FVec2{CaseAt.X - 8.0, CaseAt.Y + 6.0});
	int StepsPushing = 0;
	for (int Step = 0; Step < 30 * StepsPerSecond; ++Step)
	{
		World.Step();
		StepsPushing += World.FindCreature(Id)->Creature.GetAction() == EAction::Push ? 1 : 0;
	}
	SIM_CHECK(StepsPushing > 10 * StepsPerSecond);
	SIM_CHECK(CountObjectsOfType(World, BrainScannerType) == 0 && World.FindObject(Placed.CaseId)->TimesGiven == 0);

	// With the hand at the case, its fourth push in a row opens it: the brain scanner drops out, once.
	World.MoveHand(Valley.Tangle, FVec2{CaseAt.X, CaseAt.Y + 0.5});
	int MostInARow = 0;
	for (int Step = 0; Step < 60 * StepsPerSecond && World.FindObject(Placed.CaseId)->TimesGiven == 0; ++Step)
	{
		World.Step();
		const int InARow = World.FindObject(Placed.CaseId)->PushesSoFar;
		MostInARow = InARow > MostInARow ? InARow : MostInARow;
	}
	SIM_CHECK(MostInARow == 3);
	Run(World, 2.0);
	SIM_CHECK(CountObjectsOfType(World, BrainScannerType) == 1);
	Run(World, 30.0);
	SIM_CHECK(CountObjectsOfType(World, BrainScannerType) == 1);
	SIM_CHECK(World.FindObject(Placed.CaseId)->TimesGiven == 1);

	// The creature cannot carry the tool off. The caretaker picks it up like any other.
	int Scanner = SimWorld::NoObject;
	for (int Index = 0; Index < World.GetObjectCount(); ++Index)
	{
		if (!World.GetObjectAt(Index).bRemoved && World.GetObjectAt(Index).Type == BrainScannerType)
		{
			Scanner = World.GetObjectAt(Index).Id;
		}
	}
	SIM_CHECK(Scanner != SimWorld::NoObject);
	SIM_CHECK(Scanner != SimWorld::NoObject && World.FindObject(Scanner)->CarriedById == SimWorld::NoCreature);
	World.MoveHand(Valley.Tangle, World.FindObject(Scanner)->Position);
	SIM_CHECK(World.PickUp(Scanner));
	SIM_CHECK(World.HasTool(ETool::BrainScanner));
}

SIM_TEST(Kit_ACreatureCannotMoveATool)
{
	FWorld World(307);
	SimWorldKit::AddStandardTypes(World);
	const SimWorldKit::FToolTypes Types = SimWorldKit::AddToolTypes(World);
	FAreaSetup Setup;
	Setup.HalfSize = FVec2{10.0, 10.0};
	const int Room = World.AddArea(Setup);
	const int Tool = World.AddObject(Types.Tool[At(ETool::WordLog)], Room, FVec2{2.0, 0.0});

	// One born to pick gadgets up, one born to push them.
	const int Taker = AddCreatureFacing(World, BornKnowing(SimBrain::NoDrive, EObjectKind::Gadget, EAction::Get), Room, FVec2{0.0, 0.0}, 0.0, 1);
	const int Pusher = AddCreatureFacing(World, BornKnowing(SimBrain::NoDrive, EObjectKind::Gadget, EAction::Push), Room, FVec2{4.0, 0.0}, Pi, 2);
	Run(World, 30.0);
	SIM_CHECK(World.FindCreature(Taker)->CarryingId == SimWorld::NoObject);
	SIM_CHECK(World.FindObject(Tool)->CarriedById == SimWorld::NoCreature);
	SIM_CHECK(Gap(World.FindObject(Tool)->Position, FVec2{2.0, 0.0}) < 1e-9);
	SIM_CHECK(World.FindCreature(Pusher) != nullptr);

	// The hand takes it all the same.
	World.MoveHand(Room, FVec2{2.0, 0.0});
	SIM_CHECK(World.PickUp(Tool) && World.HasTool(ETool::WordLog));
}

SIM_TEST(Kit_TheBeaconCarriesFurtherThanWords)
{
	FWorld World(305);
	SimWorldKit::AddStandardTypes(World);
	FAreaSetup Long;
	Long.HalfSize = FVec2{60.0, 5.0};
	const int Room = World.AddArea(Long);
	FAreaSetup Side;
	Side.Centre = FVec2{0.0, 20.0};
	Side.HalfSize = FVec2{5.0, 5.0};
	const int Shut = World.AddArea(Side);   // Not joined to the long room.

	// All looking away from the hand.
	const int Near = AddCreatureFacing(World, QuietGenes(), Room, FVec2{5.0, 0.0}, 0.0, 1);
	const int Far = AddCreatureFacing(World, QuietGenes(), Room, FVec2{35.0, 0.0}, 0.0, 2);
	const int TooFar = AddCreatureFacing(World, QuietGenes(), Room, FVec2{50.0, 0.0}, 0.0, 3);
	const int Walled = AddCreatureFacing(World, QuietGenes(), Shut, FVec2{0.0, 20.0}, Pi / 2.0, 4);
	World.MoveHand(Room, FVec2{0.0, 0.0});
	Run(World, 1.0);
	const auto Heard = [&World](int Id)
	{
		const FWordMemory& Words = World.FindCreature(Id)->Creature.GetWords();
		const int Word = Words.FindWord(SimWorld::BeaconWord);
		return Word >= 0 ? Words.GetWord(Word).TimesHeard : 0;
	};
	const auto KnowsWhereTheHandIs = [&World](int Id)
	{
		return World.FindCreature(Id)->Sensed[static_cast<std::size_t>(EObjectKind::Hand)].Nearness > 0.0;
	};

	// Without the tool there is no beacon to sound.
	SIM_CHECK(World.SoundBeacon() == -1);
	SIM_CHECK(Heard(Near) == 0);

	// Typed words reach eight metres. The beacon reaches forty, through walls.
	World.GiveTool(ETool::Beacon);
	SIM_CHECK(World.Say("hello") == 1);
	SIM_CHECK(World.SoundBeacon() == 3);
	SIM_CHECK(Heard(Near) == 1 && Heard(Far) == 1 && Heard(Walled) == 1 && Heard(TooFar) == 0);
	SIM_CHECK(CountEvents(World, EWorldEvent::BeaconSounded) == 1);
	const FUtterance& Sound = World.GetUtteranceAt(World.GetUtteranceCount() - 1);
	SIM_CHECK(Sound.bBeacon && Sound.Heard == 3);

	// To a creature that has not learned it, it is a strange noise: it does not know where the hand is.
	Run(World, 1.0);
	SIM_CHECK(!KnowsWhereTheHandIs(Near) && !KnowsWhereTheHandIs(Far));

	// One that knows the sound means the hand knows for a while where the hand is, though it cannot see it.
	FWordMemory& Words = World.FindCreature(Far)->Creature.GetWords();
	for (int Lesson = 0; Lesson < 14; ++Lesson)
	{
		FHearingContext Context;
		Context.FocusKind = static_cast<int>(EObjectKind::Hand);
		Context.Action = Lesson % 4;
		Context.bShown = true;
		Words.Hear(SimWorld::BeaconWord, Context, FWordRules());
	}
	SIM_CHECK(World.SoundBeacon() == 3);
	Run(World, 1.0);
	SIM_CHECK(KnowsWhereTheHandIs(Far) && !KnowsWhereTheHandIs(Near));
	Run(World, 20.0);
	SIM_CHECK(!KnowsWhereTheHandIs(Far));
}

SIM_TEST(Kit_ACreatureCanLearnToComeToTheBeacon)
{
	// Two starters with the same genes. One is taught the beacon, one is not.
	const auto NearestAfterTheBeacon = [](bool bTaught)
	{
		FWorld World(306);
		SimWorldKit::AddStandardTypes(World);
		FAreaSetup Long;
		Long.HalfSize = FVec2{40.0, 6.0};
		const int Room = World.AddArea(Long);
		const int Id = World.AddCreature(SimGenome::MakeStarter(0), ESex::Female, Room, FVec2{0.0, 0.0});
		World.FindCreature(Id)->Creature.GetChemistry().Set(EChemical::Age, 0.3);
		World.GiveTool(ETool::Beacon);
		const auto KeepWell = [&World, Id]()
		{
			FChemistry& Chemistry = World.FindCreature(Id)->Creature.GetChemistry();
			Chemistry.Set(EChemical::Energy, 0.9);
			Chemistry.Set(EChemical::Hunger, 0.0);
			Chemistry.Set(EChemical::Tiredness, 0.0);
		};

		if (bTaught)
		{
			// Twelve lessons: the hand in front of it, the beacon sounded while it looks at the hand.
			int Lessons = 0;
			for (int Step = 0; Step < 600 * StepsPerSecond && Lessons < 12; ++Step)
			{
				KeepWell();
				const FWorldCreature& Body = *World.FindCreature(Id);
				World.MoveHand(Room, FVec2{Body.Position.X + 2.0 * std::cos(Body.Facing), Body.Position.Y + 2.0 * std::sin(Body.Facing)});
				World.Step();
				if (Step % (10 * StepsPerSecond) == 0 && World.FindCreature(Id)->Creature.GetFocusKind() == static_cast<int>(EObjectKind::Hand))
				{
					World.SoundBeacon();
					++Lessons;
				}
			}
			SIM_CHECK(Lessons == 12);
			EWordMeaning Meaning = EWordMeaning::None;
			int Index = -1;
			double Strength = 0.0;
			const FWordMemory& Words = World.FindCreature(Id)->Creature.GetWords();
			SIM_CHECK(Words.BestMeaning(Words.FindWord(SimWorld::BeaconWord), Meaning, Index, Strength));
			SIM_CHECK(Meaning == EWordMeaning::Kind && Index == static_cast<int>(EObjectKind::Hand));
			SIM_CHECK(Strength >= World.FindCreature(Id)->Creature.GetWordRules().FirmStrength);
		}

		// The hand goes twenty-five metres off, behind it, and sounds the beacon every ten seconds for a minute.
		World.HideHand();
		for (int Step = 0; Step < 30 * StepsPerSecond; ++Step)
		{
			KeepWell();
			World.Step();
		}
		FWorldCreature& Body = *World.FindCreature(Id);
		const double Side = Body.Position.X > 0.0 ? -1.0 : 1.0;
		const FVec2 HandAt{Body.Position.X + Side * 25.0, 0.0};
		Body.Facing = Side > 0.0 ? Pi : 0.0;
		World.MoveHand(Room, HandAt);
		double Nearest = 100.0;
		for (int Step = 0; Step < 60 * StepsPerSecond; ++Step)
		{
			KeepWell();
			if (Step % (10 * StepsPerSecond) == 0)
			{
				World.SoundBeacon();
			}
			World.Step();
			const double Far = Gap(World.FindCreature(Id)->Position, HandAt);
			Nearest = Far < Nearest ? Far : Nearest;
		}
		return Nearest;
	};

	const double Taught = NearestAfterTheBeacon(true);
	const double Untaught = NearestAfterTheBeacon(false);
	// The taught one turns and comes to the hand. The other has no reason to.
	SIM_CHECK(Taught < 2.5);
	SIM_CHECK(Untaught > 12.0);
}

SIM_TEST(Gate_ShutsAHallOffUntilItIsOpened)
{
	FWorld World(310);
	const SimWorldKit::FTestValley Valley = SimWorldKit::BuildTestValley(World);
	const SimWorldKit::FToolTypes Types = SimWorldKit::AddToolTypes(World);
	const SimWorldKit::FHall Hall = SimWorldKit::AddHall(World, Valley, Types);
	const FVec2 Middle = World.GetArea(Hall.Area).Setup.Centre;
	const FVec2 GateAt = World.FindObject(Hall.GateId)->Position;
	const int Tool = World.AddObject(Types.Tool[At(ETool::ChemScanner)], Hall.Area, Middle);
	World.AddObject(Valley.Types.Fruit, Hall.Area, FVec2{Middle.X, Middle.Y - 3.0});
	SIM_CHECK(World.GetLink(Hall.Link).bShut && World.IsSealed(Hall.Area) && !World.IsSealed(Valley.Terraces));
	// One gate to a join, and only a gate will do.
	SIM_CHECK(World.AddGate(Types.Gate, Hall.Link) == SimWorld::NoObject);
	SIM_CHECK(World.AddGate(Types.Case, 0) == SimWorld::NoObject);

	// The hand cannot go in, nor reach the tool from the gate.
	World.MoveHand(Valley.Terraces, FVec2{GateAt.X, GateAt.Y - 0.5});
	SIM_CHECK(!World.MoveHand(Hall.Area, Middle));
	SIM_CHECK(World.GetHand().Area == Valley.Terraces);
	SIM_CHECK(!World.PickUp(Tool) && World.CountTools() == 0);

	// A creature that likes gates pushes it. With the hand away nothing comes of that.
	const int Id = AddCreatureFacing(World, BornKnowing(SimBrain::NoDrive, EObjectKind::Door, EAction::Push),
		Valley.Terraces, FVec2{GateAt.X, GateAt.Y - 3.0}, Pi / 2.0);
	World.MoveHand(Valley.Terraces, FVec2{GateAt.X - 6.0, GateAt.Y - 6.0});
	Run(World, 20.0);
	SIM_CHECK(World.GetLink(Hall.Link).bShut);
	SIM_CHECK(World.FindCreature(Id)->Area == Valley.Terraces);
	// It stands at the gate, and neither sees nor smells the fruit behind it.
	SIM_CHECK(Gap(World.FindCreature(Id)->Position, GateAt) < 1.5);
	SIM_CHECK(World.GetArea(Hall.Area).Smell[static_cast<std::size_t>(SimWorld::SmellOfKind(EObjectKind::Fruit))] > 0.0);
	SIM_CHECK(CountEvents(World, EWorldEvent::GateOpened) == 0);

	// The hand comes to the gate and points at it, or the creature would look
	// at the hand. The two of them open it, and it stays open.
	World.MoveHand(Valley.Terraces, FVec2{GateAt.X + 0.6, GateAt.Y - 0.4});
	SIM_CHECK(World.PointAtObject(Hall.GateId));
	Run(World, 20.0);
	SIM_CHECK(!World.GetLink(Hall.Link).bShut && !World.IsSealed(Hall.Area));
	SIM_CHECK(CountEvents(World, EWorldEvent::GateOpened) == 1);
	SIM_CHECK(World.MoveHand(Hall.Area, Middle));
	SIM_CHECK(World.PickUp(Tool) && World.HasTool(ETool::ChemScanner));

	// An open gate is saved as open.
	std::vector<std::uint8_t> Saved;
	World.Save(Saved);
	FWorld Loaded(1);
	SIM_CHECK(Loaded.Load(Saved.data(), Saved.size()) == ELoadResult::Ok);
	SIM_CHECK(!Loaded.GetLink(Hall.Link).bShut && !Loaded.IsSealed(Hall.Area));
}

SIM_TEST(Gate_CreaturesWalkThroughOnlyOnceItIsOpen)
{
	// A hungry creature on the Terraces' side, one fruit in the hall in line with the gate.
	const auto Try = [](bool bOpen)
	{
		FWorld World(311);
		const SimWorldKit::FStandardTypes Standard = SimWorldKit::AddStandardTypes(World);
		FObjectType Gate;
		Gate.Kind = EObjectKind::Door;
		Gate.bGate = true;   // One push opens it, and no hand is needed.
		const int GateType = World.AddObjectType(Gate);
		FAreaSetup Outside;
		Outside.HalfSize = FVec2{5.0, 5.0};
		FAreaSetup Inside = Outside;
		Inside.Centre = FVec2{10.0, 0.0};
		const int A = World.AddArea(Outside);
		const int B = World.AddArea(Inside);
		const int Link = World.LinkAreas(A, B, FVec2{5.0, 0.0}, 1.0, true);
		SIM_CHECK(World.AddGate(GateType, Link) != SimWorld::NoObject);
		World.AddObject(Standard.Fruit, B, FVec2{8.0, 0.0});
		if (bOpen)
		{
			// One from inside opens it: a gate can be worked from either side.
			AddCreatureFacing(World, BornKnowing(SimBrain::NoDrive, EObjectKind::Door, EAction::Push), B, FVec2{7.0, 1.0}, Pi, 2);
		}
		const int Id = AddCreatureFacing(World, BornKnowing(static_cast<int>(EDrive::Hunger), EObjectKind::Fruit, EAction::Eat), A, FVec2{2.0, 0.0}, 0.0, 1);
		for (int Step = 0; Step < 60 * StepsPerSecond; ++Step)
		{
			World.FindCreature(Id)->Creature.GetChemistry().Set(EChemical::Hunger, 0.9);
			World.Step();
		}
		SIM_CHECK(World.GetLink(Link).bShut == !bOpen);
		return World.FindCreature(Id)->BitesEaten;
	};
	SIM_CHECK(Try(false) == 0);
	SIM_CHECK(Try(true) > 0);
}
