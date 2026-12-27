#include "SimTest.h"
#include "SimChemistry.h"
#include "SimClock.h"

#include <cmath>
#include <string>

namespace
{
	bool Near(double A, double B, double Tolerance)
	{
		return std::fabs(A - B) <= Tolerance;
	}

	void StepMany(FChemistry& Chemistry, const FBodyState& Body, int Steps)
	{
		for (int Index = 0; Index < Steps; ++Index)
		{
			Chemistry.Step(Body);
		}
	}

	// 20 steps are one second of play.
	constexpr int StepsPerSecond = 20;
}

SIM_TEST(Types_Counts)
{
	SIM_CHECK(SimTypes::ObjectKindCount == 17);
	SIM_CHECK(SimTypes::ActionCount == 12);
	SIM_CHECK(SimTypes::DriveCount == 6);
	SIM_CHECK(SimTypes::ChemicalCount == 12);
	SIM_CHECK(SimTypes::ChemicalOfDrive(EDrive::Hunger) == EChemical::Hunger);
	SIM_CHECK(SimTypes::ChemicalOfDrive(EDrive::Fear) == EChemical::Fear);
	SIM_CHECK(SimTypes::ChemicalOfDrive(EDrive::UrgeToMate) == EChemical::UrgeToMate);
}

SIM_TEST(Types_Names)
{
	SIM_CHECK(std::string(SimTypes::NameOf(EObjectKind::Self)) == "Self");
	SIM_CHECK(std::string(SimTypes::NameOf(EObjectKind::Something)) == "Something");
	SIM_CHECK(std::string(SimTypes::NameOf(EAction::Speak)) == "Speak");
	SIM_CHECK(std::string(SimTypes::NameOf(EDrive::UrgeToMate)) == "UrgeToMate");
	SIM_CHECK(std::string(SimTypes::NameOf(EChemical::Punishment)) == "Punishment");
	SIM_CHECK(std::string(SimTypes::NameOf(static_cast<EAction>(200))) == "Invalid");
}

SIM_TEST(Chem_StartsHealthy)
{
	FChemistry Chemistry;
	SIM_CHECK(Chemistry.Get(EChemical::Health) == 1.0);
	SIM_CHECK(Chemistry.IsDead() == false);
	SIM_CHECK(Chemistry.MustSleep() == false);
	for (int Drive = 0; Drive < SimTypes::DriveCount; ++Drive)
	{
		SIM_CHECK(Chemistry.GetDrive(static_cast<EDrive>(Drive)) == 0.0);
	}
}

SIM_TEST(Chem_LevelsStayInRange)
{
	FChemistry Chemistry;
	Chemistry.Add(EChemical::Energy, 5.0);
	SIM_CHECK(Chemistry.Get(EChemical::Energy) == 1.0);
	Chemistry.Add(EChemical::Energy, -9.0);
	SIM_CHECK(Chemistry.Get(EChemical::Energy) == 0.0);
	Chemistry.Set(EChemical::Fear, std::nan(""));
	SIM_CHECK(Chemistry.Get(EChemical::Fear) == 0.0);
	Chemistry.Set(EChemical::Fear, 0.4);
	Chemistry.Add(EChemical::Fear, std::nan(""));
	SIM_CHECK(Chemistry.Get(EChemical::Fear) == 0.4);
}

SIM_TEST(Chem_AgeOnlyRises)
{
	FChemistry Chemistry;
	Chemistry.Set(EChemical::Age, 0.5);
	Chemistry.Add(EChemical::Age, -0.3);
	SIM_CHECK(Chemistry.Get(EChemical::Age) == 0.5);

	// One hour of an 80 hour life.
	FChemistry Young;
	StepMany(Young, FBodyState(), 3600 * StepsPerSecond);
	SIM_CHECK(Near(Young.Get(EChemical::Age), 1.0 / 80.0, 1e-6));
}

