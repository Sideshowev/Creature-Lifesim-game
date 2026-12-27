// Notices, the event log, the world graphs and the readings the inspection
// views show (scope doc, Step 10 and Step 11).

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

	void Run(FWorld& World, double Seconds)
	{
		const int Steps = static_cast<int>(Seconds * StepsPerSecond);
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

	FCreatureGenes QuietGenes()
	{
		FCreatureGenes Genes;
		Genes.Brain.ExploreBase = 0.0;
		Genes.Brain.ExploreWhenBored = 0.0;
		Genes.Brain.ExploreWhenYoung = 0.0;
		Genes.Brain.ScoreNoise = 0.0;
		return Genes;
	}

	FCreature Adult(int Starter, ESex Sex, std::uint64_t Stream)
	{
		FCreature Creature(SimGenome::MakeStarter(Starter), Sex, 77, Stream);
		Creature.GetChemistry().Set(EChemical::Age, 0.3);
		Creature.GetChemistry().Set(EChemical::Energy, 1.0);
		Creature.Step(FCreatureSenses());
		return Creature;
	}

	// How many events of one kind the log holds, and the newest of them.
	int Count(const FWorld& World, EWorldEvent Type, FWorldEvent* OutLast = nullptr)
	{
		int Found = 0;
		for (int Index = 0; Index < World.GetEventCount(); ++Index)
		{
			if (World.GetEventAt(Index).Type == Type)
			{
				++Found;
				if (OutLast != nullptr)
				{
					*OutLast = World.GetEventAt(Index);
				}
			}
		}
		return Found;
	}
}

SIM_TEST(Notices_TheBigMomentsOfALifeAreNoticed)
{
	// A pair mates, the mother lays, the egg hatches, and one of them dies.
	FWorld World(81);
	const int Room = AddRoom(World);
	const int Mother = World.AddCreature(Adult(0, ESex::Female, 1), Room, FVec2{-1.5, 0.0});
	const int Father = World.AddCreature(Adult(1, ESex::Male, 2), Room, FVec2{1.5, 0.0});
	World.FindCreature(Mother)->Facing = 0.0;
	World.FindCreature(Father)->Facing = 3.14159265358979323846;
	World.FindCreature(Mother)->Creature.GetChemistry().Set(EChemical::UrgeToMate, 1.0);
	World.FindCreature(Father)->Creature.GetChemistry().Set(EChemical::UrgeToMate, 1.0);
	SIM_CHECK(World.GetEventCount() == 0);
	SIM_CHECK(World.GetLastEventSerial() == 0);

	const auto KeepFed = [&World]()
	{
		for (int Index = 0; Index < World.GetCreatureCount(); ++Index)
		{
			FWorldCreature* Body = World.FindCreature(World.GetCreatureAt(Index).Id);
			if (!Body->Creature.IsDead())
			{
				Body->Creature.GetChemistry().Set(EChemical::Energy, 1.0);
				Body->Creature.GetChemistry().Set(EChemical::Tiredness, 0.0);
			}
		}
	};
	for (int Minute = 0; Minute < 185; ++Minute)
	{
		KeepFed();
		Run(World, 60.0);
	}

	FWorldEvent Mated;
	FWorldEvent Laid;
	FWorldEvent Hatched;
	SIM_CHECK(Count(World, EWorldEvent::Mated, &Mated) == 1);
	SIM_CHECK(Mated.CreatureId == Mother && Mated.OtherId == Father && !Mated.bNotice);
	SIM_CHECK(Count(World, EWorldEvent::EggLaid, &Laid) == 1);
	SIM_CHECK(Laid.CreatureId == Mother && Laid.OtherId == Father && Laid.bNotice && Laid.ObjectId != SimWorld::NoObject);
	SIM_CHECK(Count(World, EWorldEvent::Hatched, &Hatched) == 1);
	SIM_CHECK(Hatched.bNotice && Hatched.OtherId == Mother && Hatched.CreatureId == 2);
	SIM_CHECK(Hatched.Area == Room);
	// In order, each with a later time and a higher serial.
	SIM_CHECK(Mated.Serial < Laid.Serial && Laid.Serial < Hatched.Serial);
	SIM_CHECK(Mated.Step < Laid.Step && Laid.Step < Hatched.Step);
	SIM_CHECK(std::fabs(static_cast<double>(Laid.Step - Mated.Step) / StepsPerSecond - 7200.0) < 5.0);

	World.FindCreature(Father)->Creature.GetChemistry().Set(EChemical::Health, 0.0);
	Run(World, 2.0);
	FWorldEvent Died;
	SIM_CHECK(Count(World, EWorldEvent::Died, &Died) == 1);
	SIM_CHECK(Died.bNotice && Died.CreatureId == Father);
	SIM_CHECK(static_cast<int>(Died.Value) == static_cast<int>(ECauseOfDeath::Hurt));
	Run(World, 10.0);
	SIM_CHECK(Count(World, EWorldEvent::Died) == 1);   // Told once.
}

