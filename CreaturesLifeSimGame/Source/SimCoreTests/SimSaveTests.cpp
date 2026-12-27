// Saving a world and reading it back (scope doc, Step 1: one save per world).

#include "SimTest.h"
#include "SimClock.h"
#include "SimWorldKit.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <limits>
#include <vector>

namespace
{
	constexpr int StepsPerMinute = 60 * FSimClock::StepsPerSecond;

	void Run(FWorld& World, int Minutes)
	{
		for (int Step = 0; Step < Minutes * StepsPerMinute; ++Step)
		{
			World.Step();
		}
	}

	// A valley with a bit of everything in it: hatchlings, a grown pair, an
	// egg, the hand holding a toy, a named creature, and words in the air.
	void BuildBusyValley(FWorld& World)
	{
		const SimWorldKit::FTestValley Valley = SimWorldKit::BuildTestValley(World);
		for (int Index = 0; Index < 3; ++Index)
		{
			World.AddCreature(SimGenome::MakeStarter(Index), Index == 1 ? ESex::Male : ESex::Female, Valley.Cradle,
				FVec2{-2.0 + 2.0 * Index, 0.0});
		}
		for (int Index = 0; Index < 2; ++Index)
		{
			FCreature Grown(SimGenome::MakeStarter(3 + Index), Index == 0 ? ESex::Female : ESex::Male, World.GetSeed(), 50 + static_cast<std::uint64_t>(Index));
			Grown.GetChemistry().Set(EChemical::Age, 0.3);
			Grown.GetChemistry().Set(EChemical::UrgeToMate, 1.0);
			World.AddCreature(Grown, Valley.Cradle, FVec2{-1.0 + 2.0 * Index, 3.0});
		}
		World.AddEgg(SimGenome::MakeStarter(2), ESex::Female, Valley.Cradle, FVec2{4.0, 4.0}, 900.0);
		World.SetName(0, "Pip");
		World.MoveHand(Valley.Cradle, FVec2{0.0, 1.0});
	}

	// Everything about a world that a difference would show up in.
	std::string Fingerprint(const FWorld& World)
	{
		std::string Print = std::to_string(World.GetStepCount()) + "/" + std::to_string(World.GetObjectCount())
			+ "/" + std::to_string(World.GetEggCount()) + "/" + std::to_string(World.GetRecordCount())
			+ "/" + std::to_string(World.GetDaylight()) + "/" + std::to_string(World.GetHand().Position.X);
		for (int Index = 0; Index < World.GetCreatureCount(); ++Index)
		{
			const FWorldCreature& Body = World.GetCreatureAt(Index);
			const FChemistry& Chemistry = Body.Creature.GetChemistry();
			Print += "|" + std::to_string(Body.Id) + ":" + std::to_string(Body.Position.X) + "," + std::to_string(Body.Position.Y)
				+ "," + std::to_string(Body.Area) + "," + std::to_string(Body.BitesEaten)
				+ "," + std::to_string(Chemistry.Get(EChemical::Energy)) + "," + std::to_string(Chemistry.Get(EChemical::Tiredness))
				+ "," + std::to_string(Chemistry.Get(EChemical::Boredom))
				+ "," + std::to_string(static_cast<int>(Body.Creature.GetAction())) + "," + std::to_string(Body.Creature.GetFocusKind())
				+ "," + std::to_string(Body.Creature.GetBrain().GetLink(static_cast<int>(EDrive::Hunger), static_cast<int>(EObjectKind::Fruit), EAction::Eat))
				+ "," + std::to_string(Body.Creature.GetWords().GetWordCount())
				+ "," + std::to_string(Body.Creature.IsCarryingEgg() ? 1 : 0);
		}
		for (int Index = 0; Index < World.GetObjectCount(); ++Index)
		{
			const FWorldObject& Object = World.GetObjectAt(Index);
			Print += "#" + std::to_string(Object.Id) + ":" + std::to_string(Object.Position.X) + "," + std::to_string(Object.BitesLeft);
		}
		return Print;
	}

