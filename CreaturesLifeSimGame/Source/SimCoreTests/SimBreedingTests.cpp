// Breeding: mating, carrying an egg, laying, hatching, and the record of
// every life (scope doc, Step 8: Life).

#include "SimTest.h"
#include "SimClock.h"
#include "SimOpenValley.h"
#include "SimWorldKit.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace
{
	constexpr int StepsPerSecond = FSimClock::StepsPerSecond;
	constexpr int StepsPerMinute = 60 * StepsPerSecond;
	constexpr double Pi = 3.14159265358979323846;

	// A grown creature from a starter genome, well fed and healthy.
	FCreature Adult(int Starter, ESex Sex, std::uint64_t Stream)
	{
		FCreature Creature(SimGenome::MakeStarter(Starter), Sex, 77, Stream);
		Creature.GetChemistry().Set(EChemical::Age, 0.3);
		Creature.GetChemistry().Set(EChemical::Energy, 1.0);
		// One step, so that it grows into the adult it is.
		Creature.Step(FCreatureSenses());
		return Creature;
	}

	// One that is still a child. A grown one never gets young again.
	FCreature Child(int Starter, ESex Sex, std::uint64_t Stream)
	{
		FCreature Creature(SimGenome::MakeStarter(Starter), Sex, 77, Stream);
		Creature.GetChemistry().Set(EChemical::Age, 0.1);
		Creature.GetChemistry().Set(EChemical::Energy, 1.0);
		Creature.Step(FCreatureSenses());
		return Creature;
	}

	// Lets a creature live alone for a while, kept fed.
	void Live(FCreature& Creature, double Seconds)
	{
		const int Steps = static_cast<int>(Seconds * StepsPerSecond);
		for (int Step = 0; Step < Steps; ++Step)
		{
			if (Step % StepsPerMinute == 0)
			{
				Creature.GetChemistry().Set(EChemical::Energy, 1.0);
				Creature.GetChemistry().Set(EChemical::Tiredness, 0.0);
			}
			Creature.Step(FCreatureSenses());
		}
	}

	int AddRoom(FWorld& World)
	{
		FAreaSetup Room;
		Room.HalfSize = FVec2{10.0, 10.0};
		return World.AddArea(Room);
	}

	// Runs the world, keeping every living creature fed and rested, so a test
	// about breeding is not a test about finding food.
	void Run(FWorld& World, double Seconds)
	{
		const int Steps = static_cast<int>(Seconds * StepsPerSecond);
		for (int Step = 0; Step < Steps; ++Step)
		{
			if (Step % StepsPerMinute == 0)
			{
				for (int Index = 0; Index < World.GetCreatureCount(); ++Index)
				{
					FWorldCreature* Body = World.FindCreature(World.GetCreatureAt(Index).Id);
					if (Body != nullptr && !Body->Creature.IsDead())
					{
						Body->Creature.GetChemistry().Set(EChemical::Energy, 1.0);
						Body->Creature.GetChemistry().Set(EChemical::Tiredness, 0.0);
						Body->Creature.GetChemistry().Set(EChemical::Boredom, 0.0);
					}
				}
			}
			World.Step();
		}
	}

	int AddPair(FWorld& World, int Room, int& OutMale)
	{
		const int Female = World.AddCreature(Adult(0, ESex::Female, 1), Room, FVec2{-1.5, 0.0});
		OutMale = World.AddCreature(Adult(1, ESex::Male, 2), Room, FVec2{1.5, 0.0});
		World.FindCreature(Female)->Facing = 0.0;
		World.FindCreature(OutMale)->Facing = Pi;
		return Female;
	}

	void SetUrge(FWorld& World, int Id, double Urge)
	{
		World.FindCreature(Id)->Creature.GetChemistry().Set(EChemical::UrgeToMate, Urge);
	}
}

SIM_TEST(Breeding_ReadyNeedsAgeHealthFoodAndTheUrge)
{
	FCreature Mother = Adult(0, ESex::Female, 1);
	SIM_CHECK(Mother.IsBreedingAge());
	SIM_CHECK(Mother.IsReadyToMate() == false);            // No urge yet.
	Mother.GetChemistry().Set(EChemical::UrgeToMate, 0.6);
	SIM_CHECK(Mother.IsReadyToMate());

	FCreature Hungry = Mother;
	Hungry.GetChemistry().Set(EChemical::Energy, 0.2);
	SIM_CHECK(Hungry.IsReadyToMate() == false);

	FCreature Unwell = Mother;
	Unwell.GetChemistry().Set(EChemical::Health, 0.4);
	SIM_CHECK(Unwell.IsReadyToMate() == false);

	// A baby and an old creature are never ready, whatever they feel.
	FCreature Baby(SimGenome::MakeStarter(0), ESex::Female, 77, 3);
	Baby.Step(FCreatureSenses());
	Baby.GetChemistry().Set(EChemical::UrgeToMate, 1.0);
	Baby.GetChemistry().Set(EChemical::Energy, 1.0);
	SIM_CHECK(Baby.IsReadyToMate() == false);

	FCreature Old(SimGenome::MakeStarter(0), ESex::Male, 77, 4);
	Old.GetChemistry().Set(EChemical::Age, 0.9);
	Old.GetChemistry().Set(EChemical::Energy, 1.0);
	Old.Step(FCreatureSenses());
	Old.GetChemistry().Set(EChemical::UrgeToMate, 1.0);
	SIM_CHECK(Old.GetStage() == ELifeStage::Old);
	SIM_CHECK(Old.IsReadyToMate() == false);
}

SIM_TEST(Breeding_AMotherCarriesLaysAndRests)
{
	FCreature Mother = Adult(0, ESex::Female, 1);
	const FCreature Father = Adult(1, ESex::Male, 2);

	// Only a mother can conceive.
	FCreature NotAMother = Father;
	SIM_CHECK(NotAMother.Conceive(Mother.GetGenome()) == false);

	SIM_CHECK(Mother.Conceive(Father.GetGenome()));
	SIM_CHECK(Mother.IsCarryingEgg());
	SIM_CHECK(std::fabs(Mother.GetCarrySecondsLeft() - 7200.0) < 1.0);
	SIM_CHECK(Mother.Conceive(Father.GetGenome()) == false);   // One egg at a time.
	Mother.GetChemistry().Set(EChemical::UrgeToMate, 1.0);
	SIM_CHECK(Mother.IsReadyToMate() == false);

	// Not yet.
	FGenome Child;
	ESex ChildSex = ESex::Female;
	Live(Mother, 7000.0);
	SIM_CHECK(Mother.HasEggToLay() == false);
	SIM_CHECK(Mother.LayEgg(Child, ChildSex) == false);

	// After a couple of hours she lays it.
	Live(Mother, 201.0);
	SIM_CHECK(Mother.HasEggToLay());
	SIM_CHECK(Mother.LayEgg(Child, ChildSex));
	SIM_CHECK(Mother.IsCarryingEgg() == false);
	SIM_CHECK(Mother.LayEgg(Child, ChildSex) == false);

	// The child is a healthy mix: every number inside its range, and not a copy of either parent.
	FGenome Checked = Child;
	SIM_CHECK(SimGenome::Repair(Checked) == 0);
	SIM_CHECK(Child.Count == Mother.GetGenome().Count);
	SIM_CHECK(SimGenome::AreSame(Child, Mother.GetGenome()) == false);
	SIM_CHECK(SimGenome::AreSame(Child, Father.GetGenome()) == false);

	// Then she rests, and feels no urge. She has ten hours of rest to get
	// through. Kept as well fed as this, it runs down at 1.3 times the clock.
	SIM_CHECK(std::fabs(Mother.GetRestSecondsLeft() - 36000.0) < 1.0);
	Live(Mother, 3600.0);
	SIM_CHECK(std::fabs(Mother.GetRestSecondsLeft() - (36000.0 - 1.3 * 3600.0)) < 2.0);
	SIM_CHECK(Mother.GetChemistry().GetDrive(EDrive::UrgeToMate) == 0.0);
	SIM_CHECK(Mother.Conceive(Father.GetGenome()) == false);

	// When the rest is over the urge comes back, and she can conceive again.
	Live(Mother, (36000.0 - 1.3 * 3600.0) / 1.3 + 1800.0);
	SIM_CHECK(Mother.GetRestSecondsLeft() == 0.0);
	SIM_CHECK(Mother.GetChemistry().GetDrive(EDrive::UrgeToMate) > 0.5);
	SIM_CHECK(Mother.IsReadyToMate());
	SIM_CHECK(Mother.Conceive(Father.GetGenome()));
}