SIM_TEST(Notices_ACreatureInTroubleIsNoticedOnceAndWhenItRecovers)
{
	FWorld World(82);
	const int Room = AddRoom(World);
	const int Id = World.AddCreature(FCreature(QuietGenes(), 99, 1), Room, FVec2{0.0, 0.0});
	FChemistry& Chemistry = World.FindCreature(Id)->Creature.GetChemistry();

	// Five minutes with no energy.
	Chemistry.Set(EChemical::Energy, 0.0);
	Chemistry.Set(EChemical::StoredFood, 0.0);
	Run(World, 290.0);
	SIM_CHECK(Count(World, EWorldEvent::InTrouble) == 0);
	Run(World, 15.0);
	FWorldEvent Trouble;
	SIM_CHECK(Count(World, EWorldEvent::InTrouble, &Trouble) == 1);
	SIM_CHECK(Trouble.bNotice && Trouble.CreatureId == Id);
	FCreatureCard Card;
	SIM_CHECK(SimInspect::ReadCard(World, Id, Card) && Card.bInTrouble);

	// It goes on starving: no second notice.
	Run(World, 600.0);
	SIM_CHECK(Count(World, EWorldEvent::InTrouble) == 1);

	// Fed, it recovers.
	Chemistry.Set(EChemical::Energy, 1.0);
	Run(World, 5.0);
	SIM_CHECK(Count(World, EWorldEvent::Recovered) == 1);
	SIM_CHECK(SimInspect::ReadCard(World, Id, Card) && !Card.bInTrouble);

	// Low health is trouble too.
	Chemistry.Set(EChemical::Health, 0.3);
	Run(World, 2.0);
	SIM_CHECK(Count(World, EWorldEvent::InTrouble) == 2);
}

SIM_TEST(Notices_TheEventLogHoldsRewardsPunishmentsAndWords)
{
	FWorld World(83);
	const int Room = AddRoom(World);
	const int Id = World.AddCreature(FCreature(QuietGenes(), 99, 1), Room, FVec2{0.0, 0.0});
	World.MoveHand(Room, FVec2{0.5, 0.5});
	Run(World, 1.0);

	SIM_CHECK(World.Scratch(Id));
	const std::int64_t AfterScratch = World.GetLastEventSerial();
	SIM_CHECK(World.Say("good pip") == 1);
	Run(World, 3.0);
	SIM_CHECK(World.Slap(Id));

	SIM_CHECK(World.GetEventCount() == 3);
	SIM_CHECK(World.GetEventAt(0).Type == EWorldEvent::Scratched && World.GetEventAt(0).CreatureId == Id);
	SIM_CHECK(World.GetEventAt(0).Value == 0.6);
	SIM_CHECK(World.GetEventAt(1).Type == EWorldEvent::HandSpoke);
	SIM_CHECK(std::string(World.GetEventAt(1).Word.data()) == "good");
	SIM_CHECK(World.GetEventAt(1).Value == 1.0);
	SIM_CHECK(World.GetEventAt(2).Type == EWorldEvent::Slapped);
	SIM_CHECK(std::string(SimInspect::NameOf(World.GetEventAt(2).Type)) == "Slapped");

	// Following along: ask for what is newer than the last serial seen.
	SIM_CHECK(World.FirstEventAfter(0) == 0);
	SIM_CHECK(World.FirstEventAfter(AfterScratch) == 1);
	SIM_CHECK(World.FirstEventAfter(World.GetLastEventSerial()) == 3);

	// A word tying firmly is logged, with the word.
	FWorld Second(831);
	const int Yard = AddRoom(Second);
	const int Pupil = Second.AddCreature(FCreature(QuietGenes(), 99, 1), Yard, FVec2{0.0, 0.0});
	Second.FindCreature(Pupil)->Facing = 0.0;
	Second.MoveHand(Yard, FVec2{2.0, 0.0});
	for (int Lesson = 0; Lesson < 12; ++Lesson)
	{
		Run(Second, 2.5);
		Second.FindCreature(Pupil)->Creature.GetChemistry().Set(EChemical::Tiredness, 0.0);
		Second.Say("hand");
	}
	FWorldEvent Learned;
	SIM_CHECK(Count(Second, EWorldEvent::WordLearned, &Learned) == 1);
	SIM_CHECK(Learned.CreatureId == Pupil && std::string(Learned.Word.data()) == "hand");
	SIM_CHECK(Count(Second, EWorldEvent::HandSpoke) == 12);
}