SIM_TEST(Chem_DigestionMovesFoodToEnergy)
{
	FChemistry Chemistry;
	StepMany(Chemistry, FBodyState(), 60 * StepsPerSecond);
	// In 60 seconds: 0.1 digested, 0.025 used by living.
	SIM_CHECK(Near(Chemistry.Get(EChemical::StoredFood), 0.4, 1e-6));
	SIM_CHECK(Near(Chemistry.Get(EChemical::Energy), 0.775, 1e-6));
}

SIM_TEST(Chem_MovingUsesMoreEnergy)
{
	FChemistry Still;
	FChemistry Walking;
	FBodyState Moving;
	Moving.bMoving = true;
	StepMany(Still, FBodyState(), 1200);
	StepMany(Walking, Moving, 1200);
	SIM_CHECK(Walking.Get(EChemical::Energy) < Still.Get(EChemical::Energy));
	SIM_CHECK(Walking.Get(EChemical::Tiredness) > Still.Get(EChemical::Tiredness));
}

SIM_TEST(Chem_HungerRisesWhenEmptyAndFallsAfterEating)
{
	FChemistry Chemistry;
	Chemistry.Set(EChemical::StoredFood, 0.0);
	Chemistry.Set(EChemical::Energy, 0.3);
	StepMany(Chemistry, FBodyState(), 60 * StepsPerSecond);
	SIM_CHECK(Chemistry.GetDrive(EDrive::Hunger) > 0.7);

	// A meal. Hunger falls within seconds, and the fall is its own reward.
	Chemistry.Add(EChemical::StoredFood, 0.9);
	double PeakReward = 0.0;
	for (int Index = 0; Index < 5 * StepsPerSecond; ++Index)
	{
		Chemistry.Step(FBodyState());
		if (Chemistry.Get(EChemical::Reward) > PeakReward)
		{
			PeakReward = Chemistry.Get(EChemical::Reward);
		}
	}
	SIM_CHECK(Chemistry.GetDrive(EDrive::Hunger) < 0.1);
	SIM_CHECK(PeakReward > 0.1);
}

SIM_TEST(Chem_StarvingHurtsAndKills)
{
	FChemistry Chemistry;
	Chemistry.Set(EChemical::StoredFood, 0.0);
	Chemistry.Set(EChemical::Energy, 0.0);

	StepMany(Chemistry, FBodyState(), 10000);
	SIM_CHECK(Chemistry.Get(EChemical::Pain) > 0.3);
	SIM_CHECK(Chemistry.IsDead() == false);

	// Four hours from full health to dead.
	int Steps = 10000;
	while (!Chemistry.IsDead() && Steps < 300000)
	{
		Chemistry.Step(FBodyState());
		++Steps;
	}
	SIM_CHECK(Chemistry.IsDead());
	SIM_CHECK(Steps > 287990);
	SIM_CHECK(Steps < 288010);

	// Nothing changes after death.
	const double AgeAtDeath = Chemistry.Get(EChemical::Age);
	StepMany(Chemistry, FBodyState(), 100);
	SIM_CHECK(Chemistry.Get(EChemical::Age) == AgeAtDeath);
}

SIM_TEST(Chem_PainAloneNeverKills)
{
	FChemistry Chemistry;
	for (int Index = 0; Index < 10000; ++Index)
	{
		Chemistry.Set(EChemical::Pain, 1.0);
		Chemistry.Step(FBodyState());
	}
	SIM_CHECK(Chemistry.IsDead() == false);
	SIM_CHECK(Chemistry.Get(EChemical::Health) == 1.0);
}

SIM_TEST(Chem_PainFades)
{
	FChemistry Chemistry;
	Chemistry.Set(EChemical::Pain, 0.8);
	StepMany(Chemistry, FBodyState(), 20 * StepsPerSecond);
	SIM_CHECK(Near(Chemistry.Get(EChemical::Pain), 0.4, 1e-6));
}

