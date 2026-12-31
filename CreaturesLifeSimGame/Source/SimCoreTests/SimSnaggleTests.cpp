#include "SimOpenValley.h"
#include "SimPlay.h"
#include "SimTest.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>

namespace
{
	constexpr int StepsPerDay = 3600 * 20;

	void Run(FWorld& World, double Seconds)
	{
		const int Steps = static_cast<int>(Seconds * 20.0);
		for (int Step = 0; Step < Steps; ++Step)
		{
			World.Step();
		}
	}

	std::vector<std::uint8_t> BytesOf(const FWorld& World)
	{
		std::vector<std::uint8_t> Bytes;
		World.Save(Bytes);
		return Bytes;
	}

	// One meadow with a Snaggle in the middle of its west half.
	struct FMeadow
	{
		FWorld World;
		int Area = SimWorld::NoArea;
		SimWorldKit::FStandardTypes Types;

		explicit FMeadow(std::uint64_t Seed)
			: World(Seed)
		{
			Types = SimWorldKit::AddStandardTypes(World);
			FAreaSetup Setup;
			Setup.HalfSize = FVec2{10.0, 8.0};
			Area = World.AddArea(Setup);
			World.AddSnaggle(Area, FVec2{-3.0, 0.0});
		}
	};
}

SIM_TEST(Snaggle_LivesByItselfFindsFoodAndSleepsInItsDen)
{
	FWorld World(5);
	const SimOpenValley::FOpenValley Valley = SimOpenValley::Build(World);
	SIM_CHECK(SimOpenValley::AddSnaggle(World, Valley) == 0);
	double HungriestLater = 0.0;
	int Slept = 0;
	bool bSleptAway = false;
	std::vector<bool> bSeen(static_cast<std::size_t>(World.GetAreaCount()), false);
	for (int Step = 0; Step < 3 * StepsPerDay; ++Step)
	{
		World.Step();
		const FSnaggle& S = World.GetSnaggleAt(0);
		bSeen[static_cast<std::size_t>(S.Area)] = true;
		HungriestLater = Step > StepsPerDay && S.Hunger > HungriestLater ? S.Hunger : HungriestLater;
		if (S.Doing == ESnaggleDoing::Sleeping)
		{
			++Slept;
			bSleptAway = bSleptAway || S.Area != S.DenArea || std::hypot(S.Position.X - S.Den.X, S.Position.Y - S.Den.Y) > 0.2;
		}
	}
	const FSnaggle& S = World.GetSnaggleAt(0);
	int Places = 0;
	for (const bool bOne : bSeen)
	{
		Places += bOne ? 1 : 0;
	}
	SIM_CHECK(S.BitesEaten > 20);
	SIM_CHECK(HungriestLater < 0.95);
	SIM_CHECK(Slept > StepsPerDay / 2 && Slept < 2 * StepsPerDay);
	SIM_CHECK(!bSleptAway);
	SIM_CHECK(Places >= 4);
}

SIM_TEST(Snaggle_KeepsOutOfLamplightAndOffTheRamp)
{
	FWorld World(6);
	const SimOpenValley::FOpenValley Valley = SimOpenValley::Build(World);
	SimOpenValley::AddSnaggle(World, Valley);
	for (int Step = 0; Step < 4 * StepsPerDay; ++Step)
	{
		World.Step();
		const FSnaggle& S = World.GetSnaggleAt(0);
		const FAreaSetup& Setup = World.GetArea(S.Area).Setup;
		if (Setup.Lamp >= 0.2 || Setup.FloorHeight > 0.0)
		{
			SIM_CHECK(false);
			break;
		}
		SIM_CHECK(std::fabs(S.Position.X - Setup.Centre.X) <= Setup.HalfSize.X + 1e-6 && std::fabs(S.Position.Y - Setup.Centre.Y) <= Setup.HalfSize.Y + 1e-6);
	}
}

SIM_TEST(Snaggle_WarnsAWembitThatComesTooCloseAndDoesNotHurtIt)
{
	FMeadow M(7);
	const int Wembit = M.World.AddCreature(SimGenome::MakeStarter(0), ESex::Female, M.Area, FVec2{-2.0, 0.0});
	const double Health = M.World.FindCreature(Wembit)->Creature.GetChemistry().Get(EChemical::Health);
	bool bFacing = false;
	bool bNoticed = false;
	for (int Step = 0; Step < 20 * 20; ++Step)
	{
		M.World.Step();
		const FSnaggle& S = M.World.GetSnaggleAt(0);
		const FWorldCreature& Body = *M.World.FindCreature(Wembit);
		if (S.Doing == ESnaggleDoing::Warning)
		{
			const double Toward = std::atan2(Body.Position.Y - S.Position.Y, Body.Position.X - S.Position.X);
			bFacing = bFacing || std::cos(Toward - S.Facing) > 0.9;
		}
		bNoticed = bNoticed || Body.Sensed[static_cast<std::size_t>(EObjectKind::Critter)].Nearness > 0.0;
	}
	const FWorldCreature& Body = *M.World.FindCreature(Wembit);
	SIM_CHECK(M.World.GetSnaggleAt(0).TimesWarned >= 1);
	SIM_CHECK(bFacing);
	SIM_CHECK(bNoticed);
	SIM_CHECK(!Body.Creature.IsDead());
	SIM_CHECK(Body.Creature.GetChemistry().Get(EChemical::Pain) < 0.05);
	SIM_CHECK(Body.Creature.GetChemistry().Get(EChemical::Health) >= Health - 0.01);
}