SIM_TEST(Notices_TheLogKeepsOnlyTheNewestEvents)
{
	FWorldRules Rules;
	Rules.EventsKept = 20;
	FWorld World(84, Rules);
	const int Room = AddRoom(World);
	World.MoveHand(Room, FVec2{0.0, 0.0});
	for (int Index = 0; Index < 200; ++Index)
	{
		World.Say("word");
	}
	SIM_CHECK(World.GetEventCount() >= 20 && World.GetEventCount() <= 26);
	SIM_CHECK(World.GetLastEventSerial() == 200);
	SIM_CHECK(World.GetEventAt(World.GetEventCount() - 1).Serial == 200);
	// The serials still say what was missed.
	SIM_CHECK(World.FirstEventAfter(5) == 0);
	SIM_CHECK(World.GetEventAt(0).Serial > 170);
}

SIM_TEST(Notices_TheWorldGraphsHaveOneSampleAnHour)
{
	FWorld World(85);
	const SimWorldKit::FTestValley Valley = SimWorldKit::BuildTestValley(World);
	for (int Index = 0; Index < 3; ++Index)
	{
		World.AddCreature(SimGenome::MakeStarter(Index), ESex::Female, Valley.Cradle, FVec2{-2.0 + 2.0 * Index, 0.0});
	}
	World.AddEgg(SimGenome::MakeStarter(3), ESex::Male, Valley.Cradle, FVec2{3.0, 3.0}, 4000.0);
	World.FindCreature(2)->Creature.GetChemistry().Set(EChemical::Health, 0.0);

	Run(World, 3599.0);
	SIM_CHECK(World.GetHourSampleCount() == 0);
	Run(World, 2.0);
	SIM_CHECK(World.GetHourSampleCount() == 1);
	const FWorldHourSample First = World.GetHourSampleAt(0);
	SIM_CHECK(First.Hour == 1);
	SIM_CHECK(First.Living == 2 && First.Babies == 2 && First.Adults == 0);
	SIM_CHECK(First.Eggs == 1);
	SIM_CHECK(First.Hurt == 1 && First.Starved == 0 && First.DiedOld == 0 && First.Hatched == 0);
	SIM_CHECK(First.Food >= 1);
	SIM_CHECK(First.MeanEnergy > 0.3 && First.MeanHealth > 0.9);

	Run(World, 3600.0);
	SIM_CHECK(World.GetHourSampleCount() == 2);
	const FWorldHourSample Second = World.GetHourSampleAt(1);
	SIM_CHECK(Second.Hour == 2);
	SIM_CHECK(Second.Hatched == 1 && Second.Living == 3 && Second.Eggs == 0);
	SIM_CHECK(Second.Hurt == 0);   // Counted in the hour it happened, and not again.
}