SIM_TEST(Chem_Tiredness)
{
	FChemistry Awake;
	StepMany(Awake, FBodyState(), 240 * StepsPerSecond);
	SIM_CHECK(Near(Awake.Get(EChemical::Tiredness), 0.1, 1e-6));

	FBodyState Sleeping;
	Sleeping.bSleeping = true;
	FBodyState SleepingOnBed = Sleeping;
	SleepingOnBed.bOnBed = true;
	FBodyState Resting;
	Resting.bResting = true;

	FChemistry OnGround;
	FChemistry OnBed;
	FChemistry Sitting;
	OnGround.Set(EChemical::Tiredness, 0.5);
	OnBed.Set(EChemical::Tiredness, 0.5);
	Sitting.Set(EChemical::Tiredness, 0.5);
	StepMany(OnGround, Sleeping, 100 * StepsPerSecond);
	StepMany(OnBed, SleepingOnBed, 100 * StepsPerSecond);
	StepMany(Sitting, Resting, 100 * StepsPerSecond);
	SIM_CHECK(Near(OnGround.Get(EChemical::Tiredness), 0.5 - 100.0 / 1200.0, 1e-6));
	SIM_CHECK(Near(OnBed.Get(EChemical::Tiredness), 0.375, 1e-6));
	SIM_CHECK(Sitting.Get(EChemical::Tiredness) < 0.5);
	SIM_CHECK(Sitting.Get(EChemical::Tiredness) > OnGround.Get(EChemical::Tiredness));
}

SIM_TEST(Chem_MustSleep)
{
	FChemistry Chemistry;
	Chemistry.Set(EChemical::Tiredness, 0.5);
	SIM_CHECK(Chemistry.MustSleep() == false);
	Chemistry.Set(EChemical::Tiredness, 0.96);
	SIM_CHECK(Chemistry.MustSleep());
}

SIM_TEST(Chem_FearFromPainAndHazards)
{
	FChemistry Chemistry;
	Chemistry.Add(EChemical::Pain, 0.4);
	Chemistry.Step(FBodyState());
	SIM_CHECK(Chemistry.GetDrive(EDrive::Fear) > 0.19);
	SIM_CHECK(Chemistry.GetDrive(EDrive::Fear) < 0.21);

	// The same pain does not frighten twice.
	Chemistry.Step(FBodyState());
	SIM_CHECK(Chemistry.GetDrive(EDrive::Fear) < 0.21);

	FChemistry NearHazard;
	FBodyState Close;
	Close.HazardNearness = 1.0;
	StepMany(NearHazard, Close, 2 * StepsPerSecond);
	SIM_CHECK(Near(NearHazard.GetDrive(EDrive::Fear), 0.4, 1e-6));

	// Fear halves in 15 seconds once the hazard is gone.
	StepMany(NearHazard, FBodyState(), 15 * StepsPerSecond);
	SIM_CHECK(Near(NearHazard.GetDrive(EDrive::Fear), 0.2, 1e-6));
}

SIM_TEST(Chem_UrgeOnlyInHealthyAdults)
{
	FBodyState Adult;
	Adult.bAdult = true;

	FChemistry Child;
	StepMany(Child, FBodyState(), 1000);
	SIM_CHECK(Child.GetDrive(EDrive::UrgeToMate) == 0.0);

	FChemistry Grown;
	StepMany(Grown, Adult, 1000);
	SIM_CHECK(Grown.GetDrive(EDrive::UrgeToMate) > 0.0);

	FChemistry Sick;
	Sick.Set(EChemical::Health, 0.5);
	StepMany(Sick, Adult, 1000);
	SIM_CHECK(Sick.GetDrive(EDrive::UrgeToMate) == 0.0);
}

SIM_TEST(Chem_RewardAndPunishmentFade)
{
	FChemistry Chemistry;
	Chemistry.Set(EChemical::Reward, 0.8);
	Chemistry.Set(EChemical::Punishment, 0.6);
	StepMany(Chemistry, FBodyState(), 2 * StepsPerSecond);
	SIM_CHECK(Near(Chemistry.Get(EChemical::Reward), 0.4, 1e-6));
	SIM_CHECK(Near(Chemistry.Get(EChemical::Punishment), 0.3, 1e-6));
}