SIM_TEST(Breeding_AMotherRecoversOnlyWhileSheIsWellFed)
{
	// Lets her live with her energy held near a level.
	const auto LiveAt = [](FCreature& Creature, double Seconds, double Energy)
	{
		const int Steps = static_cast<int>(Seconds * StepsPerSecond);
		for (int Step = 0; Step < Steps; ++Step)
		{
			if (Step % StepsPerMinute == 0)
			{
				Creature.GetChemistry().Set(EChemical::Energy, Energy);
				Creature.GetChemistry().Set(EChemical::Tiredness, 0.0);
			}
			Creature.Step(FCreatureSenses());
		}
	};
	const auto JustLaid = []()
	{
		FCreature Mother = Adult(0, ESex::Female, 1);
		const FCreature Father = Adult(1, ESex::Male, 2);
		Mother.Conceive(Father.GetGenome());
		Live(Mother, 7201.0);
		FGenome Child;
		ESex ChildSex = ESex::Female;
		Mother.LayEgg(Child, ChildSex);
		return Mother;
	};
	const FCreature Father = Adult(1, ESex::Male, 2);

	// Fed, but never well fed: after ten hours her rest has not begun to run down.
	FCreature Hungry = JustLaid();
	SIM_CHECK(std::fabs(Hungry.GetRestSecondsLeft() - 36000.0) < 1.0);
	LiveAt(Hungry, 36000.0, 0.7);
	SIM_CHECK(std::fabs(Hungry.GetRestSecondsLeft() - 36000.0) < 1.0);
	SIM_CHECK(Hungry.Conceive(Father.GetGenome()) == false);

	// However she fares, it ends after three and a half times as long.
	LiveAt(Hungry, 2.4 * 36000.0, 0.7);
	SIM_CHECK(Hungry.GetRestSecondsLeft() > 0.0);
	LiveAt(Hungry, 0.1 * 36000.0 + 60.0, 0.7);
	SIM_CHECK(Hungry.GetRestSecondsLeft() == 0.0);
	LiveAt(Hungry, 1800.0, 0.7);
	SIM_CHECK(Hungry.IsReadyToMate() && Hungry.Conceive(Father.GetGenome()));

	// Well fed nine tenths of the time, as in a valley with food to
	// spare, her rest takes about its ten hours.
	FCreature Usual = JustLaid();
	for (int Hour = 0; Hour < 8; ++Hour)
	{
		LiveAt(Usual, 3240.0, 1.0);
		LiveAt(Usual, 360.0, 0.7);
	}
	SIM_CHECK(Usual.GetRestSecondsLeft() > 1800.0 && Usual.GetRestSecondsLeft() < 7200.0);
	LiveAt(Usual, 3240.0, 1.0);
	LiveAt(Usual, 360.0, 0.7);
	LiveAt(Usual, 3240.0, 1.0);
	SIM_CHECK(Usual.GetRestSecondsLeft() == 0.0);

	// Well fed only six tenths of the time, it takes more than two and a half times as long: about twenty-six hours.
	FCreature Crowded = JustLaid();
	for (int Hour = 0; Hour < 23; ++Hour)
	{
		LiveAt(Crowded, 2160.0, 1.0);
		LiveAt(Crowded, 1440.0, 0.7);
	}
	SIM_CHECK(Crowded.GetRestSecondsLeft() > 1800.0 && Crowded.GetRestSecondsLeft() < 7200.0);
	for (int Hour = 0; Hour < 5; ++Hour)
	{
		LiveAt(Crowded, 2160.0, 1.0);
		LiveAt(Crowded, 1440.0, 0.7);
	}
	SIM_CHECK(Crowded.GetRestSecondsLeft() == 0.0);
}

SIM_TEST(Breeding_AYoungFemaleComesIntoConditionBeforeHerFirstYoung)
{
	// A child that grows into an adult.
	const auto GrownFromAChild = [](ESex Sex)
	{
		FCreature Creature(SimGenome::MakeStarter(0), Sex, 77, 1);
		Creature.GetChemistry().Set(EChemical::Energy, 1.0);
		Creature.GetChemistry().Set(EChemical::Age, 0.1);
		Creature.Step(FCreatureSenses());
		Creature.GetChemistry().Set(EChemical::Age, 0.3);
		Creature.Step(FCreatureSenses());
		return Creature;
	};
	const FCreature Father = Adult(1, ESex::Male, 2);

	// She has half a mother's rest to get through first, on the same terms.
	FCreature Young = GrownFromAChild(ESex::Female);
	SIM_CHECK(Young.GetStage() == ELifeStage::Adult);
	SIM_CHECK(std::fabs(Young.GetRestSecondsLeft() - 18000.0) < 1.0);
	SIM_CHECK(Young.Conceive(Father.GetGenome()) == false);
	Live(Young, 18000.0 / 1.3 - 600.0);
	SIM_CHECK(Young.GetRestSecondsLeft() > 0.0 && Young.GetChemistry().GetDrive(EDrive::UrgeToMate) == 0.0);
	Live(Young, 700.0 + 1800.0);
	SIM_CHECK(Young.GetRestSecondsLeft() == 0.0);
	SIM_CHECK(Young.IsReadyToMate() && Young.Conceive(Father.GetGenome()));

	// A male has no such wait, and neither has a creature put into the world full grown.
	SIM_CHECK(GrownFromAChild(ESex::Male).GetRestSecondsLeft() == 0.0);
	SIM_CHECK(Adult(0, ESex::Female, 1).GetRestSecondsLeft() == 0.0);
}

SIM_TEST(Breeding_TheRarerSexIsLikelier)
{
	// The mother is told how likely a daughter is.
	const FCreature Father = Adult(1, ESex::Male, 2);
	const auto Daughters = [&Father](double FemaleChance)
	{
		int Count = 0;
		for (std::uint64_t Stream = 1; Stream <= 40; ++Stream)
		{
			FCreature Mother = Adult(0, ESex::Female, Stream);
			SIM_CHECK(Mother.Conceive(Father.GetGenome(), FemaleChance));
			Live(Mother, 7201.0);
			FGenome Child;
			ESex ChildSex = ESex::Female;
			SIM_CHECK(Mother.LayEgg(Child, ChildSex));
			Count += ChildSex == ESex::Female ? 1 : 0;
		}
		return Count;
	};
	SIM_CHECK(Daughters(0.0) == 0);
	SIM_CHECK(Daughters(1.0) == 40);
	const int Even = Daughters(0.5);
	SIM_CHECK(Even >= 11 && Even <= 29);

	// The world works it out from those that can still have young, or will.
	FWorld World(5);
	const int Room = AddRoom(World);
	SIM_CHECK(World.ChanceOfADaughter() == 0.5);
	World.AddCreature(Adult(0, ESex::Female, 1), Room, FVec2{0.0, 0.0});
	World.AddCreature(Adult(1, ESex::Male, 2), Room, FVec2{3.0, 0.0});
	SIM_CHECK(World.ChanceOfADaughter() == 0.5);
	World.AddCreature(Adult(2, ESex::Female, 3), Room, FVec2{6.0, 0.0});
	World.AddEgg(SimGenome::MakeStarter(2), ESex::Female, Room, FVec2{3.0, 3.0});
	SIM_CHECK(std::fabs(World.ChanceOfADaughter() - 0.3) < 1e-9);        // Three females to one male.
	FCreature Elder = Adult(3, ESex::Male, 4);
	Elder.GetChemistry().Set(EChemical::Age, 0.9);
	Elder.Step(FCreatureSenses());
	World.AddCreature(Elder, Room, FVec2{-3.0, 0.0});
	SIM_CHECK(std::fabs(World.ChanceOfADaughter() - 0.3) < 1e-9);        // He is too old to count.

	// Left with females only, nine in ten are sons. And it can be switched off.
	FWorldRules Plain;
	Plain.RarerSexLean = 0.0;
	for (const bool bLeans : {true, false})
	{
		FWorld Widows(6, bLeans ? FWorldRules() : Plain);
		const int Cave = AddRoom(Widows);
		Widows.AddCreature(Adult(0, ESex::Female, 1), Cave, FVec2{0.0, 0.0});
		Widows.AddCreature(Adult(0, ESex::Female, 2), Cave, FVec2{3.0, 0.0});
		SIM_CHECK(std::fabs(Widows.ChanceOfADaughter() - (bLeans ? 0.1 : 0.5)) < 1e-9);
	}
}

SIM_TEST(Breeding_CarryingAnEggUsesMoreEnergy)
{
	FChemistry Plain;
	FChemistry Carrying;
	Plain.Set(EChemical::Energy, 1.0);
	Carrying.Set(EChemical::Energy, 1.0);
	Plain.Set(EChemical::StoredFood, 0.0);
	Carrying.Set(EChemical::StoredFood, 0.0);
	FBodyState WithEgg;
	WithEgg.bCarryingEgg = true;
	for (int Step = 0; Step < 600 * StepsPerSecond; ++Step)
	{
		Plain.Step(FBodyState());
		Carrying.Step(WithEgg);
	}
	const double Ratio = (1.0 - Carrying.Get(EChemical::Energy)) / (1.0 - Plain.Get(EChemical::Energy));
	SIM_CHECK(Ratio > 1.29 && Ratio < 1.31);
}

SIM_TEST(Breeding_AReadyPairMatesAndBothFeelBetterForIt)
{
	FWorld World(31);
	const int Room = AddRoom(World);
	int Male = SimWorld::NoCreature;
	const int Female = AddPair(World, Room, Male);
	SetUrge(World, Female, 1.0);
	SetUrge(World, Male, 1.0);

	// Their one grown-up instinct, to come to another creature when they feel
	// the urge, brings them together. Nothing else is needed.
	double RewardSeen = 0.0;
	bool bConceived = false;
	for (int Step = 0; Step < 3 * StepsPerMinute && !bConceived; ++Step)
	{
		World.Step();
		bConceived = World.FindCreature(Female)->Creature.IsCarryingEgg();
	}
	SIM_CHECK(bConceived);
	World.Step();
	for (const int Id : {Female, Male})
	{
		const FChemistry& Chemistry = World.FindCreature(Id)->Creature.GetChemistry();
		SIM_CHECK(Chemistry.GetDrive(EDrive::UrgeToMate) < 0.01);
		RewardSeen += Chemistry.Get(EChemical::Reward);
		SIM_CHECK(Chemistry.Get(EChemical::Reward) > 0.2);
	}
	SIM_CHECK(RewardSeen > 0.4);
	SIM_CHECK(World.FindCreature(Female)->EggFatherId == Male);
	SIM_CHECK(World.GetEggCount() == 0);   // She carries it. Nothing is laid yet.
}

SIM_TEST(Breeding_TwoThatMateStayPartnersForLife)
{
	FWorld World(31);
	const int Room = AddRoom(World);
	int Male = SimWorld::NoCreature;
	const int Female = AddPair(World, Room, Male);
	const int Rival = World.AddCreature(Adult(2, ESex::Male, 3), Room, FVec2{-8.0, 8.0});
	SIM_CHECK(World.GetPartner(*World.FindCreature(Female)) == nullptr);
	SetUrge(World, Female, 1.0);
	SetUrge(World, Male, 1.0);
	bool bConceived = false;
	for (int Step = 0; Step < 3 * StepsPerMinute && !bConceived; ++Step)
	{
		SetUrge(World, Rival, 0.0);
		World.Step();
		bConceived = World.FindCreature(Female)->Creature.IsCarryingEgg();
	}
	SIM_CHECK(bConceived);
	SIM_CHECK(World.GetPartner(*World.FindCreature(Female)) == World.FindCreature(Male));
	SIM_CHECK(World.GetPartner(*World.FindCreature(Male)) == World.FindCreature(Female));
	SIM_CHECK(World.GetPartner(*World.FindCreature(Rival)) == nullptr);

	// It is saved with the world.
	std::vector<std::uint8_t> Bytes;
	World.Save(Bytes);
	FWorld Copy;
	SIM_CHECK(Copy.Load(Bytes.data(), Bytes.size()) == ELoadResult::Ok);
	SIM_CHECK(Copy.GetPartner(*Copy.FindCreature(Female)) == Copy.FindCreature(Male));

	// It ends with a death, and both see it so.
	World.FindCreature(Male)->Creature.GetChemistry().Set(EChemical::Health, 0.0);
	World.Step();
	SIM_CHECK(World.GetPartner(*World.FindCreature(Female)) == nullptr);
}