SIM_TEST(Snaggle_LearnsToTrustAHandThatFeedsItAndASlapUndoesSome)
{
	FMeadow M(8);
	const auto Near = [&M]()
	{
		const FSnaggle& S = M.World.GetSnaggleAt(0);
		const double Side = S.Position.X > 0.0 ? -1.0 : 1.0;
		return FVec2{S.Position.X + Side * 2.5, S.Position.Y};
	};
	SIM_CHECK(M.World.GetSnaggleAt(0).Trust <= 0.0);
	int GiftsToFriend = 0;
	for (int Gift = 0; Gift < 60 && M.World.GetSnaggleAt(0).Trust < 0.7; ++Gift)
	{
		const FVec2 There = Near();
		M.World.MoveHand(M.Area, There);
		const int Fruit = M.World.AddObject(M.Types.Fruit, M.Area, There);
		SIM_CHECK(M.World.PickUp(Fruit));
		SIM_CHECK(M.World.PutDown());
		// It does not come to food with a stranger's hand over it, so the hand draws back.
		M.World.MoveHand(M.Area, FVec2{There.X, There.Y > 0.0 ? There.Y - 3.5 : There.Y + 3.5});
		for (int Second = 0; Second < 900 && M.World.FindObject(Fruit) != nullptr; ++Second)
		{
			Run(M.World, 1.0);
		}
		++GiftsToFriend;
	}
	const double Friend = M.World.GetSnaggleAt(0).Trust;
	SIM_CHECK(Friend >= 0.7);
	SIM_CHECK(GiftsToFriend >= 4);   // Slowly.

	// A friend may be scratched, and stays.
	M.World.MoveHand(M.Area, M.World.GetSnaggleAt(0).Position);
	Run(M.World, 3.0);
	M.World.MoveHand(M.Area, M.World.GetSnaggleAt(0).Position);
	SIM_CHECK(M.World.ScratchSnaggle(0));
	SIM_CHECK(!M.World.ScratchSnaggle(0));   // Too soon after.
	SIM_CHECK(M.World.GetSnaggleAt(0).Trust > Friend);

	Run(M.World, 3.0);
	M.World.MoveHand(M.Area, M.World.GetSnaggleAt(0).Position);
	const FVec2 Before = M.World.GetSnaggleAt(0).Position;
	const double Trust = M.World.GetSnaggleAt(0).Trust;
	SIM_CHECK(M.World.SlapSnaggle(0));
	SIM_CHECK(M.World.GetSnaggleAt(0).Trust < Trust - 0.2);
	SIM_CHECK(M.World.GetSnaggleAt(0).Doing == ESnaggleDoing::Leaving);
	Run(M.World, 3.0);
	const FVec2 After = M.World.GetSnaggleAt(0).Position;
	SIM_CHECK(std::hypot(After.X - Before.X, After.Y - Before.Y) > 1.0);
}

SIM_TEST(Snaggle_AStrangeHandWakesItAndAKnownOneDoesNot)
{
	for (int Known = 0; Known < 2; ++Known)
	{
		FMeadow M(8);
		FSnaggle& S = const_cast<FSnaggle&>(M.World.GetSnaggleAt(0));
		S.Tiredness = 1.0;
		S.Hunger = 0.1;
		for (int Second = 0; Second < 600 && S.Doing != ESnaggleDoing::Sleeping; ++Second)
		{
			Run(M.World, 1.0);
		}
		SIM_CHECK(M.World.GetSnaggleAt(0).Doing == ESnaggleDoing::Sleeping);
		S.Trust = Known == 1 ? 0.5 : 0.0;
		S.Tiredness = 0.9;

		// A hand beside it is not enough.
		const FVec2 Lair = M.World.GetSnaggleAt(0).Position;
		M.World.MoveHand(M.Area, FVec2{Lair.X + 0.5, Lair.Y});
		Run(M.World, 5.0);
		SIM_CHECK(M.World.GetSnaggleAt(0).Doing == ESnaggleDoing::Sleeping);

		const int Warned = M.World.GetSnaggleAt(0).TimesWarned;
		SIM_CHECK(M.World.ScratchSnaggle(0));
		SIM_CHECK((M.World.GetSnaggleAt(0).Doing == ESnaggleDoing::Sleeping) == (Known == 1));
		Run(M.World, 3.0);
		SIM_CHECK(M.World.GetSnaggleAt(0).TimesWarned == Warned + (Known == 1 ? 0 : 1));
		SIM_CHECK((M.World.GetSnaggleAt(0).Doing == ESnaggleDoing::Sleeping) == (Known == 1));
	}
}

SIM_TEST(Snaggle_FoodItFindsByItselfIsNoGift)
{
	FMeadow M(9);
	M.World.AddObject(M.Types.Fruit, M.Area, FVec2{2.0, 0.0});
	M.World.MoveHand(M.Area, FVec2{2.0, 4.0});
	Run(M.World, 900.0);
	SIM_CHECK(M.World.GetSnaggleAt(0).BitesEaten > 0);
	SIM_CHECK(M.World.GetSnaggleAt(0).Trust <= 0.0);
}

SIM_TEST(Snaggle_ASavedOneCarriesOnTheSame)
{
	FWorld World(10);
	const SimOpenValley::FOpenValley Valley = SimOpenValley::Build(World);
	SimOpenValley::AddSnaggle(World, Valley);
	World.AddCreature(SimGenome::MakeStarter(0), ESex::Male, Valley.Green, World.GetArea(Valley.Green).Setup.Centre);
	Run(World, 1500.0);
	const std::vector<std::uint8_t> Bytes = BytesOf(World);
	FWorld Copy;
	SIM_CHECK(Copy.Load(Bytes.data(), Bytes.size()) == ELoadResult::Ok);
	SIM_CHECK(Copy.GetSnaggleCount() == 1);
	Run(World, 1200.0);
	Run(Copy, 1200.0);
	SIM_CHECK(BytesOf(World) == BytesOf(Copy));
}

SIM_TEST(Snaggle_SwitchedOffItIsNotInTheWorld)
{
	// A world whose Snaggle is off goes exactly as one that has none.
	FWorld With(11);
	FWorld Without(11);
	for (FWorld* World : {&With, &Without})
	{
		const SimOpenValley::FOpenValley Valley = SimOpenValley::Build(*World);
		World->AddCreature(SimGenome::MakeStarter(0), ESex::Female, Valley.Places.Tangle, World->GetArea(Valley.Places.Tangle).Setup.Centre);
		if (World == &With)
		{
			SimOpenValley::AddSnaggle(*World, Valley);
			World->SetSnagglesOn(false);
		}
	}
	SIM_CHECK(With.GetSnaggleCount() == 0);
	SIM_CHECK(With.HasSnaggles() && !Without.HasSnaggles());
	SIM_CHECK(!With.ScratchSnaggle(0) && !With.SlapSnaggle(0));
	Run(With, 1800.0);
	Run(Without, 1800.0);
	const FWorldCreature& A = With.GetCreatureAt(0);
	const FWorldCreature& B = Without.GetCreatureAt(0);
	SIM_CHECK(std::fabs(A.Position.X - B.Position.X) + std::fabs(A.Position.Y - B.Position.Y) <= 0.0);
	SIM_CHECK(A.BitesEaten == B.BitesEaten);
	With.SetSnagglesOn(true);
	SIM_CHECK(With.GetSnaggleCount() == 1);
}