SIM_TEST(Inspect_TheCreatureCardWordListAndAreaView)
{
	FWorld World(86);
	const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
	const int Room = AddRoom(World);
	World.AddObject(Types.Fruit, Room, FVec2{3.0, 0.0});
	World.AddObject(Types.Fruit, Room, FVec2{4.0, 0.0});
	World.AddObject(Types.Food, Room, FVec2{5.0, 0.0});
	World.AddEgg(SimGenome::MakeStarter(1), ESex::Male, Room, FVec2{-5.0, -5.0}, 100000.0);
	const int Id = World.AddCreature(Adult(0, ESex::Female, 1), Room, FVec2{0.0, 0.0});
	World.SetName(Id, "Pip");
	Run(World, 30.0);

	FCreatureCard Card;
	SIM_CHECK(SimInspect::ReadCard(World, 99, Card) == false);
	SIM_CHECK(SimInspect::ReadCard(World, Id, Card));
	SIM_CHECK(Card.Id == Id && std::string(Card.Name.data()) == "Pip");
	SIM_CHECK(Card.Sex == ESex::Female && Card.Stage == ELifeStage::Adult && !Card.bDead);
	SIM_CHECK(std::fabs(Card.AgeHours - 24.0) < 1.0);
	SIM_CHECK(Card.Health == 1.0 && Card.Energy > 0.9);
	SIM_CHECK(Card.Drives[static_cast<std::size_t>(EDrive::Hunger)] == World.FindCreature(Id)->Creature.GetChemistry().GetDrive(EDrive::Hunger));
	SIM_CHECK(Card.MotherId == SimWorld::NoCreature && Card.Children == 0 && Card.WordsKnown == 0);
	SIM_CHECK(Card.Area == Room);
	SIM_CHECK(std::string(SimInspect::NameOf(Card.Stage)) == "Adult");

	// Three words: one firm, one half learned, one barely heard.
	FWordMemory& Words = World.FindCreature(Id)->Creature.GetWords();
	const FWordRules Rules;
	for (int Time = 0; Time < 14; ++Time)
	{
		FHearingContext Context;
		Context.FocusKind = static_cast<int>(EObjectKind::Fruit);
		Context.Action = 1 + Time % 4;
		if (Time < 1)
		{
			Words.Hear("zebra", Context, Rules);
		}
		if (Time < 5)
		{
			Words.Hear("toy", Context, Rules);
		}
		Words.Hear("fruit", Context, Rules);
	}
	FWordLine Lines[8];
	SIM_CHECK(SimInspect::ReadWords(World, Id, Lines, 8) == 3);
	SIM_CHECK(std::string(Lines[0].Text.data()) == "fruit" && Lines[0].bFirm && Lines[0].TimesHeard == 14);
	SIM_CHECK(Lines[0].Meaning == EWordMeaning::Kind && Lines[0].Index == static_cast<int>(EObjectKind::Fruit));
	SIM_CHECK(std::string(Lines[1].Text.data()) == "toy" && !Lines[1].bFirm);
	SIM_CHECK(std::string(Lines[2].Text.data()) == "zebra");
	SIM_CHECK(Lines[0].Strength > Lines[1].Strength && Lines[1].Strength > Lines[2].Strength);
	// Asked for fewer, it gives the best known.
	FWordLine Two[2];
	SIM_CHECK(SimInspect::ReadWords(World, Id, Two, 2) == 2);
	SIM_CHECK(std::string(Two[0].Text.data()) == "fruit" && std::string(Two[1].Text.data()) == "toy");
	SIM_CHECK(SimInspect::ReadCard(World, Id, Card) && Card.WordsKnown == 1);
	SIM_CHECK(std::string(SimInspect::NameOf(Lines[0].Meaning)) == "Kind");

	FAreaView View;
	SIM_CHECK(SimInspect::ReadArea(World, 5, View) == false);
	SIM_CHECK(SimInspect::ReadArea(World, Room, View));
	SIM_CHECK(View.Fruit + View.Food >= 1 && View.Fruit <= 2 && View.Food <= 1);
	SIM_CHECK(View.Eggs == 1 && View.Creatures == 1);
	SIM_CHECK(View.Light == World.GetArea(Room).Light && View.Warmth == 0.7);
	SIM_CHECK(View.Smell[static_cast<std::size_t>(ESmell::Creature)] > 0.0);

	SIM_CHECK(SimInspect::ReadChemical(World, Id, EChemical::Health) == 1.0);
	SIM_CHECK(SimInspect::ReadChemical(World, 99, EChemical::Health) == -1.0);
}