SIM_TEST(Breeding_APartnerMatesWithNobodyElse)
{
	// A ready stranger stands beside her. Her partner feels no urge. Alone, or with a partner past breeding, she takes the stranger.
	for (int Case = 0; Case < 3; ++Case)
	{
		FWorld World(31);
		const int Room = AddRoom(World);
		int Stranger = SimWorld::NoCreature;
		const int Female = AddPair(World, Room, Stranger);
		const int Partner = World.AddCreature(Adult(2, ESex::Male, 3), Room, FVec2{8.0, 8.0});
		if (Case != 1)
		{
			World.FindCreature(Female)->PartnerId = Partner;
			World.FindCreature(Partner)->PartnerId = Female;
		}
		if (Case == 2)
		{
			World.FindCreature(Partner)->Creature.GetChemistry().Set(EChemical::Age, 0.9);
		}
		bool bConceived = false;
		for (int Step = 0; Step < 4 * StepsPerMinute && !bConceived; ++Step)
		{
			SetUrge(World, Female, 1.0);
			SetUrge(World, Stranger, 1.0);
			SetUrge(World, Partner, 0.0);
			World.Step();
			bConceived = World.FindCreature(Female)->Creature.IsCarryingEgg();
		}
		SIM_CHECK(bConceived == (Case != 0));
		SIM_CHECK(World.FindCreature(Female)->PartnerId == (Case == 1 ? Stranger : Partner));
	}
}

SIM_TEST(Breeding_PartnersKeepNearEachOther)
{
	double Apart[2] = {};
	for (int Together = 0; Together < 2; ++Together)
	{
		FWorld World(52);
		const int Room = AddRoom(World);
		int Male = SimWorld::NoCreature;
		const int Female = AddPair(World, Room, Male);
		if (Together == 1)
		{
			World.FindCreature(Female)->PartnerId = Male;
			World.FindCreature(Male)->PartnerId = Female;
		}
		constexpr int Minutes = 20;
		for (int Second = 0; Second < 60 * Minutes; ++Second)
		{
			SetUrge(World, Female, 0.0);
			SetUrge(World, Male, 0.0);
			Run(World, 1.0);
			const FVec2 A = World.FindCreature(Female)->Position;
			const FVec2 B = World.FindCreature(Male)->Position;
			Apart[Together] += std::hypot(A.X - B.X, A.Y - B.Y) / (60.0 * Minutes);
		}
	}
	SIM_CHECK(Apart[1] < 0.75 * Apart[0]);
}

SIM_TEST(Breeding_PartnersEmbraceNowAndThen)
{
	for (int Case = 0; Case < 3; ++Case) // At ease, one of them hungry, and two that are no partners.
	{
		FWorld World(54);
		const int Room = AddRoom(World);
		int Male = SimWorld::NoCreature;
		const int Female = AddPair(World, Room, Male);
		if (Case != 2)
		{
			World.FindCreature(Female)->PartnerId = Male;
			World.FindCreature(Male)->PartnerId = Female;
		}
		int Steps = 0;
		for (int Step = 0; Step < 30 * StepsPerMinute; ++Step)
		{
			for (const int Id : {Female, Male})
			{
				SetUrge(World, Id, 0.0);
				FChemistry& Body = World.FindCreature(Id)->Creature.GetChemistry();
				Body.Set(EChemical::Energy, 1.0);
				Body.Set(EChemical::Tiredness, 0.0);
				Body.Set(EChemical::Boredom, 0.0);
				Body.Set(EChemical::Hunger, Case == 1 && Id == Male ? 0.8 : 0.0);
			}
			World.Step();
			const int Hers = World.GetEmbracedId(*World.FindCreature(Female));
			SIM_CHECK((Hers == Male) == (World.GetEmbracedId(*World.FindCreature(Male)) == Female));
			Steps += Hers == Male ? 1 : 0;
		}
		SIM_CHECK(Case == 0 ? Steps > 10 * StepsPerSecond && Steps < 100 * StepsPerSecond : Steps == 0);
	}
}

SIM_TEST(Breeding_AMaleWithNobodyForHimGivesUpForAWhile)
{
	// Hers is the only heart, and it is given away. With a free one about, he does not give up.
	for (int Free = 0; Free < 2; ++Free)
	{
		FWorld World(53);
		const int Room = AddRoom(World);
		const int Male = World.AddCreature(Adult(1, ESex::Male, 2), Room, FVec2{0.0, 0.0});
		const int Female = World.AddCreature(Adult(0, ESex::Female, 1), Room, FVec2{8.0, 8.0});
		const int Partner = World.AddCreature(Adult(2, ESex::Male, 3), Room, FVec2{8.0, 7.0});
		World.FindCreature(Partner)->PartnerId = Female;
		World.FindCreature(Female)->PartnerId = Free == 1 ? SimWorld::NoCreature : Partner;
		const auto Urge = [&](int Id) { return World.FindCreature(Id)->Creature.GetChemistry().GetDrive(EDrive::UrgeToMate); };
		SetUrge(World, Male, 1.0);
		World.FindCreature(Male)->LonelySteps = Free == 1 ? 0 : 7200 * StepsPerSecond - 2 * StepsPerSecond;
		Run(World, 0.5);
		SIM_CHECK(Urge(Male) > 0.9);
		Run(World, 3.0);
		SIM_CHECK(Free == 1 ? Urge(Male) > 0.9 : Urge(Male) == 0.0);
		SIM_CHECK(Free == 0 || World.FindCreature(Male)->LonelySteps == 0);
		if (Free == 0)
		{
			Run(World, 600.0);
			SIM_CHECK(Urge(Male) == 0.0);
			World.FindCreature(Partner)->Creature.GetChemistry().Set(EChemical::Health, 0.0);
			Run(World, 600.0);
			SIM_CHECK(Urge(Male) > 0.1);   // Now she is alone too.
		}
	}
}

SIM_TEST(Breeding_NoMatingUnlessBothAreReady)
{
	// The male is ready and comes to her. She feels no urge.
	FWorld World(32);
	const int Room = AddRoom(World);
	int Male = SimWorld::NoCreature;
	const int Female = AddPair(World, Room, Male);
	SetUrge(World, Male, 1.0);
	for (int Minute = 0; Minute < 5; ++Minute)
	{
		SetUrge(World, Female, 0.0);
		Run(World, 60.0);
	}
	SIM_CHECK(World.FindCreature(Female)->Creature.IsCarryingEgg() == false);
	SIM_CHECK(World.FindCreature(Male)->Creature.GetChemistry().GetDrive(EDrive::UrgeToMate) > 0.9);

	// Two females, both ready: nothing comes of it.
	FWorld Sisters(33);
	const int Garden = AddRoom(Sisters);
	const int First = Sisters.AddCreature(Adult(0, ESex::Female, 1), Garden, FVec2{-1.0, 0.0});
	const int Second = Sisters.AddCreature(Adult(1, ESex::Female, 2), Garden, FVec2{1.0, 0.0});
	SetUrge(Sisters, First, 1.0);
	SetUrge(Sisters, Second, 1.0);
	Run(Sisters, 300.0);
	SIM_CHECK(Sisters.FindCreature(First)->Creature.IsCarryingEgg() == false);
	SIM_CHECK(Sisters.FindCreature(Second)->Creature.IsCarryingEgg() == false);
}

SIM_TEST(Breeding_TheEggIsLaidWhereSheStandsAndHatches)
{
	FWorld World(34);
	const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
	(void)Types;
	const int Room = AddRoom(World);
	int Male = SimWorld::NoCreature;
	const int Female = AddPair(World, Room, Male);
	SetUrge(World, Female, 1.0);
	SetUrge(World, Male, 1.0);
	Run(World, 180.0);
	SIM_CHECK(World.FindCreature(Female)->Creature.IsCarryingEgg());

	// A couple of hours on she lays it.
	Run(World, 7200.0);
	SIM_CHECK(World.FindCreature(Female)->Creature.IsCarryingEgg() == false);
	SIM_CHECK(World.FindCreature(Female)->EggsLaid == 1);
	SIM_CHECK(World.GetEggCount() == 1);
	SIM_CHECK(World.CountObjectsOfKind(EObjectKind::Egg) == 1);
	const FWorldEgg Egg = World.GetEggAt(0);
	SIM_CHECK(Egg.MotherId == Female);
	SIM_CHECK(Egg.FatherId == Male);
	SIM_CHECK(World.FindObject(Egg.ObjectId) != nullptr);
	SIM_CHECK(World.GetObjectType(World.FindObject(Egg.ObjectId)->Type).bLoose);   // The hand will be able to move it.
	SIM_CHECK(World.GetCreatureCount() == 2);
	SIM_CHECK(World.FindCreature(Female)->Creature.GetRestSecondsLeft() > 30000.0);

	// About an hour later it hatches where it lies.
	Run(World, 3300.0);
	SIM_CHECK(World.GetEggCount() == 1);
	FVec2 Nest;
	bool bCarried = false;
	for (int Step = 0; Step < 400 * StepsPerSecond && World.GetEggCount() == 1; ++Step)
	{
		const FWorldObject* Shell = World.FindObject(Egg.ObjectId);
		if (Shell != nullptr)
		{
			Nest = Shell->Position;
			bCarried = Shell->CarriedById != SimWorld::NoCreature;
		}
		World.Step();
	}
	SIM_CHECK(World.GetEggCount() == 0);
	SIM_CHECK(World.CountObjectsOfKind(EObjectKind::Egg) == 0);
	SIM_CHECK(World.GetCreatureCount() == 3);
	const FWorldCreature& Baby = World.GetCreatureAt(2);
	SIM_CHECK(Baby.Creature.GetStage() == ELifeStage::Baby);
	SIM_CHECK(Baby.Creature.GetSex() == Egg.Sex);
	SIM_CHECK(SimGenome::AreSame(Baby.Creature.GetGenome(), Egg.Genome));
	SIM_CHECK(Baby.Creature.GetChemistry().Get(EChemical::Health) > 0.9);
	// A parent may be carrying it, and then it has moved on by a step.
	const double Moved = bCarried ? 0.1 : 0.01;
	SIM_CHECK(std::fabs(Baby.Position.X - Nest.X) < Moved && std::fabs(Baby.Position.Y - Nest.Y) < Moved);

	// The record knows its parents, and theirs know they have a child.
	const FLifeRecord* Record = World.FindRecord(Baby.Id);
	SIM_CHECK(Record != nullptr && Record->MotherId == Female && Record->FatherId == Male);
	SIM_CHECK(World.FindRecord(Female)->Children == 1);
	SIM_CHECK(World.FindRecord(Male)->Children == 1);
	SIM_CHECK(World.FindRecord(Female)->MotherId == SimWorld::NoCreature);
}