SIM_TEST(Chem_SelfRewardWhenDriveFalls)
{
	FChemistry Chemistry;
	Chemistry.Set(EChemical::Boredom, 0.6);
	Chemistry.Step(FBodyState());
	SIM_CHECK(Chemistry.Get(EChemical::Reward) == 0.0);

	// Play lowers boredom, and that fall is rewarded with nobody there.
	Chemistry.Add(EChemical::Boredom, -0.3);
	Chemistry.Step(FBodyState());
	// Reward = 2 x the fall (0.3) x the level before it (0.6).
	SIM_CHECK(Chemistry.Get(EChemical::Reward) > 0.35);
	SIM_CHECK(Chemistry.Get(EChemical::Reward) < 0.37);
}

SIM_TEST(Chem_HealsOnlyWhenResting)
{
	FBodyState Resting;
	Resting.bResting = true;

	FChemistry Busy;
	FChemistry Calm;
	Busy.Set(EChemical::Health, 0.5);
	Calm.Set(EChemical::Health, 0.5);
	StepMany(Busy, FBodyState(), 360 * StepsPerSecond);
	StepMany(Calm, Resting, 360 * StepsPerSecond);
	SIM_CHECK(Busy.Get(EChemical::Health) == 0.5);
	SIM_CHECK(Near(Calm.Get(EChemical::Health), 0.6, 1e-6));
}

SIM_TEST(Chem_SameInputsSameResult)
{
	FChemistry A;
	FChemistry B;
	FBodyState Body;
	for (int Index = 0; Index < 5000; ++Index)
	{
		Body.bMoving = (Index % 7) < 3;
		Body.HazardNearness = (Index % 400) < 20 ? 0.5 : 0.0;
		if (Index % 900 == 0)
		{
			A.Add(EChemical::Pain, 0.2);
			B.Add(EChemical::Pain, 0.2);
		}
		A.Step(Body);
		B.Step(Body);
	}
	for (int Chemical = 0; Chemical < SimTypes::ChemicalCount; ++Chemical)
	{
		SIM_CHECK(A.Get(static_cast<EChemical>(Chemical)) == B.Get(static_cast<EChemical>(Chemical)));
	}
}

SIM_TEST(Chem_SaveAndRestore)
{
	FChemistry Original;
	Original.Add(EChemical::Pain, 0.5);
	Original.Set(EChemical::Boredom, 0.7);
	StepMany(Original, FBodyState(), 500);
	Original.Add(EChemical::Boredom, -0.2);

	FChemistry Loaded;
	Loaded.SetSavedState(Original.GetSavedState());

	StepMany(Original, FBodyState(), 500);
	StepMany(Loaded, FBodyState(), 500);
	for (int Chemical = 0; Chemical < SimTypes::ChemicalCount; ++Chemical)
	{
		SIM_CHECK(Original.Get(static_cast<EChemical>(Chemical)) == Loaded.Get(static_cast<EChemical>(Chemical)));
	}
}

SIM_TEST(Chem_EatingWhenFullIsUncomfortable)
{
	FChemistry Chemistry;
	Chemistry.Set(EChemical::Energy, 1.0);
	Chemistry.Set(EChemical::StoredFood, 0.9);
	Chemistry.Step(FBodyState());
	SIM_CHECK(Chemistry.Get(EChemical::Punishment) == 0.0);

	// A bite on a full stomach.
	Chemistry.Add(EChemical::StoredFood, 0.05);
	Chemistry.Step(FBodyState());
	// Punishment = 2 x the food (0.05) x how full it is (about 0.94).
	SIM_CHECK(Chemistry.Get(EChemical::Punishment) > 0.09);
	SIM_CHECK(Chemistry.Get(EChemical::Punishment) < 0.10);
	// Being full is no reward either.
	SIM_CHECK(Chemistry.Get(EChemical::Reward) == 0.0);
}