SIM_TEST(Inspect_TheDecisionLogSaysWhyAnActionWon)
{
	// Hungry, with fruit in front of it: it eats, because its born lesson
	// says so, and the log shows the lesson winning clearly.
	FWorld World(87);
	const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
	const int Room = AddRoom(World);
	World.AddObject(Types.Fruit, Room, FVec2{0.6, 0.0});
	FCreature Hungry = Adult(0, ESex::Female, 1);
	Hungry.GetChemistry().Set(EChemical::Energy, 0.2);
	Hungry.GetChemistry().Set(EChemical::StoredFood, 0.0);
	Hungry.GetChemistry().Set(EChemical::Hunger, 0.9);
	const int Id = World.AddCreature(Hungry, Room, FVec2{0.0, 0.0});
	World.FindCreature(Id)->Facing = 0.0;

	FDecisionLine Line;
	SIM_CHECK(SimInspect::ReadDecision(World, 99, Line) == false);
	bool bSawLessonWin = false;
	for (int Step = 0; Step < 5 * StepsPerSecond; ++Step)
	{
		World.Step();
		if (World.FindCreature(Id)->Creature.DecidedThisStep() && SimInspect::ReadDecision(World, Id, Line) && !Line.bRandomTry)
		{
			SIM_CHECK(Line.Action == Line.Favourite);
			SIM_CHECK(Line.FavouriteScore >= Line.RunnerUpScore);
			if (Line.Action == EAction::Eat && Line.FocusKind == static_cast<int>(EObjectKind::Fruit))
			{
				bSawLessonWin = true;
				SIM_CHECK(Line.StrongestDrive == static_cast<int>(EDrive::Hunger));
				SIM_CHECK(Line.StrongestDriveLevel > 0.5);
				SIM_CHECK(Line.FavouriteScore > Line.RunnerUpScore + 0.3);
				SIM_CHECK(Line.RunnerUp != EAction::Eat);
				SIM_CHECK(Line.WordNudge == 0.0);
			}
		}
	}
	SIM_CHECK(bSawLessonWin);

	// A word it knows shows up in the log as a nudge.
	FWorld Second(88);
	const SimWorldKit::FStandardTypes Things = SimWorldKit::AddStandardTypes(Second);
	const int Yard = AddRoom(Second);
	Second.AddObject(Things.Toy, Yard, FVec2{0.7, 0.0});
	const int Pupil = Second.AddCreature(FCreature(QuietGenes(), 99, 1), Yard, FVec2{0.0, 0.0});
	Second.FindCreature(Pupil)->Facing = 0.0;
	FWordMemory& Words = Second.FindCreature(Pupil)->Creature.GetWords();
	for (int Time = 0; Time < 14; ++Time)
	{
		FHearingContext Context;
		Context.FocusKind = 7 + Time % 3;
		Context.Action = static_cast<int>(EAction::Push);
		Words.Hear("push", Context, FWordRules());
	}
	Second.MoveHand(Yard, FVec2{0.0, 3.0});
	Run(Second, 1.0);
	SIM_CHECK(SimInspect::ReadDecision(Second, Pupil, Line) && Line.WordNudge == 0.0 && Line.Action == EAction::Rest);
	Second.Say("push");
	Run(Second, 0.5);
	SIM_CHECK(SimInspect::ReadDecision(Second, Pupil, Line));
	SIM_CHECK(Line.Action == EAction::Push && Line.WordNudge > 0.1);
}

SIM_TEST(Notices_AreSavedWithTheWorld)
{
	FWorld World(89);
	const SimWorldKit::FTestValley Valley = SimWorldKit::BuildTestValley(World);
	const int Id = World.AddCreature(SimGenome::MakeStarter(0), ESex::Female, Valley.Cradle, FVec2{0.0, 0.0});
	World.MoveHand(Valley.Cradle, FVec2{0.3, 0.3});
	World.Scratch(Id);
	World.Say("hello");
	Run(World, 3700.0);

	std::vector<std::uint8_t> Bytes;
	World.Save(Bytes);
	FWorld Copy;
	SIM_CHECK(Copy.Load(Bytes.data(), Bytes.size()) == ELoadResult::Ok);
	SIM_CHECK(Copy.GetEventCount() == World.GetEventCount());
	SIM_CHECK(Copy.GetEventCount() >= 2);
	SIM_CHECK(Copy.GetLastEventSerial() == World.GetLastEventSerial());
	SIM_CHECK(Copy.GetHourSampleCount() == 1 && Copy.GetHourSampleAt(0).Living == 1);
	// The next event in each gets the same serial.
	World.Say("again");
	Copy.Say("again");
	SIM_CHECK(Copy.GetLastEventSerial() == World.GetLastEventSerial());
}