SIM_TEST(Breeding_AMotherKeepsStillToLayUnlessSheIsAfraid)
{
	// Live, so that only the last seconds before the egg are left to the world.
	FCreature Mother = Adult(0, ESex::Female, 1);
	const FCreature Father = Adult(1, ESex::Male, 2);
	SIM_CHECK(Mother.IsLaying() == false);
	Mother.Conceive(Father.GetGenome());
	Live(Mother, 7180.0);
	SIM_CHECK(Mother.IsLaying() == false);

	for (int Afraid = 0; Afraid < 2; ++Afraid)
	{
		FWorld World(36);
		const int Room = AddRoom(World);
		const int Id = World.AddCreature(Mother, Room, FVec2{0.0, 0.0});
		int StepsLaying = 0;
		int StepsWalked = 0;
		for (int Step = 0; Step < 40 * StepsPerSecond; ++Step)
		{
			FWorldCreature& Body = *World.FindCreature(Id);
			Body.Creature.GetChemistry().Set(EChemical::Fear, Afraid == 1 ? 0.9 : 0.0);
			Body.Creature.GetChemistry().Set(EChemical::Tiredness, 0.0);
			Body.Creature.GetChemistry().Set(EChemical::Boredom, 0.9);
			const bool bLaying = Body.Creature.IsLaying();
			World.Step();
			StepsLaying += bLaying && World.FindCreature(Id)->Creature.IsLaying() ? 1 : 0;
			StepsWalked += bLaying && World.FindCreature(Id)->Creature.IsLaying() && World.FindCreature(Id)->bWalkedLastStep ? 1 : 0;
		}
		SIM_CHECK(World.GetEggCount() == 1);
		SIM_CHECK(StepsLaying > 9 * StepsPerSecond && StepsLaying <= 10 * StepsPerSecond);
		SIM_CHECK(Afraid == 1 ? StepsWalked > 0 : StepsWalked == 0);
	}
}

SIM_TEST(Breeding_ADeathIsMournedAndLongerByItsFamily)
{
	for (int Afraid = 0; Afraid < 2; ++Afraid)
	{
		FWorld World(37);
		const int Room = AddRoom(World);
		const int Mother = World.AddCreature(Adult(0, ESex::Female, 1), Room, FVec2{0.0, 0.0});
		const int Other = World.AddCreature(Adult(1, ESex::Male, 2), Room, FVec2{0.0, 1.0});
		World.AddEgg(SimGenome::MakeStarter(1), ESex::Male, Room, FVec2{1.0, 0.0}, 1.0, Mother);
		Run(World, 3.0);
		SIM_CHECK(World.GetCreatureCount() == 3);
		const int Child = World.GetCreatureAt(2).Id;
		SIM_CHECK(World.AreKin(Mother, Child) && World.AreKin(Child, Mother) && !World.AreKin(Other, Child));

		World.FindCreature(Child)->Position = FVec2{1.0, 0.0};
		World.FindCreature(Mother)->Position = FVec2{0.0, 0.0};
		World.FindCreature(Other)->Position = FVec2{0.0, 1.0};
		SIM_CHECK(World.FindDeathNear(*World.FindCreature(Mother), 8.0, 20.0) == nullptr);
		World.FindCreature(Child)->Creature.GetChemistry().Set(EChemical::Health, 0.0);
		SIM_CHECK(World.FindDeathNear(*World.FindCreature(Mother), 8.0, 20.0) == World.FindCreature(Child));

		// Steps walked in the first 6 seconds, in the next 12 and in the 40 after that.
		int Walked[2][3] = {};
		for (int Step = 0; Step < 60 * StepsPerSecond; ++Step)
		{
			const int Ids[2] = { Mother, Other };
			for (const int Id : Ids)
			{
				FChemistry& Body = World.FindCreature(Id)->Creature.GetChemistry();
				Body.Set(EChemical::Fear, Afraid == 1 ? 0.9 : 0.0);
				Body.Set(EChemical::Tiredness, 0.0);
				Body.Set(EChemical::Boredom, 0.9);
			}
			World.Step();
			if (Afraid == 0 && Step == 12 * StepsPerSecond)
			{
				// By now it is over for one that is no family.
				SIM_CHECK(World.FindDeathNear(*World.FindCreature(Mother), 8.0, 20.0) != nullptr);
				World.FindCreature(Other)->Position = FVec2{0.0, 1.0};
				SIM_CHECK(World.FindDeathNear(*World.FindCreature(Other), 8.0, 20.0) == nullptr);
			}
			const int Part = Step < 6 * StepsPerSecond ? 0 : (Step < 18 * StepsPerSecond ? 1 : 2);
			Walked[0][Part] += World.FindCreature(Mother)->bWalkedLastStep ? 1 : 0;
			Walked[1][Part] += World.FindCreature(Other)->bWalkedLastStep ? 1 : 0;
		}
		if (Afraid == 0)
		{
			SIM_CHECK(Walked[0][0] == 0 && Walked[0][1] == 0 && Walked[0][2] > 0);
			SIM_CHECK(Walked[1][0] == 0 && Walked[1][1] + Walked[1][2] > 0);
		}
		else
		{
			SIM_CHECK(Walked[0][0] + Walked[1][0] > 0);
		}
	}
}

SIM_TEST(Breeding_ABabyKeepsToItsMotherAndParentsToTheirEgg)
{
	// Seconds out of an hour that each spends close by, all of them in worlds with
	// nothing but a large meadow. The stranger is there to compare with.
	int Baby = 0;
	int Stranger = 0;
	int Parents = 0;
	int StrangerToEgg = 0;
	for (int Seed = 0; Seed < 24; ++Seed) // With only 8, luck decided.
	{
		for (int Hatches = 0; Hatches < 2; ++Hatches)
		{
			FWorld World(50 + static_cast<std::uint64_t>(Seed));
			FAreaSetup Setup;
			Setup.HalfSize = FVec2{10.0, 10.0};
			const int Meadow = World.AddArea(Setup);
			const int Mother = World.AddCreature(Adult(0, ESex::Female, 1), Meadow, FVec2{0.0, 0.0});
			const int Father = World.AddCreature(Adult(1, ESex::Male, 2), Meadow, FVec2{3.0, 3.0});
			const int Other = World.AddCreature(Adult(1, ESex::Male, 3), Meadow, FVec2{-3.0, 3.0});
			World.AddEgg(SimGenome::MakeStarter(1), ESex::Male, Meadow, FVec2{-6.0, -6.0}, Hatches == 1 ? 1.0 : 9000.0, Mother, Father);
			World.FindCreature(Mother)->PartnerId = Father; // So she takes up with nobody else.
			World.FindCreature(Father)->PartnerId = Mother;
			FWorld::FDearOne Dear;
			SIM_CHECK(World.FindDearOne(*World.FindCreature(Father), Dear) && Dear.CreatureId == SimWorld::NoCreature);
			SIM_CHECK(!World.FindDearOne(*World.FindCreature(Other), Dear));
			for (int Second = 0; Second < 3600; ++Second)
			{
				for (int Index = 0; Index < World.GetCreatureCount(); ++Index)
				{
					FChemistry& Body = World.FindCreature(World.GetCreatureAt(Index).Id)->Creature.GetChemistry();
					Body.Set(EChemical::Energy, 1.0);
					Body.Set(EChemical::Tiredness, 0.0);
				}
				Run(World, 1.0);
				const auto Near = [&World](int Id, FVec2 Where)
				{
					const FVec2 At = World.FindCreature(Id)->Position;
					return std::hypot(At.X - Where.X, At.Y - Where.Y) < 2.5 ? 1 : 0;
				};
				if (Hatches == 1 && World.GetCreatureCount() == 4)
				{
					const FVec2 Hers = World.FindCreature(Mother)->Position;
					Baby += Near(World.GetCreatureAt(3).Id, Hers);
					Stranger += Near(Other, Hers);
				}
				else if (Hatches == 0)
				{
					const FVec2 Egg = World.FindObject(World.GetEggAt(0).ObjectId)->Position;
					Parents += Near(Mother, Egg) + Near(Father, Egg);
					StrangerToEgg += 2 * Near(Other, Egg);
				}
			}
		}
	}
	SIM_CHECK(2 * Baby > 3 * Stranger);     // Her partner stands with her, and that draws others.
	SIM_CHECK(Baby > 24 * 3600 / 2);        // More than half of the time.
	SIM_CHECK(3 * Parents > 4 * StrangerToEgg);   // They only come by now and then.
}