SIM_TEST(Chem_EatingWithRoomIsNotUncomfortable)
{
	// Hungry: energy and stored food are both low.
	FChemistry Hungry;
	Hungry.Set(EChemical::Energy, 0.3);
	Hungry.Set(EChemical::StoredFood, 0.1);
	Hungry.Step(FBodyState());
	Hungry.Add(EChemical::StoredFood, 0.05);
	Hungry.Step(FBodyState());
	SIM_CHECK(Hungry.Get(EChemical::Punishment) == 0.0);

	// Not hungry, but not full yet: the reserve is just under the level where hunger is zero.
	FChemistry Content;
	Content.Set(EChemical::Energy, 0.7);
	Content.Set(EChemical::StoredFood, 0.4);
	Content.Step(FBodyState());
	Content.Add(EChemical::StoredFood, 0.05);
	Content.Step(FBodyState());
	SIM_CHECK(Content.Get(EChemical::Punishment) == 0.0);
}

SIM_TEST(Chem_FoodWithNoRoomStillCounts)
{
	// Completely stuffed: the bite does not fit, and it is still felt.
	FChemistry Chemistry;
	Chemistry.Set(EChemical::Energy, 1.0);
	Chemistry.Set(EChemical::StoredFood, 1.0);
	Chemistry.Step(FBodyState());
	Chemistry.Add(EChemical::StoredFood, 0.05);
	SIM_CHECK(Chemistry.Get(EChemical::StoredFood) == 1.0);
	Chemistry.Step(FBodyState());
	SIM_CHECK(Chemistry.Get(EChemical::Punishment) > 0.09);

	// Setting a level outright is not eating.
	FChemistry Loaded;
	Loaded.Set(EChemical::Energy, 1.0);
	Loaded.Set(EChemical::StoredFood, 1.0);
	Loaded.Step(FBodyState());
	SIM_CHECK(Loaded.Get(EChemical::Punishment) == 0.0);

	// Taking food away is not eating either.
	Loaded.Add(EChemical::StoredFood, -0.05);
	Loaded.Step(FBodyState());
	SIM_CHECK(Loaded.Get(EChemical::Punishment) == 0.0);
}

SIM_TEST(Chem_SaveKeepsABiteJustEaten)
{
	FChemistry Original;
	Original.Set(EChemical::Energy, 1.0);
	Original.Set(EChemical::StoredFood, 0.9);
	Original.Step(FBodyState());
	// Saved between the bite and the step that feels it.
	Original.Add(EChemical::StoredFood, 0.05);

	FChemistry Loaded;
	Loaded.SetSavedState(Original.GetSavedState());

	Original.Step(FBodyState());
	Loaded.Step(FBodyState());
	SIM_CHECK(Original.Get(EChemical::Punishment) > 0.0);
	SIM_CHECK(Original.Get(EChemical::Punishment) == Loaded.Get(EChemical::Punishment));
}

SIM_TEST(Chem_UrgeFadesWhenItCannotBreedAndThatIsNoReward)
{
	// An adult builds up the urge to mate. Once it is old, or hungry, the urge
	// fades away. Fading is not relief, so the creature is not rewarded for it.
	FBodyState Adult;
	Adult.bAdult = true;
	FChemistry Chemistry;
	Chemistry.Set(EChemical::Energy, 1.0);
	Chemistry.Set(EChemical::StoredFood, 1.0);
	StepMany(Chemistry, Adult, 1800 * StepsPerSecond);
	SIM_CHECK(Chemistry.GetDrive(EDrive::UrgeToMate) > 0.9);

	FBodyState Old;
	Old.bAdult = false;
	// Clear what built up meanwhile, so that only the urge is left to fall.
	Chemistry.Set(EChemical::Tiredness, 0.0);
	Chemistry.Set(EChemical::Boredom, 0.0);
	Chemistry.Step(Old);
	Chemistry.Set(EChemical::Reward, 0.0);
	double MostReward = 0.0;
	for (int Index = 0; Index < 900 * StepsPerSecond; ++Index)
	{
		// Kept fed, so that no other drive falls and rewards it.
		Chemistry.Set(EChemical::Energy, 1.0);
		Chemistry.Set(EChemical::StoredFood, 1.0);
		Chemistry.Set(EChemical::Tiredness, 0.0);
		Chemistry.Set(EChemical::Boredom, 0.0);
		Chemistry.Step(Old);
		if (Chemistry.Get(EChemical::Reward) > MostReward)
		{
			MostReward = Chemistry.Get(EChemical::Reward);
		}
	}
	SIM_CHECK(Near(Chemistry.GetDrive(EDrive::UrgeToMate), 0.5, 0.06));
	SIM_CHECK(MostReward == 0.0);

	// Relief that comes from outside still counts: mating lowers the urge and is rewarded.
	Chemistry.Add(EChemical::UrgeToMate, -0.4);
	Chemistry.Step(Old);
	SIM_CHECK(Chemistry.Get(EChemical::Reward) > 0.1);
}