SIM_TEST(Snaggle_ThePlayersMouseScratchesAndSlapsIt)
{
	FMeadow M(12);
	FPlaySession Session(M.World);
	const FVec2 Start = M.World.GetSnaggleAt(0).Position;
	FPlayPointer Pointer = Session.PickAt(FVec2{Start.X + 0.4, Start.Y});
	SIM_CHECK(Pointer.SnaggleId == 0);
	SIM_CHECK(Pointer.CreatureId == SimWorld::NoCreature && Pointer.ObjectId == SimWorld::NoObject);
	SIM_CHECK(Session.PickAt(FVec2{Start.X + 2.0, Start.Y}).SnaggleId == -1);

	// Rubbed to and fro.
	Session.MovePointer(Pointer);
	Session.Press();
	for (int Move = 0; Move < 40; ++Move)
	{
		Pointer.Position.X = Start.X + (Move % 2 == 0 ? 0.3 : -0.3);
		Session.MovePointer(Pointer);
	}
	Session.Release();
	SIM_CHECK(Session.TakeDeed() == EHandDeed::Scratched);
	SIM_CHECK(M.World.GetSnaggleAt(0).Trust > 0.0);

	for (int Step = 0; Step < 60; ++Step)
	{
		M.World.Step();
	}
	const FVec2 Now = M.World.GetSnaggleAt(0).Position;
	Session.MovePointer(Session.PickAt(Now));
	Session.Press();
	Session.Release();
	SIM_CHECK(Session.TakeDeed() == EHandDeed::Slapped);
	SIM_CHECK(M.World.GetSnaggleAt(0).bLastTouchWasSlap);
}

namespace
{
	// So small that whoever is in it is always too close. One grown wembit, or
	// one just hatched, and a Snaggle.
	struct FPen
	{
		FWorld World;
		int Wembit = SimWorld::NoCreature;

		FPen(std::uint64_t Seed, bool bGrown)
			: World(Seed)
		{
			SimWorldKit::AddStandardTypes(World);
			FAreaSetup Setup;
			Setup.HalfSize = FVec2{0.5, 0.5};
			const int Area = World.AddArea(Setup);
			World.AddSnaggle(Area, FVec2{-0.4, 0.0});
			Wembit = World.AddCreature(SimGenome::MakeStarter(0), ESex::Female, Area, FVec2{0.4, 0.0});
			if (bGrown)
			{
				World.FindCreature(Wembit)->Creature.GetChemistry().Set(EChemical::Age, 0.3);
			}
		}

		double Get(EChemical Chemical)
		{
			return World.FindCreature(Wembit)->Creature.GetChemistry().Get(Chemical);
		}
	};
}

SIM_TEST(Snaggle_ChargesOnlyAfterWarningsAndTheChargeInjures)
{
	FPen Pen(21, true);
	Pen.World.Step();
	SIM_CHECK(Pen.World.FindCreature(Pen.Wembit)->Creature.GetStage() == ELifeStage::Adult);
	ESnaggleDoing Before = ESnaggleDoing::Resting;
	bool bAlwaysWarned = true;
	int Step = 0;
	while (Step < 600 * 20 && Pen.World.GetSnaggleAt(0).TimesStruck == 0)
	{
		Pen.World.Step();
		++Step;
		const FSnaggle& S = Pen.World.GetSnaggleAt(0);
		if (S.Doing == ESnaggleDoing::Charging && Before != ESnaggleDoing::Charging)
		{
			bAlwaysWarned = bAlwaysWarned && Before == ESnaggleDoing::Warning;
		}
		Before = S.Doing;
	}
	const FSnaggle& S = Pen.World.GetSnaggleAt(0);
	SIM_CHECK(S.TimesStruck == 1);
	SIM_CHECK(S.TimesWarned >= 2);      // The first warning that nobody takes is let go.
	SIM_CHECK(bAlwaysWarned);
	SIM_CHECK(S.Temper <= 0.0);
	SIM_CHECK(Pen.Get(EChemical::Health) < 0.85 && Pen.Get(EChemical::Health) > 0.7);
	SIM_CHECK(Pen.Get(EChemical::Pain) > 0.3);
	SIM_CHECK(Pen.World.FindCreature(Pen.Wembit)->Creature.GetWariness(EObjectKind::Critter) > 0.45);
}

SIM_TEST(Snaggle_CanKillAWeakOneAndTheRecordSaysSo)
{
	FPen Pen(22, true);
	Pen.World.FindCreature(Pen.Wembit)->Creature.GetChemistry().Set(EChemical::Health, 0.15);
	Run(Pen.World, 600.0);
	const FLifeRecord* Record = Pen.World.FindRecord(Pen.Wembit);
	SIM_CHECK(Record != nullptr && Record->bDead);
	SIM_CHECK(Record != nullptr && Record->Cause == ECauseOfDeath::Snaggle);
}

SIM_TEST(Snaggle_NeverChargesTheYoung)
{
	FPen Pen(23, false);
	Run(Pen.World, 900.0);
	SIM_CHECK(Pen.World.FindCreature(Pen.Wembit)->Creature.GetStage() == ELifeStage::Baby);
	SIM_CHECK(Pen.World.GetSnaggleAt(0).TimesWarned >= 3);
	SIM_CHECK(Pen.World.GetSnaggleAt(0).TimesCharged == 0);
}

SIM_TEST(Snaggle_HarmlessOnesWarnAndNeverCharge)
{
	FPen Pen(21, true);
	Pen.World.SetSnagglesHarmless(true);
	Run(Pen.World, 900.0);
	SIM_CHECK(Pen.World.GetSnaggleAt(0).TimesWarned >= 3);
	SIM_CHECK(Pen.World.GetSnaggleAt(0).TimesCharged == 0);

	// The setting is saved with the world.
	const std::vector<std::uint8_t> Bytes = BytesOf(Pen.World);
	FWorld Copy;
	SIM_CHECK(Copy.Load(Bytes.data(), Bytes.size()) == ELoadResult::Ok);
	SIM_CHECK(Copy.AreSnagglesHarmless());
}