SIM_TEST(Breeding_BabiesWithoutParentsKeepTogether)
{
	int Beside = 0;
	int Seconds = 0;
	for (int Seed = 0; Seed < 12; ++Seed)
	{
		FWorld World(150 + static_cast<std::uint64_t>(Seed));
		FAreaSetup Setup;
		Setup.HalfSize = FVec2{15.0, 15.0};
		const int Meadow = World.AddArea(Setup);
		int Ids[3] = {};
		for (int Index = 0; Index < 3; ++Index)
		{
			Ids[Index] = World.AddCreature(SimGenome::MakeStarter(Index), ESex::Female, Meadow, FVec2{10.0 * (Index - 1), 0.0});
		}
		// The oldest leads, and each of the others goes by the one before it.
		FWorld::FDearOne Ahead;
		SIM_CHECK(!World.FindWhomToFollow(*World.FindCreature(Ids[0]), Ahead));
		SIM_CHECK(World.FindWhomToFollow(*World.FindCreature(Ids[1]), Ahead) && Ahead.CreatureId == Ids[0]);
		SIM_CHECK(World.FindWhomToFollow(*World.FindCreature(Ids[2]), Ahead) && Ahead.CreatureId == Ids[1]);
		SIM_CHECK(!World.FindDearOne(*World.FindCreature(Ids[2]), Ahead));
		for (int Second = 0; Second < 1800; ++Second)
		{
			for (const int Id : Ids)
			{
				FChemistry& Body = World.FindCreature(Id)->Creature.GetChemistry();
				Body.Set(EChemical::Energy, 1.0);
				Body.Set(EChemical::Tiredness, 0.0);
			}
			Run(World, 1.0);
			for (int Index = 1; Index < 3; ++Index)
			{
				const FVec2 Mine = World.FindCreature(Ids[Index])->Position;
				const FVec2 Its = World.FindCreature(Ids[Index - 1])->Position;
				Beside += std::hypot(Mine.X - Its.X, Mine.Y - Its.Y) < 2.5 ? 1 : 0;
				++Seconds;
			}
		}
		// A dead one leads nobody, and a grown one follows nobody.
		World.FindCreature(Ids[1])->Creature.GetChemistry().Set(EChemical::Health, 0.0);
		Run(World, 1.0);
		SIM_CHECK(World.FindWhomToFollow(*World.FindCreature(Ids[2]), Ahead) && Ahead.CreatureId == Ids[0]);
		World.FindCreature(Ids[2])->Creature.GetChemistry().Set(EChemical::Age, 0.3);
		Run(World, 1.0);
		SIM_CHECK(!World.FindWhomToFollow(*World.FindCreature(Ids[2]), Ahead));
	}
	SIM_CHECK(2 * Beside > Seconds);
}

SIM_TEST(Breeding_AChildLooksForAFriend)
{
	// Seconds that two children spend close together in a large meadow.
	int Together = 0;
	int Seconds = 0;
	for (int Seed = 0; Seed < 24; ++Seed)
	{
		FWorld World(250 + static_cast<std::uint64_t>(Seed));
		FAreaSetup Setup;
		Setup.HalfSize = FVec2{15.0, 15.0};
		const int Meadow = World.AddArea(Setup);
		const int One = World.AddCreature(Child(0, ESex::Female, 1), Meadow, FVec2{-8.0, 0.0});
		const int Two = World.AddCreature(Child(1, ESex::Female, 2), Meadow, FVec2{8.0, 0.0});
		FWorld::FDearOne Friend;
		SIM_CHECK(World.FindFriend(*World.FindCreature(One), Friend) && Friend.CreatureId == Two);
		for (int Second = 0; Second < 1800; ++Second)
		{
			for (const int Id : { One, Two })
			{
				FChemistry& Body = World.FindCreature(Id)->Creature.GetChemistry();
				Body.Set(EChemical::Energy, 1.0);
				Body.Set(EChemical::Tiredness, 0.0);
			}
			Run(World, 1.0);
			const FVec2 Here = World.FindCreature(One)->Position;
			const FVec2 There = World.FindCreature(Two)->Position;
			Together += std::hypot(Here.X - There.X, Here.Y - There.Y) < 3.0 ? 1 : 0;
			++Seconds;
		}
		// Somebody grown is not a friend to play with.
		World.FindCreature(Two)->Creature.GetChemistry().Set(EChemical::Age, 0.3);
		Run(World, 1.0);
		SIM_CHECK(!World.FindFriend(*World.FindCreature(One), Friend));
	}
	SIM_CHECK(100 * Together > 9 * Seconds);   // It was 7 in 100 when they only met by chance, and is 12 now.
}

SIM_TEST(Breeding_AHungryOldOneKnowsWhereFoodLies)
{
	FWorld World(260);
	const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
	FAreaSetup Setup;
	Setup.HalfSize = FVec2{50.0, 10.0};
	const int Meadow = World.AddArea(Setup);
	const int Old = World.AddCreature(Adult(0, ESex::Female, 1), Meadow, FVec2{-20.0, 0.0});
	const int Grown = World.AddCreature(Adult(1, ESex::Female, 2), Meadow, FVec2{-20.0, 4.0});
	World.FindCreature(Old)->Creature.GetChemistry().Set(EChemical::Age, 0.85);
	const auto Hunger = [&World, Old, Grown](double Level)
	{
		for (const int Id : { Old, Grown })
		{
			World.FindCreature(Id)->Creature.GetChemistry().Set(EChemical::Hunger, Level);
		}
	};
	Run(World, 1.0);
	FWorld::FDearOne Food;
	Hunger(0.8);
	SIM_CHECK(!World.FindKnownFood(*World.FindCreature(Old), Food)); // There is none.
	World.AddObject(Types.Fruit, Meadow, FVec2{40.0, 0.0});
	SIM_CHECK(!World.FindKnownFood(*World.FindCreature(Old), Food)); // Too far off.
	World.AddObject(Types.Fruit, Meadow, FVec2{8.0, 0.0});
	SIM_CHECK(World.FindKnownFood(*World.FindCreature(Old), Food) && std::fabs(Food.Position.X - 8.0) < 0.01);
	SIM_CHECK(!World.FindKnownFood(*World.FindCreature(Grown), Food));
	Hunger(0.1);
	SIM_CHECK(!World.FindKnownFood(*World.FindCreature(Old), Food));
}

SIM_TEST(Breeding_AChildVisitsAnOldOne)
{
	// Seconds that a child stands close to an old one: 0 between visits, 1 when it is time for one. A grown one gets no visits.
	int Together[2] = {};
	int Seconds[2] = {};
	for (int Seed = 0; Seed < 12; ++Seed)
	{
		for (int Case = 0; Case < 2; ++Case)
		{
			FWorld World(270 + static_cast<std::uint64_t>(Seed));
			FAreaSetup Setup;
			Setup.HalfSize = FVec2{7.0, 7.0};
			const int Meadow = World.AddArea(Setup);
			const int Young = World.AddCreature(Child(0, ESex::Female, 1), Meadow, FVec2{-6.0, 0.0});
			const int Other = World.AddCreature(Adult(1, ESex::Female, 2), Meadow, FVec2{6.0, 0.0});
			World.FindCreature(Other)->Creature.GetChemistry().Set(EChemical::Age, Case == 0 ? 0.85 : 0.4);
			for (int Second = 0; Second < 1200; ++Second)
			{
				for (const int Id : { Young, Other })
				{
					FChemistry& Body = World.FindCreature(Id)->Creature.GetChemistry();
					Body.Set(EChemical::Energy, 1.0);
					Body.Set(EChemical::Tiredness, 0.0);
				}
				Run(World, 1.0);
				const FWorldCreature& One = *World.FindCreature(Young);
				const FWorldCreature& Two = *World.FindCreature(Other);
				const FWorldCreature* Company = World.FindCompany(One);
				SIM_CHECK(Company == nullptr || (Case == 0 && Company->Id == Other));
				const int Visit = Company != nullptr ? 1 : 0;
				Seconds[Visit] += Case == 0 ? 1 : 0;
				Together[Visit] += Case == 0 && !One.bWalkedLastStep && !Two.bWalkedLastStep && std::hypot(One.Position.X - Two.Position.X, One.Position.Y - Two.Position.Y) < 1.6 ? 1 : 0;
			}
		}
	}
	SIM_CHECK(10 * Together[1] * Seconds[0] > 14 * Together[0] * Seconds[1]);   // 15 in 100 against 9, the way there included.
}

SIM_TEST(Breeding_AFrightenedBabyIsHeldByItsMotherAndCalmsDown)
{
	// 0: its mother is there. 1: only a stranger is. 2: its mother is afraid herself.
	// 3: she is dead, and its father is there.
	double CalmAfter[4] = {};
	for (int Case = 0; Case < 4; ++Case)
	{
		FWorld World(91);
		const int Room = AddRoom(World);
		const int Mother = World.AddCreature(Adult(0, ESex::Female, 1), Room, FVec2{0.0, 0.0});
		const int Father = World.AddCreature(Adult(1, ESex::Male, 2), Room, FVec2{-3.0, 0.0});
		World.AddEgg(SimGenome::MakeStarter(1), ESex::Male, Room, FVec2{4.0, 0.0}, 1.0, Case == 1 ? SimWorld::NoCreature : Mother, Case == 1 ? SimWorld::NoCreature : Father);
		Run(World, 10.0);
		SIM_CHECK(World.GetCreatureCount() == 3);
		const int Baby = World.GetCreatureAt(2).Id;
		World.FindCreature(Baby)->Position = FVec2{4.0, 0.0};
		World.FindCreature(Mother)->Position = FVec2{0.0, 0.0};
		World.FindCreature(Father)->Position = FVec2{0.0, 1.0};
		if (Case == 3)
		{
			World.FindCreature(Mother)->Creature.GetChemistry().Set(EChemical::Health, 0.0);
			World.Step();
			World.FindCreature(Mother)->DeadSeconds = 30.0; // Past the time that he stands by her.
		}
		World.FindCreature(Baby)->Creature.GetChemistry().Set(EChemical::Fear, 0.8);
		int HeldBy = SimWorld::NoCreature;
		bool bBoth = true;
		int Steps = 0;
		while (Steps < 120 * StepsPerSecond && World.FindCreature(Baby)->Creature.GetChemistry().Get(EChemical::Fear) > 0.1)
		{
			if (Case == 2)
			{
				World.FindCreature(Mother)->Creature.GetChemistry().Set(EChemical::Fear, 0.8);
			}
			World.Step();
			++Steps;
			const int Now = World.GetHeldId(*World.FindCreature(Baby));
			if (Now != SimWorld::NoCreature)
			{
				HeldBy = Now;
				bBoth = bBoth && World.GetHeldId(*World.FindCreature(Now)) == Baby;
			}
		}
		CalmAfter[Case] = static_cast<double>(Steps) / StepsPerSecond;
		SIM_CHECK(HeldBy == (Case == 0 ? Mother : Case == 3 ? Father : SimWorld::NoCreature));
		SIM_CHECK(bBoth);
	}
	SIM_CHECK(CalmAfter[0] < 0.7 * CalmAfter[1]);
	SIM_CHECK(CalmAfter[3] < 0.7 * CalmAfter[1]);
}