	// Where things are in a save: the world begins after the 32 byte header,
	// with its length, its seed and then its rules, with their length.
	constexpr std::size_t WorldAt = 32;
	constexpr std::size_t RulesAt = WorldAt + 4 + 8;

	std::uint32_t LengthAt(const std::vector<std::uint8_t>& Bytes, std::size_t At)
	{
		std::uint32_t Length = 0;
		std::memcpy(&Length, Bytes.data() + At, sizeof(Length));
		return Length;
	}

	void AddToLength(std::vector<std::uint8_t>& Bytes, std::size_t At, int Change)
	{
		const std::uint32_t Length = static_cast<std::uint32_t>(static_cast<int>(LengthAt(Bytes, At)) + Change);
		std::memcpy(Bytes.data() + At, &Length, sizeof(Length));
	}

	// Makes the size and the sum in the header right again after a change.
	void Reseal(std::vector<std::uint8_t>& Bytes)
	{
		const std::uint64_t Size = static_cast<std::uint64_t>(Bytes.size() - WorldAt);
		std::uint64_t Sum = 1469598103934665603ULL;
		for (std::size_t At = WorldAt; At < Bytes.size(); ++At)
		{
			Sum = (Sum ^ Bytes[At]) * 1099511628211ULL;
		}
		std::memcpy(Bytes.data() + 16, &Size, sizeof(Size));
		std::memcpy(Bytes.data() + 24, &Sum, sizeof(Sum));
	}
}

SIM_TEST(Save_ALoadedWorldCarriesOnExactly)
{
	FWorld World(71);
	BuildBusyValley(World);
	Run(World, 10);
	World.Say("pip fruit");
	Run(World, 1);

	std::vector<std::uint8_t> Bytes;
	World.Save(Bytes);
	SIM_CHECK(Bytes.size() > 100000);

	// Read it into a world that starts out empty.
	FWorld Copy;
	SIM_CHECK(Copy.Load(Bytes.data(), Bytes.size()) == ELoadResult::Ok);
	SIM_CHECK(Fingerprint(Copy) == Fingerprint(World));
	SIM_CHECK(Copy.GetSeed() == 71);
	SIM_CHECK(Copy.GetAreaCount() == World.GetAreaCount());
	SIM_CHECK(Copy.GetLinkCount() == World.GetLinkCount());
	SIM_CHECK(Copy.GetCreatureCount() == 5);

	// Both go on for twenty minutes: long enough for the egg to hatch, for
	// fruit to grow and be eaten, and for every creature to choose hundreds
	// of times. They stay the same to the last digit.
	Run(World, 20);
	Run(Copy, 20);
	SIM_CHECK(World.GetCreatureCount() >= 6);
	SIM_CHECK(Fingerprint(Copy) == Fingerprint(World));

	// And saving the copy now gives a world that again matches.
	std::vector<std::uint8_t> Later;
	Copy.Save(Later);
	FWorld Third;
	SIM_CHECK(Third.Load(Later.data(), Later.size()) == ELoadResult::Ok);
	Run(World, 5);
	Run(Third, 5);
	SIM_CHECK(Fingerprint(Third) == Fingerprint(World));
}