SIM_TEST(Snaggle_RaidsFoodThatWembitsAreAtAndCarriesItOff)
{
	// 0: alone with the food. 1: a wembit beside it. 2: so too, but it is the
	// caretaker's friend. 3: the hand slaps it on its way home.
	for (int Case = 0; Case < 4; ++Case)
	{
		FMeadow M(31);
		const int Fruit = M.World.AddObject(M.Types.Fruit, M.Area, FVec2{4.0, 0.0});
		const int Wembit = Case > 0 ? M.World.AddCreature(SimGenome::MakeStarter(0), ESex::Female, M.Area, FVec2{5.0, 0.5}) : SimWorld::NoCreature;
		FSnaggle& S = const_cast<FSnaggle&>(M.World.GetSnaggleAt(0));
		S.Hunger = 0.7;
		S.Trust = Case == 2 ? 0.8 : 0.0;
		bool bRaided = false;
		bool bCarried = false;
		bool bInMouth = true;
		double AteAt = -1.0;
		for (int Step = 0; Step < 30 * 20 && AteAt < 0.0; ++Step)
		{
			if (Wembit != SimWorld::NoCreature && !bCarried)
			{
				M.World.FindCreature(Wembit)->Position = FVec2{5.0, 0.5};
			}
			M.World.Step();
			bRaided = bRaided || S.Doing == ESnaggleDoing::Raiding;
			if (S.Doing == ESnaggleDoing::CarryingOff)
			{
				const FVec2 At = M.World.FindObject(Fruit)->Position;
				bInMouth = bInMouth && std::hypot(At.X - S.Position.X, At.Y - S.Position.Y) < 1.0;
				if (!bCarried)
				{
					SIM_CHECK(M.World.FindCreature(Wembit)->Creature.GetChemistry().Get(EChemical::Fear) > 0.15);
				}
				bCarried = true;
				if (Case == 3 && S.Position.X < 2.0)
				{
					SIM_CHECK(M.World.MoveHand(M.Area, FVec2{S.Position.X, S.Position.Y + 0.5}));
					SIM_CHECK(M.World.SlapSnaggle(0));
					break;
				}
			}
			AteAt = S.BitesEaten > 0 ? S.Position.X + 100.0 : -1.0;
		}
		if (Case == 0 || Case == 2)
		{
			SIM_CHECK(!bRaided && !bCarried);
			SIM_CHECK(Case == 2 || S.BitesEaten > 0);
			continue;
		}
		SIM_CHECK(bRaided && bCarried && bInMouth);
		if (Case == 1)
		{
			SIM_CHECK(AteAt > 0.0 && AteAt - 100.0 < 1.0); // Well away from where it was.
		}
		else
		{
			const FVec2 Fell = M.World.FindObject(Fruit)->Position;
			Run(M.World, 3.0);
			SIM_CHECK(S.Doing == ESnaggleDoing::Leaving && S.BitesEaten == 0);
			SIM_CHECK(std::hypot(M.World.FindObject(Fruit)->Position.X - Fell.X, M.World.FindObject(Fruit)->Position.Y - Fell.Y) < 0.01);
		}
	}
}

SIM_TEST(Snaggle_DropsItsLootWhenTwoScoldItAndNotForOne)
{
	for (int Scolders = 1; Scolders <= 3; ++Scolders)
	{
		FMeadow M(33);
		const int Fruit = M.World.AddObject(M.Types.Fruit, M.Area, FVec2{6.0, 0.0});
		std::vector<int> Ids;
		for (int Index = 0; Index < Scolders; ++Index)
		{
			Ids.push_back(M.World.AddCreature(SimGenome::MakeStarter(Index % 3), ESex::Female, M.Area, FVec2{7.0, 1.0 * Index - 1.0}));
			M.World.FindCreature(Ids.back())->Creature.GetChemistry().Set(EChemical::Age, 0.3);
		}
		FSnaggle& S = const_cast<FSnaggle&>(M.World.GetSnaggleAt(0));
		S.Hunger = 0.7;
		M.World.Step();
		int Scolded = 0;
		bool bCarried = false;
		double Closest = 100.0;
		for (int Step = 0; Step < 30 * 20 && !(bCarried && S.Doing != ESnaggleDoing::CarryingOff); ++Step)
		{
			for (int Index = 0; Index < Scolders && !bCarried; ++Index)
			{
				FWorldCreature& Body = *M.World.FindCreature(Ids[static_cast<std::size_t>(Index)]);
				Body.Position = FVec2{7.0, 1.0 * Index - 1.0};
				Body.Creature.GetChemistry().Set(EChemical::Fear, 0.0);
			}
			const bool bHadIt = bCarried;
			M.World.Step();
			bCarried = bCarried || S.Doing == ESnaggleDoing::CarryingOff;
			for (const int Id : Ids)
			{
				const FWorldCreature& Body = *M.World.FindCreature(Id);
				if (bHadIt && M.World.GetScoldedId(Body) == 0)
				{
					++Scolded;
					Closest = std::fmin(Closest, Body.bWalkedLastStep ? std::hypot(Body.Position.X - S.Position.X, Body.Position.Y - S.Position.Y) : Closest);
				}
			}
		}
		SIM_CHECK(bCarried && Scolded > 20);
		SIM_CHECK(Closest > 2.2);
		if (Scolders == 1)
		{
			SIM_CHECK(S.Doing == ESnaggleDoing::Eating);
		}
		else
		{
			SIM_CHECK(S.Doing == ESnaggleDoing::Leaving && S.BitesEaten == 0 && M.World.FindObject(Fruit) != nullptr);
		}
	}
}

SIM_TEST(Snaggle_ShouldersAsideWhoeverIsInItsWay)
{
	for (int Side = 0; Side < 3; ++Side)
	{
		FMeadow M(35);
		M.World.AddObject(M.Types.Fruit, M.Area, FVec2{6.0, 0.0});
		const FVec2 InTheWay{2.0, 0.1 * Side - 0.1};
		const int Id = M.World.AddCreature(SimGenome::MakeStarter(0), ESex::Female, M.Area, InTheWay);
		FSnaggle& S = const_cast<FSnaggle&>(M.World.GetSnaggleAt(0));
		S.Hunger = 0.7;
		double Closest = 100.0;
		double Health = 1.0;
		for (int Step = 0; Step < 20 * 20 && S.Position.X < 4.0; ++Step)
		{
			// It would stand there, but for the Snaggle.
			FWorldCreature& Body = *M.World.FindCreature(Id);
			if (S.Position.X < 1.0)
			{
				Body.Position = InTheWay;
				S.CalmUntilStep = 1000000;
			}
			M.World.Step();
			Closest = std::fmin(Closest, std::hypot(Body.Position.X - S.Position.X, Body.Position.Y - S.Position.Y));
			Health = std::fmin(Health, Body.Creature.GetChemistry().Get(EChemical::Health));
		}
		SIM_CHECK(S.Position.X >= 4.0);
		SIM_CHECK(Closest > 0.55);
		SIM_CHECK(Health > 0.99);
	}
}

