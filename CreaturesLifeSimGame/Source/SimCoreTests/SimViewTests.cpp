// Tests of the developer's views of one creature: its genes beside its
// parents', its brain's cells, and a decision written as one line
// (scope doc, Step 11).

#include "SimTest.h"
#include "SimClock.h"
#include "SimInspect.h"
#include "SimWorldKit.h"

#include <array>
#include <cstddef>
#include <string>
#include <vector>

namespace
{
	std::size_t Idx(int Value)
	{
		return static_cast<std::size_t>(Value);
	}

	void Run(FWorld& World, double Seconds)
	{
		const int Steps = static_cast<int>(Seconds * FSimClock::StepsPerSecond);
		for (int Step = 0; Step < Steps; ++Step)
		{
			World.Step();
		}
	}

	int AddRoom(FWorld& World)
	{
		FAreaSetup Room;
		Room.HalfSize = FVec2{10.0, 10.0};
		return World.AddArea(Room);
	}

	std::string Plain(const FDecisionLine& Line)
	{
		char Text[256];
		const int Length = SimInspect::WriteDecision(Line, Text, static_cast<int>(sizeof(Text)));
		const std::string Written(Text);
		return static_cast<int>(Written.size()) == Length ? Written : std::string("wrong length");
	}
}

SIM_TEST(Views_GenesStandBesideTheParents)
{
	FWorld World(91);
	const int Room = AddRoom(World);
	const int Mother = World.AddCreature(SimGenome::MakeStarter(0), ESex::Female, Room, FVec2{-5.0, 0.0});
	const int Father = World.AddCreature(SimGenome::MakeStarter(1), ESex::Male, Room, FVec2{5.0, 0.0});
	FSimRandom Random(5);
	const FGenome Child = SimGenome::MakeChild(SimGenome::MakeStarter(0), SimGenome::MakeStarter(1), Random);
	World.AddEgg(Child, ESex::Female, Room, FVec2{0.0, 5.0}, 1.0, Mother, Father);
	Run(World, 2.0);
	SIM_CHECK(World.GetCreatureCount() == 3);
	const int Id = World.GetCreatureAt(2).Id;

	std::vector<FGeneLine> Lines(SimGenome::MaxGenes);
	const int Count = SimInspect::ReadGenome(World, Id, Lines.data(), SimGenome::MaxGenes);
	SIM_CHECK(Count == Child.Count);
	int FromMother = 0;
	int FromFather = 0;
	bool bAllRight = true;
	for (int Place = 0; Place < Count; ++Place)
	{
		const FGeneLine& Line = Lines[Idx(Place)];
		bAllRight = bAllRight && Line.bHasMother && Line.bHasFather
			&& Line.Gene.Value == Child.Genes[Idx(Place)].Value
			&& Line.Mother == SimGenome::MakeStarter(0).Genes[Idx(Place)].Value
			&& Line.Father == SimGenome::MakeStarter(1).Genes[Idx(Place)].Value
			&& Line.Low < Line.High
			&& (Line.Gene.Type != EGeneType::Number || Line.Name[0] != '\0');
		if (Line.Mother != Line.Father)
		{
			FromMother += Line.Gene.Value == Line.Mother ? 1 : 0;
			FromFather += Line.Gene.Value == Line.Father ? 1 : 0;
		}
	}
	SIM_CHECK(bAllRight);
	SIM_CHECK(FromMother > 0 && FromFather > 0);

	// A founder has no parents to show, a short list is respected, and nobody has no genes.
	SIM_CHECK(SimInspect::ReadGenome(World, Mother, Lines.data(), 3) == 3);
	SIM_CHECK(!Lines[0].bHasMother && !Lines[0].bHasFather);
	SIM_CHECK(SimInspect::ReadGenome(World, 99, Lines.data(), SimGenome::MaxGenes) == 0);
}

SIM_TEST(Views_TheBrainShowsWhichCellsAreLit)
{
	FWorld World(92);
	const SimWorldKit::FTestValley Valley = SimWorldKit::BuildTestValley(World);
	const int Id = World.AddCreature(SimGenome::MakeStarter(0), ESex::Female, Valley.Terraces, FVec2{0.0, 0.0});

	// Before its first decision only its born lessons are there, and none is lit.
	std::vector<FBrainCellView> Cells(SimBrain::MaxSituationCells);
	const FBrain& Brain = World.FindCreature(Id)->Creature.GetBrain();
	int Count = SimInspect::ReadBrain(World, Id, Cells.data(), SimBrain::MaxSituationCells);
	SIM_CHECK(Count > 0 && Count == Brain.GetUsedCellCount());
	for (int Index = 0; Index < Count; ++Index)
	{
		SIM_CHECK(Cells[Idx(Index)].bInborn && !Cells[Idx(Index)].bLit);
	}

	Run(World, 600.0);
	Count = SimInspect::ReadBrain(World, Id, Cells.data(), SimBrain::MaxSituationCells);
	SIM_CHECK(Count == Brain.GetUsedCellCount());
	int Lit = 0;
	int Inborn = 0;
	bool bSameLinks = true;
	for (int Index = 0; Index < Count; ++Index)
	{
		const FBrainCellView& Cell = Cells[Idx(Index)];
		Lit += Cell.bLit ? 1 : 0;
		Inborn += Cell.bInborn ? 1 : 0;
		for (int Action = 0; Action < SimTypes::ActionCount; ++Action)
		{
			bSameLinks = bSameLinks && Cell.Links[Idx(Action)] == Brain.GetLink(Cell.Drive, Cell.Kind, static_cast<EAction>(Action));
		}
	}
	SIM_CHECK(bSameLinks);
	SIM_CHECK(Lit >= 1 && Lit < Count);
	SIM_CHECK(Inborn >= 1 && Inborn < Count);
	SIM_CHECK(SimInspect::ReadBrain(World, Id, Cells.data(), 2) == 2);
	SIM_CHECK(SimInspect::ReadBrain(World, 99, Cells.data(), SimBrain::MaxSituationCells) == 0);
}

SIM_TEST(Views_ADecisionReadsAsOneLine)
{
	FDecisionLine Line;
	Line.Action = EAction::Eat;
	Line.FocusKind = static_cast<int>(EObjectKind::Fruit);
	Line.StrongestDrive = static_cast<int>(EDrive::Hunger);
	Line.StrongestDriveLevel = 0.62;
	Line.Favourite = EAction::Eat;
	Line.FavouriteScore = 1.24;
	Line.RunnerUp = EAction::Wander;
	Line.RunnerUpScore = 0.31;
	SIM_CHECK(Plain(Line) == "Hunger 0.62, looking at Fruit: Eat (1.24), over Wander (0.31)");

	Line.WordNudge = 0.4;
	SIM_CHECK(Plain(Line) == "Hunger 0.62, looking at Fruit: Eat (1.24), over Wander (0.31). A word pushed it 0.40");

	Line = FDecisionLine();
	Line.Action = EAction::Push;
	Line.bRandomTry = true;
	Line.Favourite = EAction::Rest;
	Line.FavouriteScore = 0.05;
	SIM_CHECK(Plain(Line) == "looking at nothing: Push, to see what happens. It favoured Rest (0.05)");

	// Cut to fit, and always ended.
	char Short[8];
	SIM_CHECK(SimInspect::WriteDecision(Line, Short, 8) == 7);
	SIM_CHECK(std::string(Short) == "looking");
	SIM_CHECK(SimInspect::WriteDecision(Line, Short, 0) == 0);
}