SIM_TEST(Breeding_TwoWithNothingToDoPlayTagAndStopForANeed)
{
	// How the game ends: 0 by itself, 1 one is frightened, 2 one is scratched, 3 one dies.
	for (int End = 0; End < 4; ++End)
	{
		FWorld World(81);
		const int Room = AddRoom(World);
		const int A = World.AddCreature(Child(0, ESex::Female, 1), Room, FVec2{0.0, 0.0});
		const int B = World.AddCreature(Child(1, ESex::Male, 2), Room, FVec2{1.5, 0.0});
		SIM_CHECK(World.FindCreature(A)->Creature.GetStage() == ELifeStage::Child);
		const auto Bore = [&World, A, B]()
		{
			for (const int Id : {A, B})
			{
				FChemistry& Body = World.FindCreature(Id)->Creature.GetChemistry();
				Body.Set(EChemical::Energy, 1.0);
				Body.Set(EChemical::Tiredness, 0.0);
				Body.Set(EChemical::Fear, 0.0);
			}
		};
		World.FindCreature(A)->Creature.GetChemistry().Set(EChemical::Boredom, 0.6);
		World.FindCreature(B)->Creature.GetChemistry().Set(EChemical::Boredom, 0.6);
		int Waited = 0;
		while (World.FindCreature(A)->PlaysWithId == SimWorld::NoCreature && Waited < 600 * StepsPerSecond)
		{
			Bore();
			World.Step();
			++Waited;
		}
		SIM_CHECK(World.FindCreature(A)->PlaysWithId == B && World.FindCreature(B)->PlaysWithId == A);
		SIM_CHECK(World.FindCreature(A)->bChases != World.FindCreature(B)->bChases);
		int Steps = 0;
		while (World.FindCreature(A)->PlaysWithId == B && Steps < 60 * StepsPerSecond)
		{
			Bore();
			if (Steps == 5 * StepsPerSecond)
			{
				if (End == 1)
				{
					World.FindCreature(A)->Creature.GetChemistry().Set(EChemical::Fear, 0.8);
				}
				else if (End == 2)
				{
					SIM_CHECK(World.MoveHand(Room, World.FindCreature(A)->Position));
					SIM_CHECK(World.Scratch(A));
				}
				else if (End == 3)
				{
					World.FindCreature(A)->Creature.GetChemistry().Set(EChemical::Health, 0.0);
				}
			}
			World.Step();
			++Steps;
		}
		SIM_CHECK(World.FindCreature(B)->PlaysWithId == SimWorld::NoCreature);
		if (End == 0)
		{
			SIM_CHECK(Steps > 18 * StepsPerSecond && Steps <= 20 * StepsPerSecond + 1);
			SIM_CHECK(World.FindCreature(A)->TimesCaught + World.FindCreature(B)->TimesCaught >= 2);
		}
		else
		{
			SIM_CHECK(Steps > 5 * StepsPerSecond && Steps < 6 * StepsPerSecond);
		}
	}
}

SIM_TEST(Breeding_ACarriedEggHatchesInItsCarriersArms)
{
	// Born knowing one thing: pick up eggs.
	FWorld World(35);
	const int Room = AddRoom(World);
	FCreatureGenes Genes;
	FInstinct Instinct;
	Instinct.Drive = SimBrain::NoDrive;
	Instinct.Kind = static_cast<int>(EObjectKind::Egg);
	Instinct.Action = EAction::Get;
	Instinct.Strength = 0.75;
	Genes.Instincts.Add(Instinct);
	Genes.Brain.ExploreBase = 0.0;
	Genes.Brain.ExploreWhenBored = 0.0;
	Genes.Brain.ExploreWhenYoung = 0.0;
	const int Carrier = World.AddCreature(FCreature(Genes, 99, 1), Room, FVec2{0.0, 0.0});
	World.FindCreature(Carrier)->Facing = 0.0;
	const int EggObject = World.AddEgg(SimGenome::MakeStarter(2), ESex::Male, Room, FVec2{3.0, 0.0}, 60.0);
	SIM_CHECK(EggObject != SimWorld::NoObject);

	Run(World, 30.0);
	SIM_CHECK(World.FindCreature(Carrier)->CarryingId == EggObject);
	Run(World, 40.0);
	SIM_CHECK(World.FindCreature(Carrier)->CarryingId == SimWorld::NoObject);
	SIM_CHECK(World.FindObject(EggObject) == nullptr);
	SIM_CHECK(World.GetCreatureCount() == 2);
	SIM_CHECK(World.GetCreatureAt(1).Creature.GetSex() == ESex::Male);
	// An egg put into the world has no parents on record.
	SIM_CHECK(World.FindRecord(World.GetCreatureAt(1).Id)->MotherId == SimWorld::NoCreature);
}

SIM_TEST(Breeding_EggsWaitWhenTheWorldIsFull)
{
	FWorldRules Rules;
	Rules.MaxCreatures = 1;
	FWorld World(36, Rules);
	const int Room = AddRoom(World);
	const int Only = World.AddCreature(Adult(0, ESex::Female, 1), Room, FVec2{0.0, 0.0});
	World.AddEgg(SimGenome::MakeStarter(1), ESex::Female, Room, FVec2{4.0, 4.0}, 10.0);

	Run(World, 120.0);
	SIM_CHECK(World.GetEggCount() == 1);
	SIM_CHECK(World.GetEggAt(0).SecondsLeft == 0.0);
	SIM_CHECK(World.GetCreatureCount() == 1);

	// Room appears, and the egg hatches at once.
	World.FindCreature(Only)->Creature.GetChemistry().Set(EChemical::Health, 0.0);
	Run(World, 5.0);
	SIM_CHECK(World.GetEggCount() == 0);
	SIM_CHECK(World.GetLivingCreatureCount() == 1);
}

SIM_TEST(Breeding_TheRecordKeepsEveryLife)
{
	FWorld World(37);
	const int Room = AddRoom(World);
	const int Starved = World.AddCreature(Adult(0, ESex::Female, 1), Room, FVec2{0.0, 0.0});
	const int Hurt = World.AddCreature(Adult(1, ESex::Male, 2), Room, FVec2{5.0, 0.0});
	FCreature Aged(SimGenome::MakeStarter(2), ESex::Female, 77, 3);
	Aged.GetChemistry().Set(EChemical::Age, 0.95);
	const int Old = World.AddCreature(Aged, Room, FVec2{-5.0, 0.0});
	const int Living = World.AddCreature(Adult(3, ESex::Male, 4), Room, FVec2{0.0, 5.0});
	Run(World, 2.0);

	SIM_CHECK(World.SetName(Starved, "Pip"));
	SIM_CHECK(World.SetName(Living, "A name that is far too long to fit in the record"));
	SIM_CHECK(World.SetName(99, "Nobody") == false);

	World.FindCreature(Starved)->Creature.GetChemistry().Set(EChemical::Energy, 0.0);
	World.FindCreature(Starved)->Creature.GetChemistry().Set(EChemical::StoredFood, 0.0);
	World.FindCreature(Starved)->Creature.GetChemistry().Set(EChemical::Health, 0.0);
	World.FindCreature(Hurt)->Creature.GetChemistry().Set(EChemical::Health, 0.0);
	World.FindCreature(Old)->Creature.GetChemistry().Set(EChemical::Health, 0.0);
	for (int Step = 0; Step < 3 * StepsPerSecond; ++Step)
	{
		World.Step();
	}

	SIM_CHECK(World.GetRecordCount() == 4);
	SIM_CHECK(World.FindRecord(Starved)->bDead && World.FindRecord(Starved)->Cause == ECauseOfDeath::Starved);
	SIM_CHECK(World.FindRecord(Hurt)->bDead && World.FindRecord(Hurt)->Cause == ECauseOfDeath::Hurt);
	SIM_CHECK(World.FindRecord(Old)->bDead && World.FindRecord(Old)->Cause == ECauseOfDeath::OldAge);
	SIM_CHECK(World.FindRecord(Living)->bDead == false && World.FindRecord(Living)->Cause == ECauseOfDeath::None);
	SIM_CHECK(std::string(World.FindRecord(Starved)->Name.data()) == "Pip");
	SIM_CHECK(std::string(World.FindRecord(Living)->Name.data()).size() == 23);
	SIM_CHECK(World.FindRecord(Starved)->Sex == ESex::Female);
	// About 24 hours old (0.3 of an 80 hour life), and about 76.
	SIM_CHECK(std::fabs(World.FindRecord(Starved)->AgeHours - 24.0) < 3.0);
	SIM_CHECK(std::fabs(World.FindRecord(Old)->AgeHours - 76.0) < 6.0);
	SIM_CHECK(World.FindRecord(Starved)->DiedAtSeconds > 1.0);

	// The bodies fade. The records stay.
	Run(World, 320.0);
	SIM_CHECK(World.GetCreatureCount() == 1);
	SIM_CHECK(World.GetRecordCount() == 4);
	SIM_CHECK(World.FindRecord(Hurt)->Cause == ECauseOfDeath::Hurt);
}