SIM_TEST(Snaggle_GoesRoundOneThatSleepsAndPushesNobodyOffTheDeck)
{
	for (int Case = 0; Case < 2; ++Case)
	{
		FMeadow M(36);
		M.World.AddObject(M.Types.Fruit, M.Area, FVec2{6.0, 0.0});
		const int Id = M.World.AddCreature(SimGenome::MakeStarter(0), ESex::Female, M.Area, FVec2{2.0, 0.05});
		FSnaggle& S = const_cast<FSnaggle&>(M.World.GetSnaggleAt(0));
		S.Hunger = 0.7;
		M.World.FindCreature(Id)->Creature.GetChemistry().Set(Case == 0 ? EChemical::Tiredness : EChemical::Health, Case == 0 ? 1.0 : 0.0);
		for (int Step = 0; Step < 60 * 20 && Case == 0 && !M.World.FindCreature(Id)->Creature.IsSleeping(); ++Step)
		{
			S.Position = FVec2{-3.0, 0.0};
			M.World.Step();
		}
		FWorldCreature& Body = *M.World.FindCreature(Id);
		Body.Position = FVec2{2.0, 0.05};
		S.Position = FVec2{-3.0, 0.0};
		double Closest = 100.0;
		for (int Step = 0; Step < 30 * 20 && S.Position.X < 4.0; ++Step)
		{
			M.World.Step();
			Closest = std::fmin(Closest, std::hypot(Body.Position.X - S.Position.X, Body.Position.Y - S.Position.Y));
		}
		SIM_CHECK(S.Position.X >= 4.0);
		SIM_CHECK(Closest > 0.55);
		SIM_CHECK(std::hypot(Body.Position.X - 2.0, Body.Position.Y - 0.05) < 0.01 || !(Body.Creature.IsSleeping() || Body.Creature.IsDead()));
	}

	// Up on the deck, with its back to the edge.
	FWorld World(37);
	const SimOpenValley::FOpenValley Valley = SimOpenValley::Build(World);
	SimOpenValley::AddSnaggle(World, Valley);
	const FAreaSetup Deck = World.GetArea(Valley.Deck).Setup;
	const FVec2 Edge{Deck.Centre.X + Deck.HalfSize.X - 0.1, Deck.Centre.Y};
	const int Id = World.AddCreature(SimGenome::MakeStarter(0), ESex::Female, Valley.Deck, Edge);
	FSnaggle& S = const_cast<FSnaggle&>(World.GetSnaggleAt(0));
	for (int Step = 0; Step < 20 * 20; ++Step)
	{
		S.Area = Valley.Deck;
		S.Position = FVec2{Edge.X - 0.5, Deck.Centre.Y + 0.1 * (Step % 20) - 1.0};
		World.Step();
		const FWorldCreature& Body = *World.FindCreature(Id);
		const FAreaSetup Setup = World.GetArea(Body.Area).Setup;
		SIM_CHECK(std::fabs(Body.Position.X - Setup.Centre.X) <= Setup.HalfSize.X + 1e-9 && std::fabs(Body.Position.Y - Setup.Centre.Y) <= Setup.HalfSize.Y + 1e-9);
	}
}

SIM_TEST(Snaggle_ASaveInTheMiddleOfARaidCarriesOnExactly)
{
	// Saved while it runs in, and while it is scolded for what it carries off.
	for (int Case = 0; Case < 2; ++Case)
	{
		FMeadow M(33);
		M.World.AddObject(M.Types.Fruit, M.Area, FVec2{6.0, 0.0});
		const int Id = M.World.AddCreature(SimGenome::MakeStarter(0), ESex::Female, M.Area, FVec2{7.0, 0.0});
		M.World.FindCreature(Id)->Creature.GetChemistry().Set(EChemical::Age, 0.3);
		FSnaggle& S = const_cast<FSnaggle&>(M.World.GetSnaggleAt(0));
		S.Hunger = 0.7;
		bool bThere = false;
		for (int Step = 0; Step < 30 * 20 && !bThere; ++Step)
		{
			FWorldCreature& Body = *M.World.FindCreature(Id);
			if (S.Doing != ESnaggleDoing::CarryingOff)
			{
				Body.Position = FVec2{7.0, 0.0};
				Body.Creature.GetChemistry().Set(EChemical::Fear, 0.0);
			}
			M.World.Step();
			bThere = Case == 0 ? S.Doing == ESnaggleDoing::Raiding : M.World.GetScoldedId(Body) == 0;
		}
		SIM_CHECK(bThere);
		const std::vector<std::uint8_t> Saved = BytesOf(M.World);
		FWorld Copy;
		SIM_CHECK(Copy.Load(Saved.data(), Saved.size()) == ELoadResult::Ok);
		Run(M.World, 120.0);
		Run(Copy, 120.0);
		SIM_CHECK(BytesOf(Copy) == BytesOf(M.World));
	}
}

SIM_TEST(Snaggle_GoesRoundAPlantAndEatsWhatLiesAtItsFoot)
{
	// 0: the plant stands in the way. 1 to 3: the fruit lies before it, in it and behind it.
	const double FruitAt[4] = { 6.0, 1.6, 2.0, 2.4 };
	for (int Case = 0; Case < 4; ++Case)
	{
		FMeadow M(38);
		M.World.AddObject(M.Types.FruitPlant, M.Area, FVec2{2.0, 0.0});
		M.World.AddObject(M.Types.Fruit, M.Area, FVec2{FruitAt[Case], 0.0});
		FSnaggle& S = const_cast<FSnaggle&>(M.World.GetSnaggleAt(0));
		S.Hunger = 0.7;
		double Closest = 100.0;
		for (int Step = 0; Step < 60 * 20 && S.BitesEaten == 0; ++Step)
		{
			M.World.Step();
			Closest = std::fmin(Closest, std::hypot(S.Position.X - 2.0, S.Position.Y));
		}
		SIM_CHECK(S.BitesEaten > 0);
		SIM_CHECK(Closest > 0.7);
	}
}

SIM_TEST(Snaggle_GetsPastAPlantThatSomebodySleepsUnder)
{
	// The two are so close together that it does not fit between, at every slant to its way.
	for (int Case = 0; Case < 12; ++Case)
	{
		FMeadow M(39);
		M.World.AddObject(M.Types.FruitPlant, M.Area, FVec2{2.5, 0.0});
		M.World.AddObject(M.Types.Fruit, M.Area, FVec2{6.0, 0.0});
		const double Way = 6.283185307 * Case / 12.0;
		const FVec2 Bed{2.5 + 0.9 * std::cos(Way), 0.9 * std::sin(Way)};
		const int Id = M.World.AddCreature(SimGenome::MakeStarter(0), ESex::Female, M.Area, Bed);
		FSnaggle& S = const_cast<FSnaggle&>(M.World.GetSnaggleAt(0));
		S.Hunger = 0.7;
		double Closest = 100.0;
		for (int Step = 0; Step < 60 * 20 && S.BitesEaten == 0; ++Step)
		{
			FWorldCreature& Sleeper = *M.World.FindCreature(Id);
			Sleeper.Position = Bed;
			Sleeper.Creature.GetChemistry().Set(EChemical::Health, 0.0); // It lies there for good.
			M.World.Step();
			Closest = std::fmin(Closest, std::hypot(S.Position.X - 2.5, S.Position.Y));
		}
		SIM_CHECK(S.BitesEaten > 0);
		SIM_CHECK(Closest > 0.6);
	}
}