SIM_TEST(Chem_OldAgeSlowsHealingUntilItStops)
{
	FBodyState Resting;
	Resting.bResting = true;
	FBodyState RestingOld = Resting;
	RestingOld.OldAge = 0.5;
	FBodyState RestingAtTheEnd = Resting;
	RestingAtTheEnd.OldAge = 1.0;

	FChemistryGenes Genes;
	Genes.AgeingHealthPerSecond = 0.0;   // To see healing by itself.
	FChemistry Young(Genes);
	FChemistry Old(Genes);
	FChemistry AtTheEnd(Genes);
	Young.Set(EChemical::Health, 0.5);
	Old.Set(EChemical::Health, 0.5);
	AtTheEnd.Set(EChemical::Health, 0.5);
	StepMany(Young, Resting, 600 * StepsPerSecond);
	StepMany(Old, RestingOld, 600 * StepsPerSecond);
	StepMany(AtTheEnd, RestingAtTheEnd, 600 * StepsPerSecond);

	// Ten minutes of rest heal 1/6 when young, half of that halfway through old age, and nothing at the end.
	SIM_CHECK(Near(Young.Get(EChemical::Health), 0.5 + 1.0 / 6.0, 1e-6));
	SIM_CHECK(Near(Old.Get(EChemical::Health), 0.5 + 1.0 / 12.0, 1e-6));
	SIM_CHECK(Near(AtTheEnd.Get(EChemical::Health), 0.5, 1e-9));
}

SIM_TEST(Chem_OldAgeWearsHealthAwayFasterAndFaster)
{
	FBodyState Early;
	Early.OldAge = 0.5;
	FBodyState Late;
	Late.OldAge = 1.0;

	FChemistry Before;
	FChemistry Halfway;
	FChemistry AtTheEnd;
	StepMany(Before, FBodyState(), 600 * StepsPerSecond);
	StepMany(Halfway, Early, 600 * StepsPerSecond);
	StepMany(AtTheEnd, Late, 600 * StepsPerSecond);

	// Nothing before old age. Then the default 1/12600 a second at the very
	// end, and a quarter of that halfway there.
	SIM_CHECK(Before.Get(EChemical::Health) == 1.0);
	SIM_CHECK(Near(Halfway.Get(EChemical::Health), 1.0 - 0.25 * 600.0 / 12600.0, 1e-6));
	SIM_CHECK(Near(AtTheEnd.Get(EChemical::Health), 1.0 - 600.0 / 12600.0, 1e-6));

	// At the very end of old age a creature that does nothing else lasts three and a half hours.
	StepMany(AtTheEnd, Late, 12600 * StepsPerSecond);
	SIM_CHECK(AtTheEnd.IsDead());
}