SIM_TEST(Save_KeepsNamesWordsRecordsEggsAndTheHand)
{
	FWorld World(72);
	BuildBusyValley(World);
	Run(World, 1);
	// Creature 0 learns a word. The hand picks a toy up.
	for (int Lesson = 0; Lesson < 12; ++Lesson)
	{
		FHearingContext Context;
		Context.FocusKind = static_cast<int>(EObjectKind::Toy);
		Context.Action = 1 + Lesson % 4;
		World.FindCreature(0)->Creature.GetWords().Hear("toy", Context, FWordRules());
	}
	int Toy = SimWorld::NoObject;
	for (int Index = 0; Index < World.GetObjectCount(); ++Index)
	{
		if (World.GetObjectType(World.GetObjectAt(Index).Type).Kind == EObjectKind::Toy)
		{
			Toy = World.GetObjectAt(Index).Id;
		}
	}
	const FWorldObject* Found = World.FindObject(Toy);
	SIM_CHECK(Found != nullptr);
	World.MoveHand(Found->Area, Found->Position);
	SIM_CHECK(World.PickUp(Toy));
	World.FindCreature(4)->Creature.GetChemistry().Set(EChemical::Health, 0.0);
	Run(World, 1);

	std::vector<std::uint8_t> Bytes;
	World.Save(Bytes);
	FWorld Copy(999);
	// The world being loaded into had things of its own. They are all replaced.
	SimWorldKit::BuildTestValley(Copy);
	Copy.AddCreature(SimGenome::MakeStarter(0), ESex::Male, 0, FVec2{0.0, 0.0});
	SIM_CHECK(Copy.Load(Bytes.data(), Bytes.size()) == ELoadResult::Ok);

	SIM_CHECK(Copy.GetSeed() == 72);
	SIM_CHECK(std::string(Copy.FindRecord(0)->Name.data()) == "Pip");
	SIM_CHECK(Copy.GetRecordCount() == 5);
	SIM_CHECK(Copy.FindRecord(4)->bDead && Copy.FindRecord(4)->Cause == ECauseOfDeath::Hurt);
	SIM_CHECK(Copy.GetEggCount() == 1);
	SIM_CHECK(Copy.GetEggAt(0).Sex == ESex::Female);
	SIM_CHECK(SimGenome::AreSame(Copy.GetEggAt(0).Genome, SimGenome::MakeStarter(2)));
	SIM_CHECK(Copy.GetHand().bPresent && Copy.GetHand().CarryingId == Toy);
	SIM_CHECK(Copy.FindObject(Toy)->bInHand);
	SIM_CHECK(Copy.FindCreature(0)->Creature.GetWords().FindWord("toy") == 0);
	SIM_CHECK(Copy.FindCreature(0)->Creature.GetStage() == ELifeStage::Baby);
	SIM_CHECK(Copy.FindCreature(3)->Creature.GetStage() == ELifeStage::Adult);
	SIM_CHECK(SimGenome::AreSame(Copy.FindCreature(1)->Creature.GetGenome(), SimGenome::MakeStarter(1)));
	// A new creature in the loaded world gets the next number, not an old one.
	SIM_CHECK(Copy.AddCreature(SimGenome::MakeStarter(0), ESex::Male, 0, FVec2{0.0, 0.0}) == 5);
}