namespace
{
	// The meadow with an egg that lies 8 metres from the Snaggle and its den.
	struct FEggMeadow : FMeadow
	{
		int Egg = SimWorld::NoObject;
		FSnaggle& S;

		explicit FEggMeadow(int MotherId = SimWorld::NoCreature, double SecondsToHatch = 3000.0)
			: FMeadow(33), S(const_cast<FSnaggle&>(World.GetSnaggleAt(0)))
		{
			Egg = World.AddEgg(SimGenome::MakeStarter(0), ESex::Female, Area, FVec2{5.0, 0.0}, SecondsToHatch, MotherId);
			S.Hunger = 0.0;
			World.Step();
		}

		int AddGrown(FVec2 Position)
		{
			const int Id = World.AddCreature(SimGenome::MakeStarter(1), ESex::Female, Area, Position);
			World.FindCreature(Id)->Creature.GetChemistry().Set(EChemical::Age, 0.3);
			return Id;
		}

		bool RunUntil(ESnaggleDoing Doing, double Seconds)
		{
			for (int Step = 0; Step < Seconds * 20.0 && S.Doing != Doing; ++Step)
			{
				World.Step();
			}
			return S.Doing == Doing;
		}

		double EggFrom(FVec2 Place) const
		{
			const FWorldObject* Shell = World.FindObject(Egg);
			return Shell != nullptr ? std::hypot(Shell->Position.X - Place.X, Shell->Position.Y - Place.Y) : 1000.0;
		}
	};
}

SIM_TEST(Snaggle_TakesAnEggNobodyGuardsToItsDenAndKeepsItWhole)
{
	FEggMeadow M;
	SIM_CHECK(M.RunUntil(ESnaggleDoing::CarryingEgg, 60.0));
	int Told = 0;
	for (int Index = 0; Index < M.World.GetEventCount(); ++Index)
	{
		const FWorldEvent& Event = M.World.GetEventAt(Index);
		Told += Event.Type == EWorldEvent::SnaggleTookEgg && Event.bNotice && Event.ObjectId == M.Egg ? 1 : 0;
	}
	SIM_CHECK(Told == 1);
	SIM_CHECK(M.RunUntil(ESnaggleDoing::Resting, 60.0));
	SIM_CHECK(M.EggFrom(M.S.Den) < 2.0);
	// Hungry, with nothing else in the meadow, it still does not eat it, and it does not carry it about.
	const FVec2 Lies = M.World.FindObject(M.Egg)->Position;
	M.S.Hunger = 0.9;
	Run(M.World, 1500.0);
	SIM_CHECK(M.World.GetEggCount() == 1 && M.EggFrom(Lies) < 0.001);
	SIM_CHECK(M.S.BitesEaten == 0 && M.S.TimesTookEgg == 1);
	// And it hatches there.
	Run(M.World, 1500.0);
	SIM_CHECK(M.World.GetEggCount() == 0 && M.World.GetLivingCreatureCount() == 1);
}

SIM_TEST(Snaggle_LeavesAGuardedEggAlone)
{
	// 0 a grown wembit, 1 one that sleeps, 2 a baby, 3 the hand, 4 a Snaggle that trusts the caretaker.
	for (int Case = 0; Case < 5; ++Case)
	{
		FEggMeadow M;
		const FVec2 Beside{7.5, 0.0};
		const int Id = Case <= 1 ? M.AddGrown(Beside) : Case == 2 ? M.World.AddCreature(SimGenome::MakeStarter(1), ESex::Female, M.Area, Beside) : -1;
		bool bTaken = false;
		for (int Step = 0; Step < 40 * 20 && !bTaken; ++Step)
		{
			if (Id >= 0)
			{
				FWorldCreature& Body = *M.World.FindCreature(Id);
				Body.Position = Beside;
				Body.Creature.GetChemistry().Set(EChemical::Fear, 0.0);
				Body.Creature.GetChemistry().Set(EChemical::Tiredness, Case == 1 ? 1.0 : 0.0);
			}
			if (Case == 3)
			{
				M.World.MoveHand(M.Area, Beside);
			}
			M.S.Trust = Case == 4 ? 0.8 : 0.0;
			M.World.Step();
			bTaken = M.S.Doing == ESnaggleDoing::CarryingEgg;
		}
		SIM_CHECK(bTaken == (Case == 1 || Case == 2));
	}
}

SIM_TEST(Snaggle_AnEggInALitCottageIsSafe)
{
	FWorld World(5);
	const SimOpenValley::FOpenValley Valley = SimOpenValley::Build(World);
	SimOpenValley::AddSnaggle(World, Valley);
	const int Homes[2] = {Valley.Places.Cradle, Valley.RestCottage};
	int Eggs[2] = {};
	for (int Index = 0; Index < 2; ++Index)
	{
		Eggs[Index] = World.AddEgg(SimGenome::MakeStarter(0), ESex::Female, Homes[Index], World.GetArea(Homes[Index]).Setup.Centre, 1.0e6);
	}
	Run(World, 2.0 * 3600.0);
	for (int Index = 0; Index < 2; ++Index)
	{
		const FWorldObject* Shell = World.FindObject(Eggs[Index]);
		const FVec2 Middle = World.GetArea(Homes[Index]).Setup.Centre;
		SIM_CHECK(Shell != nullptr && Shell->Area == Homes[Index] && std::hypot(Shell->Position.X - Middle.X, Shell->Position.Y - Middle.Y) < 0.001);
	}
	SIM_CHECK(World.GetSnaggleAt(0).TimesTookEgg == 0);
}

SIM_TEST(Snaggle_TheHandTakesTheEggBackFromItsMouthAndFromItsDen)
{
	for (int Case = 0; Case < 2; ++Case)
	{
		FEggMeadow M;
		SIM_CHECK(M.RunUntil(ESnaggleDoing::CarryingEgg, 60.0));
		if (Case == 1)
		{
			SIM_CHECK(M.RunUntil(ESnaggleDoing::Resting, 60.0));
		}
		SIM_CHECK(M.World.MoveHand(M.Area, M.World.FindObject(M.Egg)->Position) && M.World.PickUp(M.Egg));
		Run(M.World, 1.0);
		SIM_CHECK(M.S.Doing != ESnaggleDoing::CarryingEgg);
		SIM_CHECK(M.World.MoveHand(M.Area, FVec2{8.0, 5.0}) && M.World.PutDown());
		Run(M.World, 600.0);
		SIM_CHECK(M.World.GetEggCount() == 1 && M.EggFrom(FVec2{8.0, 5.0}) < 0.5);
	}
}