SIM_TEST(Chem_BeingHurtIsItsOwnPunishment)
{
	FChemistry Chemistry;
	Chemistry.Step(FBodyState());
	SIM_CHECK(Chemistry.Get(EChemical::Punishment) == 0.0);

	// A knock: pain arrives from outside.
	Chemistry.Add(EChemical::Pain, 0.3);
	Chemistry.Step(FBodyState());
	const double AfterKnock = Chemistry.Get(EChemical::Punishment);
	// About 2 x the rise (0.3) x the level it rose to (0.3), plus a little for the fear that comes with pain.
	SIM_CHECK(AfterKnock > 0.15);
	SIM_CHECK(AfterKnock < 0.25);

	// The pain wearing off afterwards is neither punishment nor reward.
	for (int Step = 0; Step < 20 * FSimClock::StepsPerSecond; ++Step)
	{
		Chemistry.Step(FBodyState());
	}
	SIM_CHECK(Chemistry.GetDrive(EDrive::Pain) < 0.3);
	SIM_CHECK(Chemistry.Get(EChemical::Punishment) < 0.01);
	SIM_CHECK(Chemistry.Get(EChemical::Reward) < 0.02);
}

SIM_TEST(Chem_DarknessMakesACreatureSleepier)
{
	FChemistry Day;
	FChemistry Night;
	FBodyState Dark;
	Dark.Darkness = 1.0;
	for (int Step = 0; Step < 600 * FSimClock::StepsPerSecond; ++Step)
	{
		Day.Step(FBodyState());
		Night.Step(Dark);
	}
	// Half as fast again in full darkness.
	const double Ratio = Night.Get(EChemical::Tiredness) / Day.Get(EChemical::Tiredness);
	SIM_CHECK(Ratio > 1.45 && Ratio < 1.55);
}

SIM_TEST(Chem_GoingVeryHungryComesInPangs)
{
	// Counts the pangs: each one is a sudden rise in punishment.
	// AfterFoodOneStepIn: 0 for never, 1 for always, 2 for every other step.
	const auto CountPangs = [](double Hunger, bool bSleeping, double* OutSharpest, int AfterFoodOneStepIn = 0)
	{
		FChemistry Chemistry;
		FBodyState Body;
		Body.bSleeping = bSleeping;
		int Pangs = 0;
		double Sharpest = 0.0;
		for (int Step = 0; Step < 60 * StepsPerSecond; ++Step)
		{
			Body.bAfterFood = AfterFoodOneStepIn > 0 && Step % AfterFoodOneStepIn == 0;
			// Held at one level of hunger, with no pain to add punishment of its own.
			Chemistry.Set(EChemical::Hunger, Hunger);
			Chemistry.Set(EChemical::Pain, 0.0);
			Chemistry.Set(EChemical::Fear, 0.0);
			const double Before = Chemistry.Get(EChemical::Punishment);
			Chemistry.Step(Body);
			const double Rise = Chemistry.Get(EChemical::Punishment) - Before;
			if (Rise > 0.001)
			{
				++Pangs;
				Sharpest = Rise > Sharpest ? Rise : Sharpest;
			}
		}
		if (OutSharpest != nullptr)
		{
			*OutSharpest = Sharpest;
		}
		return Pangs;
	};

	// Starving and awake: a pang every five seconds, each as sharp as an act that fails.
	double Sharpest = 0.0;
	const int AtFull = CountPangs(1.0, false, &Sharpest);
	SIM_CHECK(AtFull == 11 || AtFull == 12);   // In one minute.
	SIM_CHECK(Sharpest > 0.045 && Sharpest <= 0.05);
	// Less hungry, milder pangs.
	const int AtNineTenths = CountPangs(0.9, false, &Sharpest);
	SIM_CHECK(AtNineTenths == 11 || AtNineTenths == 12);
	SIM_CHECK(Sharpest > 0.02 && Sharpest < 0.03);
	// Merely hungry: none. A creature with enough food never feels one.
	SIM_CHECK(CountPangs(0.75, false, nullptr) == 0);
	// Asleep: none.
	SIM_CHECK(CountPangs(1.0, true, nullptr) == 0);
	// Going after food all the while: none. Half the while: half as many.
	SIM_CHECK(CountPangs(1.0, false, nullptr, 1) == 0);
	const int HalfTheTime = CountPangs(1.0, false, nullptr, 2);
	SIM_CHECK(HalfTheTime == 5 || HalfTheTime == 6);
}