SIM_TEST(Breeding_AdultsInTheValleyHaveYoungWithNobodyHelping)
{
	// Two grown females and two grown males in the test valley, feeding
	// themselves. Within three hours at least one mother is carrying or has laid.
	FWorld World(38);
	const SimWorldKit::FTestValley Valley = SimWorldKit::BuildTestValley(World);
	for (int Index = 0; Index < 4; ++Index)
	{
		World.AddCreature(Adult(Index, Index % 2 == 0 ? ESex::Female : ESex::Male, static_cast<std::uint64_t>(Index) + 1),
			Valley.Cradle, FVec2{-3.0 + 2.0 * Index, 0.0});
	}
	for (int Step = 0; Step < 3 * 60 * StepsPerMinute; ++Step)
	{
		World.Step();
	}
	int Mothers = 0;
	for (int Index = 0; Index < World.GetCreatureCount(); ++Index)
	{
		const FWorldCreature& Body = World.GetCreatureAt(Index);
		SIM_CHECK(Body.Creature.IsDead() == false);
		if (Body.Creature.IsCarryingEgg() || Body.EggsLaid > 0)
		{
			++Mothers;
		}
	}
	SIM_CHECK(Mothers >= 1);
	SIM_CHECK(World.GetLivingCreatureCount() >= 4);
}

SIM_TEST(Breeding_PlayWorksInASmallRoomAndASaveInTheMiddleCarriesOnExactly)
{
	FWorld World(81);
	FAreaSetup Small;
	Small.HalfSize = FVec2{1.6, 1.6};
	const int Room = World.AddArea(Small);
	const int A = World.AddCreature(Child(0, ESex::Female, 1), Room, FVec2{-0.5, 0.0});
	const int B = World.AddCreature(Child(1, ESex::Male, 2), Room, FVec2{0.8, 0.0});
	int Waited = 0;
	while (World.FindCreature(A)->PlaysWithId != B && Waited < 600 * StepsPerSecond)
	{
		for (const int Id : {A, B})
		{
			World.FindCreature(Id)->Creature.GetChemistry().Set(EChemical::Boredom, 0.6);
			World.FindCreature(Id)->Creature.GetChemistry().Set(EChemical::Fear, 0.0);
		}
		World.Step();
		++Waited;
	}
	SIM_CHECK(World.FindCreature(A)->PlaysWithId == B);
	for (int Step = 0; Step < 4 * StepsPerSecond; ++Step)
	{
		World.Step();
	}
	std::vector<std::uint8_t> Bytes;
	World.Save(Bytes);
	FWorld Copy;
	SIM_CHECK(Copy.Load(Bytes.data(), Bytes.size()) == ELoadResult::Ok);
	SIM_CHECK(Copy.FindCreature(A)->PlaysWithId == B);
	for (int Step = 0; Step < 120 * StepsPerSecond; ++Step)
	{
		World.Step();
		Copy.Step();
		const FVec2 At = World.FindCreature(A)->Position;
		SIM_CHECK(std::fabs(At.X) <= 1.6 && std::fabs(At.Y) <= 1.6);
	}
	SIM_CHECK(World.FindCreature(A)->TimesCaught + World.FindCreature(B)->TimesCaught >= 2);
	std::vector<std::uint8_t> Again;
	World.Save(Bytes);
	Copy.Save(Again);
	SIM_CHECK(Bytes == Again);
}

SIM_TEST(Breeding_NobodyPlaysTagOnANarrowRamp)
{
	// The same two children, once with room to run and once on something as narrow as the ramp.
	for (const double HalfWidth : { 3.0, 1.25 })
	{
		int Played = 0;
		for (int Seed = 0; Seed < 5; ++Seed) // In one world in ten they do not come to it.
		{
			FWorld World(81 + static_cast<std::uint64_t>(Seed));
			FAreaSetup Setup;
			Setup.HalfSize = FVec2{HalfWidth, 3.0};
			const int Area = World.AddArea(Setup);
			const int A = World.AddCreature(Child(0, ESex::Female, 1), Area, FVec2{-0.4, 0.0});
			const int B = World.AddCreature(Child(1, ESex::Male, 2), Area, FVec2{0.4, 0.0});
			for (int Step = 0; Step < 10 * StepsPerMinute; ++Step)
			{
				World.Step();
			}
			Played += World.FindCreature(A)->TimesPlayed + World.FindCreature(B)->TimesPlayed;
		}
		SIM_CHECK(HalfWidth > 2.0 ? Played > 0 : Played == 0);
	}
}

SIM_TEST(Breeding_ABabyFindsItsParentUpTheRampAndTwoUpsetOnesAreBothCalmed)
{
	// 0: its mother is up on the deck. 1: she is dead, and its father is there.
	for (int Case = 0; Case < 2; ++Case)
	{
		FWorld World(92);
		const SimOpenValley::FOpenValley Valley = SimOpenValley::Build(World);
		const FVec2 Up = World.GetArea(Valley.Deck).Setup.Centre;
		const FAreaSetup Ramp = World.GetArea(Valley.Ramp).Setup;
		const FVec2 Down{Ramp.Centre.X, Ramp.Centre.Y + Ramp.HalfSize.Y + 1.0};
		const int Mother = World.AddCreature(Adult(0, ESex::Female, 1), Valley.Deck, Up);
		const int Father = World.AddCreature(Adult(1, ESex::Male, 2), Valley.Deck, Up);
		World.AddEgg(SimGenome::MakeStarter(1), ESex::Male, Valley.SouthMeadow, Down, 1.0, Mother, Father);
		World.AddEgg(SimGenome::MakeStarter(2), ESex::Female, Valley.SouthMeadow, FVec2{Down.X + 0.5, Down.Y}, 1.0, Mother, Father);
		Run(World, 10.0);
		SIM_CHECK(World.GetCreatureCount() == 4);
		const int First = World.GetCreatureAt(2).Id;
		const int Second = World.GetCreatureAt(3).Id;
		if (Case == 1)
		{
			World.FindCreature(Mother)->Creature.GetChemistry().Set(EChemical::Health, 0.0);
			World.Step();
			World.FindCreature(Mother)->DeadSeconds = 30.0;
		}
		const int Parent = Case == 0 ? Mother : Father;
		int Reached = 0;
		for (int Step = 0; Step < 180 * StepsPerSecond; ++Step)
		{
			World.FindCreature(Parent)->Area = Valley.Deck; // The parent stays up there.
			World.FindCreature(Parent)->Position = Up;
			World.Step();
			for (const int Id : {First, Second})
			{
				const FWorldCreature& Baby = *World.FindCreature(Id);
				if (Baby.Area == Valley.Deck && std::hypot(Baby.Position.X - Up.X, Baby.Position.Y - Up.Y) < 1.6)
				{
					Reached |= Id == First ? 1 : 2;
				}
			}
		}
		SIM_CHECK(Reached == 3);

		// They hold each other across the opening between the ramp and the deck too.
		{
			const double Top = Ramp.Centre.Y - Ramp.HalfSize.Y;
			FWorldCreature& Baby = *World.FindCreature(First);
			FWorldCreature& Big = *World.FindCreature(Parent);
			Baby.Area = Valley.Ramp;
			Baby.Position = FVec2{Ramp.Centre.X, Top + 0.15};
			Big.Area = Valley.Deck;
			Big.Position = FVec2{Ramp.Centre.X, Top - 0.15};
			Baby.Danger = 0.0;
			Baby.Creature.GetChemistry().Set(EChemical::Fear, 0.8);
			Big.Creature.GetChemistry().Set(EChemical::Fear, 0.0);
			if (!Baby.Creature.IsSleeping() && !Big.Creature.IsSleeping())
			{
				SIM_CHECK(World.GetHeldId(Baby) == Parent && World.GetHeldId(Big) == First);
			}
			SIM_CHECK(!Baby.Creature.IsSleeping() && !Big.Creature.IsSleeping());
			Big.Position = Up;
		}

		// Now both are upset, one on the ramp and one on the deck.
		for (const int Id : {First, Second})
		{
			FWorldCreature& Baby = *World.FindCreature(Id);
			Baby.Creature.GetChemistry().Set(EChemical::Fear, 0.8);
			Baby.Creature.GetChemistry().Set(EChemical::Tiredness, 0.0);
			Baby.Area = Id == First ? Valley.Ramp : Valley.Deck;
			Baby.Position = Id == First ? FVec2{Ramp.Centre.X, Ramp.Centre.Y} : FVec2{Up.X + 1.0, Up.Y};
		}
		int Held = 0;
		int Steps = 0;
		while (Steps < 60 * StepsPerSecond && (World.FindCreature(First)->Creature.GetChemistry().Get(EChemical::Fear) > 0.1 || World.FindCreature(Second)->Creature.GetChemistry().Get(EChemical::Fear) > 0.1))
		{
			World.Step();
			Held |= World.GetHeldId(*World.FindCreature(First)) == Parent ? 1 : 0;
			Held |= World.GetHeldId(*World.FindCreature(Second)) == Parent ? 2 : 0;
			++Steps;
		}
		SIM_CHECK(Held == 3);
		SIM_CHECK(Steps < 40 * StepsPerSecond);
	}
}