SIM_TEST(Snaggle_LaysTheEggDownWholeWhenItsMotherScolds)
{
	FEggMeadow M(0);
	const int Mother = M.AddGrown(FVec2{9.5, 0.0});
	SIM_CHECK(Mother == 0);
	M.S.Den = FVec2{-9.0, 0.0}; // Far enough that she has the time.
	for (int Step = 0; Step < 60 * 20 && M.S.Doing != ESnaggleDoing::CarryingEgg; ++Step)
	{
		M.World.FindCreature(Mother)->Position = FVec2{9.5, 0.0};
		M.World.Step();
	}
	SIM_CHECK(M.S.Doing == ESnaggleDoing::CarryingEgg);
	for (int Step = 0; Step < 10 * 20 && M.S.Doing == ESnaggleDoing::CarryingEgg; ++Step)
	{
		FWorldCreature& Body = *M.World.FindCreature(Mother);
		Body.Position = FVec2{M.S.Position.X + 3.0, 0.0};
		Body.Creature.GetChemistry().Set(EChemical::Fear, 0.0);
		M.World.Step();
	}
	SIM_CHECK(M.S.Doing == ESnaggleDoing::Leaving);
	SIM_CHECK(M.World.GetEggCount() == 1 && M.EggFrom(M.S.Den) > 3.0);
}

SIM_TEST(Snaggle_ASaveWhileItStealsAnEggCarriesOnExactly)
{
	for (const ESnaggleDoing Doing : {ESnaggleDoing::SeekingEgg, ESnaggleDoing::CarryingEgg})
	{
		FEggMeadow M(SimWorld::NoCreature, 60.0);
		SIM_CHECK(M.RunUntil(Doing, 60.0));
		const std::vector<std::uint8_t> Saved = BytesOf(M.World);
		FWorld Copy;
		SIM_CHECK(Copy.Load(Saved.data(), Saved.size()) == ELoadResult::Ok);
		Run(M.World, 120.0);
		Run(Copy, 120.0);
		SIM_CHECK(BytesOf(Copy) == BytesOf(M.World));
	}
}

SIM_TEST(Snaggle_ItsGameCanBeWatched)
{
	// A wembit sees the game from where it is safe, and only while there is one. Not asleep, too close or too far off.
	int Watched = 0;
	int Wrong = 0;
	for (int Seed = 0; Seed < 4; ++Seed)
	{
		FWorld World(400 + static_cast<std::uint64_t>(Seed));
		const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
		FAreaSetup Setup;
		Setup.HalfSize = FVec2{8.0, 8.0};
		const int Meadow = World.AddArea(Setup);
		World.AddSnaggle(Meadow, FVec2{-3.0, 0.0});
		World.AddObject(Types.Toy, Meadow, FVec2{1.0, 0.0});
		const int Id = World.AddCreature(SimGenome::MakeStarter(1), ESex::Female, Meadow, FVec2{7.0, 7.0});
		for (int Step = 0; Step < 400 * 20; ++Step)
		{
			World.Step();
			const FSnaggle& Snaggle = World.GetSnaggleAt(0);
			FWorldCreature& Body = *World.FindCreature(Id);
			const double East = Snaggle.Position.X > 0.0 ? -1.0 : 1.0;
			const bool bPlays = Snaggle.Doing == ESnaggleDoing::Playing;
			const bool bAwake = !Body.Creature.IsSleeping();
			const FVec2 Was = Body.Position;
			for (const double Far : { 1.0, 5.0, 9.5 })
			{
				Body.Position = FVec2{Snaggle.Position.X + East * Far, Snaggle.Position.Y};
				const bool bShould = bPlays && bAwake && Far == 5.0;
				Wrong += (World.FindGameToWatch(Body) == 0) != bShould;
				Watched += bShould;
			}
			Body.Position = Was;
		}
	}
	SIM_CHECK(Watched > 100);
	SIM_CHECK(Wrong == 0);
}

SIM_TEST(World_ATiredOneGoesToABedToSleep)
{
	// 0 no bed, 1 a bed 4 m away, 2 the same, but asleep on every place in it already.
	double InBed[3] = {};
	double Slept[3] = {};
	for (int Case = 0; Case < 3; ++Case)
	{
		for (int Seed = 0; Seed < 6; ++Seed)
		{
			FWorld World(700 + static_cast<std::uint64_t>(Seed));
			const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
			FAreaSetup Setup;
			Setup.HalfSize = FVec2{8.0, 8.0};
			const int Meadow = World.AddArea(Setup);
			const FVec2 Bed{2.0, 0.0};
			if (Case > 0)
			{
				World.AddObject(Types.Bed, Meadow, Bed);
			}
			const int Id = World.AddCreature(SimGenome::MakeStarter(Seed % 5), ESex::Female, Meadow, FVec2{-2.0, 0.0});
			std::vector<int> Others;
			for (int Other = 0; Case == 2 && Other < 3; ++Other)
			{
				const double Way = 2.0 * 3.14159265 * Other / 3.0;
				Others.push_back(World.AddCreature(SimGenome::MakeStarter(1), ESex::Female, Meadow, FVec2{Bed.X + 0.36 * std::cos(Way), Bed.Y + 0.36 * std::sin(Way)}));
			}
			for (int Step = 0; Step < 1200 * 20; ++Step)
			{
				for (const int Other : Others)
				{
					World.FindCreature(Other)->Creature.GetChemistry().Set(EChemical::Tiredness, 1.0);
				}
				World.Step();
				const FWorldCreature& Body = *World.FindCreature(Id);
				if (Body.Creature.IsSleeping())
				{
					Slept[Case] += 1.0;
					InBed[Case] += std::hypot(Body.Position.X - Bed.X, Body.Position.Y - Bed.Y) < 0.7 ? 1.0 : 0.0;
				}
			}
		}
	}
	std::printf("  in bed: none %.0f of %.0f, one %.0f of %.0f, full %.0f of %.0f\n", InBed[0], Slept[0], InBed[1], Slept[1], InBed[2], Slept[2]);
	SIM_CHECK(Slept[0] > 0.0 && Slept[1] > 0.0 && Slept[2] > 0.0);
	SIM_CHECK(InBed[1] > 0.6 * Slept[1]);
	SIM_CHECK(InBed[2] < 0.2 * Slept[2]);
}