SIM_TEST(Save_RefusesWhatIsNotAGoodSaveAndChangesNothing)
{
	FWorld World(73);
	BuildBusyValley(World);
	Run(World, 1);
	std::vector<std::uint8_t> Bytes;
	World.Save(Bytes);

	FWorld Target(5);
	BuildBusyValley(Target);
	Run(Target, 2);
	const std::string Before = Fingerprint(Target);

	// Not a save at all.
	const std::uint8_t Junk[64] = {1, 2, 3, 4, 5};
	SIM_CHECK(Target.Load(Junk, sizeof(Junk)) == ELoadResult::NotASave);
	SIM_CHECK(Target.Load(nullptr, 0) == ELoadResult::NotASave);
	SIM_CHECK(Target.Load(Bytes.data(), 4) == ELoadResult::NotASave);

	// Cut short.
	SIM_CHECK(Target.Load(Bytes.data(), Bytes.size() - 1) == ELoadResult::Damaged);
	SIM_CHECK(Target.Load(Bytes.data(), Bytes.size() / 2) == ELoadResult::Damaged);
	SIM_CHECK(Target.Load(Bytes.data(), 20) == ELoadResult::Damaged);

	// One byte changed in the middle.
	std::vector<std::uint8_t> Changed = Bytes;
	Changed[Changed.size() / 2] = static_cast<std::uint8_t>(Changed[Changed.size() / 2] ^ 0x40);
	SIM_CHECK(Target.Load(Changed.data(), Changed.size()) == ELoadResult::Damaged);

	// Something added on the end.
	std::vector<std::uint8_t> Longer = Bytes;
	Longer.push_back(0);
	SIM_CHECK(Target.Load(Longer.data(), Longer.size()) == ELoadResult::Damaged);

	// From another version of the format: the number after the eight letters at the front.
	std::vector<std::uint8_t> Newer = Bytes;
	Newer[8] = static_cast<std::uint8_t>(Newer[8] + 1);
	SIM_CHECK(Target.Load(Newer.data(), Newer.size()) == ELoadResult::WrongVersion);

	// From a build with another list of kinds of object: the number after the version.
	std::vector<std::uint8_t> Other = Bytes;
	Other[12] = static_cast<std::uint8_t>(Other[12] + 1);
	SIM_CHECK(Target.Load(Other.data(), Other.size()) == ELoadResult::WrongBuild);

	// Through all of that the world stayed as it was, and still runs.
	SIM_CHECK(Fingerprint(Target) == Before);
	Run(Target, 1);
	SIM_CHECK(Target.GetLivingCreatureCount() == 5);

	// The good save still loads.
	SIM_CHECK(Target.Load(Bytes.data(), Bytes.size()) == ELoadResult::Ok);
	SIM_CHECK(Fingerprint(Target) == Fingerprint(World));
}

SIM_TEST(Save_TheSameWorldGivesTheSameBytes)
{
	FWorld World(75);
	BuildBusyValley(World);
	Run(World, 5);
	World.MoveHand(0, FVec2{0.0, 0.0});
	World.Say("pip fruit");
	Run(World, 1);
	std::vector<std::uint8_t> Bytes;
	std::vector<std::uint8_t> Again;
	World.Save(Bytes);
	World.Save(Again);
	SIM_CHECK(Bytes == Again);

	// Nothing is lost on the way through: a loaded world saves to the same bytes.
	FWorld Copy;
	SIM_CHECK(Copy.Load(Bytes.data(), Bytes.size()) == ELoadResult::Ok);
	Copy.Save(Again);
	SIM_CHECK(Bytes == Again);

	// And so do the two after another ten minutes each.
	Run(World, 10);
	Run(Copy, 10);
	World.Save(Bytes);
	Copy.Save(Again);
	SIM_CHECK(Bytes == Again);
}

SIM_TEST(Save_AnOlderSaveStillLoads)
{
	FWorldRules Rules;
	Rules.MaxCreatures = 7;
	Rules.RarerSexLean = 0.1;
	FWorld World(76, Rules);
	BuildBusyValley(World);
	Run(World, 1);
	std::vector<std::uint8_t> Bytes;
	World.Save(Bytes);

	// Take the last rule, RarerSexLean, out of the file. That is what a save
	// from before that rule was added looks like.
	const std::size_t RulesEnd = RulesAt + 4 + LengthAt(Bytes, RulesAt);
	std::vector<std::uint8_t> Older = Bytes;
	Older.erase(Older.begin() + static_cast<std::ptrdiff_t>(RulesEnd - 8), Older.begin() + static_cast<std::ptrdiff_t>(RulesEnd));
	AddToLength(Older, RulesAt, -8);
	AddToLength(Older, WorldAt, -8);
	Reseal(Older);

	FWorld Copy;
	SIM_CHECK(Copy.Load(Older.data(), Older.size()) == ELoadResult::Ok);
	SIM_CHECK(Copy.GetRules().RarerSexLean == FWorldRules{}.RarerSexLean);     // It keeps its starting value.
	SIM_CHECK(Copy.GetRules().MaxCreatures == 7);                // Everything before it is there.
	SIM_CHECK(Fingerprint(Copy) == Fingerprint(World));          // And everything after the rules.
	Run(World, 3);
	Run(Copy, 3);
	SIM_CHECK(Fingerprint(Copy) == Fingerprint(World));

	// Cut in the middle of a rule is not an older save. It is a damaged one.
	std::vector<std::uint8_t> Torn = Bytes;
	Torn.erase(Torn.begin() + static_cast<std::ptrdiff_t>(RulesEnd - 2), Torn.begin() + static_cast<std::ptrdiff_t>(RulesEnd));
	AddToLength(Torn, RulesAt, -2);
	AddToLength(Torn, WorldAt, -2);
	Reseal(Torn);
	SIM_CHECK(Copy.Load(Torn.data(), Torn.size()) == ELoadResult::Damaged);

	// One rule more than this build knows: saved by a later build.
	std::vector<std::uint8_t> Later = Bytes;
	Later.insert(Later.begin() + static_cast<std::ptrdiff_t>(RulesEnd), 4, std::uint8_t{1});
	AddToLength(Later, RulesAt, 4);
	AddToLength(Later, WorldAt, 4);
	Reseal(Later);
	SIM_CHECK(Copy.Load(Later.data(), Later.size()) == ELoadResult::WrongBuild);
}