SIM_TEST(Breeding_NobodyStandsInsideAnother)
{
	// 0: both awake, on one spot. 1: one sleeps, and only the other moves.
	// 2: both by the wall of a corner. 3: two babies, who may stand closer.
	for (int Case = 0; Case < 4; ++Case)
	{
		FWorld World(93);
		const int Room = AddRoom(World);
		const FVec2 Spot = Case == 2 ? FVec2{10.0, 10.0} : FVec2{0.0, 0.0};
		const int A = World.AddCreature(Case == 3 ? FCreature(SimGenome::MakeStarter(0), ESex::Female, 77, 1) : Adult(0, ESex::Female, 1), Room, Spot);
		const int B = World.AddCreature(Case == 3 ? FCreature(SimGenome::MakeStarter(1), ESex::Male, 77, 2) : Adult(1, ESex::Male, 2), Room, Spot);
		if (Case == 1)
		{
			for (int Step = 0; Step < 60 * StepsPerSecond && !World.FindCreature(A)->Creature.IsSleeping(); ++Step)
			{
				World.FindCreature(A)->Creature.GetChemistry().Set(EChemical::Tiredness, 1.0);
				World.Step();
			}
			SIM_CHECK(World.FindCreature(A)->Creature.IsSleeping());
			World.FindCreature(A)->Position = Spot;
			World.FindCreature(B)->Position = FVec2{0.05, 0.0};
		}
		const double Sizes = World.FindCreature(A)->Creature.GetGenes().Body.Size + World.FindCreature(B)->Creature.GetGenes().Body.Size;
		double Far = 0.0;
		for (int Step = 0; Step < 2 * StepsPerSecond; ++Step)
		{
			World.Step();
			const FVec2 Pa = World.FindCreature(A)->Position;
			const FVec2 Pb = World.FindCreature(B)->Position;
			Far = std::hypot(Pa.X - Pb.X, Pa.Y - Pb.Y);
			SIM_CHECK(std::fabs(Pa.X) <= 10.0 && std::fabs(Pa.Y) <= 10.0 && std::fabs(Pb.X) <= 10.0 && std::fabs(Pb.Y) <= 10.0);
		}
		SIM_CHECK(Far > 0.18 * Sizes);
		if (Case == 1 && World.FindCreature(A)->Creature.IsSleeping())
		{
			SIM_CHECK(std::fabs(World.FindCreature(A)->Position.X) < 1e-9);
		}
	}
}

SIM_TEST(Breeding_OneThatWakesGetsUpBeforeItWalks)
{
	// The soonest that any of them walks, after it wakes calm (0) or afraid (1).
	int Soonest[2] = { 1000, 1000 };
	for (int Afraid = 0; Afraid < 2; ++Afraid)
	{
		for (int Seed = 0; Seed < 20; ++Seed)
		{
			FWorld World(400 + static_cast<std::uint64_t>(Seed));
			const int Room = AddRoom(World);
			const int Id = World.AddCreature(Adult(Seed % 3, ESex::Female, static_cast<std::uint64_t>(Seed) + 1), Room, FVec2{0.0, 0.0});
			FChemistry& Body = World.FindCreature(Id)->Creature.GetChemistry();
			for (int Step = 0; Step < 60 * StepsPerSecond && !World.FindCreature(Id)->Creature.IsSleeping(); ++Step)
			{
				Body.Set(EChemical::Tiredness, 1.0);
				World.Step();
			}
			SIM_CHECK(World.FindCreature(Id)->Creature.IsSleeping());
			Body.Set(EChemical::Tiredness, 0.0);
			if (Afraid == 1)
			{
				World.FindCreature(Id)->FleeFrom = FVec2{0.5, 0.0};   // Something frightful was there.
				World.FindCreature(Id)->FleeUntilStep = World.GetStepCount() + 60 * StepsPerSecond;
			}
			int Awake = 0;
			for (int Step = 0; Step < 10 * StepsPerSecond && !World.FindCreature(Id)->bWalkedLastStep; ++Step)
			{
				Body.Set(EChemical::Fear, Afraid == 1 ? 0.8 : 0.0);
				World.Step();
				Awake += World.FindCreature(Id)->Creature.IsSleeping() ? 0 : 1;
			}
			Soonest[Afraid] = World.FindCreature(Id)->bWalkedLastStep && Awake < Soonest[Afraid] ? Awake : Soonest[Afraid];
		}
	}
	SIM_CHECK(Soonest[0] >= 26 * StepsPerSecond / 10 && Soonest[0] < 5 * StepsPerSecond);
	SIM_CHECK(Soonest[1] >= 4 * StepsPerSecond / 10 && Soonest[1] < 26 * StepsPerSecond / 10);
}

SIM_TEST(Breeding_NobodyStandsInsideAPlantOrAToyAndAllCanStillBeReached)
{
	// 0: put in the middle of a plant. 1: walks to its parent, with a plant right in the way.
	// 2: fruit lies in the middle of the plant, and it is hungry.
	for (int Case = 0; Case < 3; ++Case)
	{
		int Did = 0;
		for (int Seed = 0; Seed < 6; ++Seed)
		{
			FWorld World(600 + static_cast<std::uint64_t>(Seed));
			const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
			const int Room = AddRoom(World);
			const int Mother = World.AddCreature(Adult(0, ESex::Female, 1), Room, FVec2{0.0, 0.0});
			if (Case == 0)
			{
				World.AddObject(Seed % 2 == 0 ? Types.FruitPlant : Types.Toy, Room, FVec2{0.0, 0.0});
				const double Radius = World.GetObjectType(Seed % 2 == 0 ? Types.FruitPlant : Types.Toy).Radius;
				Run(World, 2.0);
				const FVec2 At = World.FindCreature(Mother)->Position;
				Did += std::hypot(At.X, At.Y) > 0.8 * Radius ? 1 : 0;
			}
			else if (Case == 1)
			{
				World.AddEgg(SimGenome::MakeStarter(1), ESex::Male, Room, FVec2{5.0, 0.0}, 1.0, Mother);
				Run(World, 10.0);
				SIM_CHECK(World.GetCreatureCount() == 2);
				const int Baby = World.GetCreatureAt(1).Id;
				World.FindCreature(Baby)->Position = FVec2{5.0, 0.0};
				World.AddObject(Types.FruitPlant, Room, FVec2{2.5, 0.0});
				double Closest = 100.0;
				bool bThere = false;
				for (int Step = 0; Step < 60 * StepsPerSecond && !bThere; ++Step)
				{
					World.FindCreature(Mother)->Position = FVec2{0.0, 0.0};
					World.FindCreature(Mother)->Creature.GetChemistry().Set(EChemical::Fear, 0.0);
					World.FindCreature(Baby)->Creature.GetChemistry().Set(EChemical::Fear, 0.8);
					World.Step();
					const FVec2 At = World.FindCreature(Baby)->Position;
					Closest = std::fmin(Closest, std::hypot(At.X - 2.5, At.Y));
					bThere = World.GetHeldId(*World.FindCreature(Baby)) == Mother;
				}
				Did += bThere && Closest > 0.3 ? 1 : 0;
			}
			else
			{
				World.AddObject(Types.FruitPlant, Room, FVec2{3.0, 0.0});
				World.AddObject(Types.Fruit, Room, FVec2{3.0, 0.0});
				for (int Step = 0; Step < 10 * StepsPerMinute && World.FindCreature(Mother)->BitesEaten == 0; ++Step)
				{
					World.FindCreature(Mother)->Creature.GetChemistry().Set(EChemical::Energy, 0.2);
					World.FindCreature(Mother)->Creature.GetChemistry().Set(EChemical::Tiredness, 0.0);
					World.Step();
				}
				Did += World.FindCreature(Mother)->BitesEaten > 0 ? 1 : 0;
			}
		}
		SIM_CHECK(Did == 6);
	}
}

SIM_TEST(Breeding_OneThatHasArrivedDoesNotCountAsWalking)
{
	// It stopped a rounding error short, and walked on the spot for as long as it stood there.
	int Still = 0;
	int Steps = 0;
	for (int Seed = 0; Seed < 4; ++Seed)
	{
		FWorld World(700 + static_cast<std::uint64_t>(Seed));
		SimWorldKit::AddStandardTypes(World);
		const int Room = AddRoom(World);
		for (int Id = 0; Id < 4; ++Id)
		{
			World.AddCreature(Adult(Id % 3, Id % 2 == 0 ? ESex::Female : ESex::Male, static_cast<std::uint64_t>(Id) + 1), Room, FVec2{1.3 * Id - 2.0, 0.7 * (Id % 2)});
		}
		for (int Step = 0; Step < 60 * StepsPerMinute; ++Step)
		{
			std::array<double, 4> Walked{};
			for (int Id = 0; Id < 4; ++Id)
			{
				Walked[static_cast<std::size_t>(Id)] = World.GetCreatureAt(Id).MetresWalked;
			}
			World.Step();
			for (int Id = 0; Id < 4; ++Id)
			{
				const FWorldCreature& Body = World.GetCreatureAt(Id);
				++Steps;
				Still += Body.bWalkedLastStep && Body.MetresWalked - Walked[static_cast<std::size_t>(Id)] < 1e-7 ? 1 : 0;
			}
		}
	}
	SIM_CHECK(Steps > 0 && Still == 0);
}

SIM_TEST(Breeding_NobodyTurnsRoundAtEveryStep)
{
	// One that ran from two others, one on either side, turned round twenty times a second.
	int Longest = 0;
	for (int Seed = 0; Seed < 3; ++Seed)
	{
		FWorld World(4006 + static_cast<std::uint64_t>(Seed));
		const SimOpenValley::FOpenValley Valley = SimOpenValley::Build(World);
		const FVec2 Middle = World.GetArea(Valley.SouthMeadow).Setup.Centre;
		for (int Id = 0; Id < 24; ++Id)
		{
			World.AddCreature(Adult(Id % 3, Id % 2 == 0 ? ESex::Female : ESex::Male, static_cast<std::uint64_t>(Id) + 1), Valley.SouthMeadow, Middle);
		}
		for (int Egg = 0; Egg < 8; ++Egg)
		{
			World.AddEgg(SimGenome::MakeStarter(Egg % 3), Egg % 2 == 0 ? ESex::Female : ESex::Male, Valley.SouthMeadow, Middle, 5.0, 2 * Egg, 2 * Egg + 1);
		}
		std::array<double, 64> Facing{};
		std::array<int, 64> Turns{};
		for (int Step = 0; Step < 90 * StepsPerMinute; ++Step)
		{
			World.Step();
			for (int Index = 0; Index < World.GetCreatureCount(); ++Index)
			{
				const FWorldCreature& Body = World.GetCreatureAt(Index);
				const std::size_t Id = static_cast<std::size_t>(Body.Id);
				if (Id < Facing.size())
				{
					Turns[Id] = std::cos(Body.Facing - Facing[Id]) < -0.5 ? Turns[Id] + 1 : 0;
					Facing[Id] = Body.Facing;
					Longest = Turns[Id] > Longest ? Turns[Id] : Longest;
				}
			}
		}
	}
	SIM_CHECK(Longest < 2 * FSimClock::StepsPerSecond);
}