SIM_TEST(World_ATiredOneKeepsToItsBed)
{
	// Its wishes to rest and to walk about take turns. It must not step on its bed and off it again each time.
	// 0 a little tired, 1 more so. How often it is on its way to the bed, by its wish.
	double Rests[2] = {};
	double RestsToBed[2] = {};
	double WandersSoon = 0.0;
	double WandersSoonToBed = 0.0;
	for (int Case = 0; Case < 2; ++Case)
	{
		for (int Seed = 0; Seed < 30; ++Seed)
		{
			FWorld World(900 + static_cast<std::uint64_t>(Seed));
			const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
			FAreaSetup Setup;
			Setup.HalfSize = FVec2{8.0, 8.0};
			const int Meadow = World.AddArea(Setup);
			const FVec2 Bed{2.0, 0.0};
			World.AddObject(Types.Bed, Meadow, Bed);
			const int Id = World.AddCreature(SimGenome::MakeStarter(Seed % 5), ESex::Female, Meadow, FVec2{-2.0, 0.0});
			int SinceRest = 1000;
			for (int Step = 0; Step < 1200 * 20; ++Step)
			{
				FChemistry& Chemistry = World.FindCreature(Id)->Creature.GetChemistry();
				Chemistry.Set(EChemical::Tiredness, World.FindCreature(Id)->Creature.IsSleeping() ? 0.0 : Case == 0 ? 0.27 : 0.40); // It wakes at once.
				Chemistry.Set(EChemical::Pain, 0.0);
				Chemistry.Set(EChemical::Fear, 0.0);
				World.Step();
				const FWorldCreature& Body = *World.FindCreature(Id);
				const EAction Action = Body.Creature.GetAction();
				const bool bAway = std::hypot(Body.Position.X - Bed.X, Body.Position.Y - Bed.Y) > 0.6;
				if (Body.Creature.IsSleeping() || Body.Creature.GetChemistry().GetDrive(EDrive::Hunger) > 0.28 || (Action != EAction::Rest && Action != EAction::Wander))
				{
					SinceRest = 1000;
					continue;
				}
				FWorld::FDearOne Place;
				double Facing = 0.0;
				const double ToBed = World.FindSleepPlace(Body, Place, Facing) ? 1.0 : 0.0;
				if (Action == EAction::Rest)
				{
					SinceRest = 0;
					Rests[Case] += bAway ? 1.0 : 0.0;
					RestsToBed[Case] += bAway ? ToBed : 0.0;
				}
				else if (Case == 1 && ++SinceRest < 200 && bAway)
				{
					WandersSoon += 1.0;
					WandersSoonToBed += ToBed;
				}
			}
		}
	}
	std::printf("  to bed: a little tired %.0f of %.0f, tired %.0f of %.0f, and walking about just after %.0f of %.0f\n", RestsToBed[0], Rests[0], RestsToBed[1], Rests[1], WandersSoonToBed, WandersSoon);
	SIM_CHECK(Rests[0] > 100.0 && Rests[1] > 100.0 && WandersSoon > 20.0);
	SIM_CHECK(RestsToBed[0] < 0.1 * Rests[0]);
	SIM_CHECK(RestsToBed[1] > 0.9 * Rests[1]);
	SIM_CHECK(WandersSoonToBed > 0.9 * WandersSoon);
}

SIM_TEST(Snaggle_PlaysWithABallThatNobodyIsAt)
{
	// 0 alone, 1 with a grown wembit that is awake beside the ball.
	for (int Case = 0; Case < 2; ++Case)
	{
		int Bats = 0;
		int Games = 0;
		for (int Seed = 0; Seed < 4; ++Seed)
		{
			FWorld World(400 + static_cast<std::uint64_t>(Seed));
			const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
			FAreaSetup Setup;
			Setup.HalfSize = FVec2{8.0, 8.0};
			const int Meadow = World.AddArea(Setup);
			World.AddSnaggle(Meadow, FVec2{-3.0, 0.0});
			const int Ball = World.AddObject(Types.Toy, Meadow, FVec2{1.0, 0.0});
			const int Id = Case == 1 ? World.AddCreature(SimGenome::MakeStarter(1), ESex::Female, Meadow, FVec2{3.0, 0.0}) : -1;
			FVec2 Was = World.FindObject(Ball)->Position;
			bool bPlayed = false;
			for (int Step = 0; Step < 400 * 20; ++Step)
			{
				if (Id >= 0)
				{
					FWorldCreature& Body = *World.FindCreature(Id);
					Body.Position = FVec2{Was.X + (Was.X > 0.0 ? -2.5 : 2.5), Was.Y};
					Body.Creature.GetChemistry().Set(EChemical::Tiredness, 0.0);
				}
				World.Step();
				const FVec2 Lies = World.FindObject(Ball)->Position;
				const bool bPlays = World.GetSnaggleAt(0).Doing == ESnaggleDoing::Playing;
				Games += bPlays && !bPlayed ? 1 : 0;
				const bool bBats = bPlays && std::hypot(Lies.X - Was.X, Lies.Y - Was.Y) > 0.5;
				Bats += bBats ? 1 : 0;
				const FVec2 Stands = World.GetSnaggleAt(0).Position;
				SIM_CHECK(!bBats || std::hypot(Lies.X - Stands.X, Lies.Y - Stands.Y) > 1.0); // Never into itself, at a wall either.
				SIM_CHECK(std::fabs(Lies.X) < 8.0 && std::fabs(Lies.Y) < 8.0);
				bPlayed = bPlays;
				Was = Lies;
			}
		}
		SIM_CHECK(Case == 0 ? Games >= 4 && Bats >= 2 * Games : Games == 0);
	}
}

SIM_TEST(Snaggle_OneThatIsSlappedAwakeGetsUpBeforeItRuns)
{
	FMeadow M(33);
	FSnaggle& S = const_cast<FSnaggle&>(M.World.GetSnaggleAt(0));
	S.Doing = ESnaggleDoing::Sleeping;
	S.Tiredness = 0.6;
	Run(M.World, 1.0);
	const FVec2 Lay = S.Position;
	SIM_CHECK(S.Doing == ESnaggleDoing::Sleeping);
	SIM_CHECK(M.World.MoveHand(M.Area, FVec2{Lay.X + 0.6, Lay.Y}) && M.World.SlapSnaggle(0));
	Run(M.World, 0.4);
	SIM_CHECK(S.Doing == ESnaggleDoing::Leaving && std::hypot(S.Position.X - Lay.X, S.Position.Y - Lay.Y) < 0.001);
	Run(M.World, 1.6);
	SIM_CHECK(std::hypot(S.Position.X - Lay.X, S.Position.Y - Lay.Y) > 1.0);
}