SIM_TEST(Save_AnAlteredSaveIsRefusedOrRuns)
{
	// Saves whose sum is right but whose insides were changed, as a player
	// might change one, or a stranger's save might be. Loading one may
	// succeed or fail. If it loads, the world must run. It must never read or
	// write outside its memory, which the sanitizers watch for.
	FWorld World(77);
	BuildBusyValley(World);
	Run(World, 1);
	std::vector<std::uint8_t> Bytes;
	World.Save(Bytes);
	const int Size = static_cast<int>(Bytes.size());
	const int Wholes[] = {-1, 0, 1, 17, 255, 100000, -1000000000, 1000000000, 2147483647};
	const double Numbers[] = {-1.0, 0.0, 0.5, 65536.0, 1.0e8, 1.0e300, std::numeric_limits<double>::quiet_NaN(),
		std::numeric_limits<double>::infinity()};
	FSimRandom Random(6);
	int Refused = 0;
	int Ran = 0;
	for (int Try = 0; Try < 300; ++Try)
	{
		std::vector<std::uint8_t> Bent = Bytes;
		const int Changes = 1 + Random.NextInt(3);
		for (int Change = 0; Change < Changes; ++Change)
		{
			// Half of them near the start, where the hand, the areas, the types and the objects are.
			const int Place = 32 + Random.NextInt((Random.NextInt(2) == 0 ? 12000 : Size) - 40);
			std::uint8_t* At = Bent.data() + Place;
			switch (Random.NextInt(3))
			{
			case 0:
				std::memcpy(At, &Wholes[Random.NextInt(9)], sizeof(int));
				break;
			case 1:
				std::memcpy(At, &Numbers[Random.NextInt(8)], sizeof(double));
				break;
			default:
				*At = static_cast<std::uint8_t>(Random.NextInt(256));
				break;
			}
		}
		Reseal(Bent);
		FWorld Copy;
		if (Copy.Load(Bent.data(), Bent.size()) != ELoadResult::Ok)
		{
			++Refused;
			continue;
		}
		for (int Step = 0; Step < 25; ++Step)
		{
			Copy.Step();
		}
		++Ran;
	}
	SIM_CHECK(Refused > 30);
	SIM_CHECK(Ran > 30);
}

SIM_TEST(Save_AnEmptyWorldSavesToo)
{
	FWorld Empty(74);
	std::vector<std::uint8_t> Bytes;
	Empty.Save(Bytes);
	FWorld Copy;
	SIM_CHECK(Copy.Load(Bytes.data(), Bytes.size()) == ELoadResult::Ok);
	SIM_CHECK(Copy.GetSeed() == 74);
	SIM_CHECK(Copy.GetAreaCount() == 0 && Copy.GetCreatureCount() == 0);
	Copy.Step();
}
