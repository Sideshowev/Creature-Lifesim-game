#include "SimTest.h"
#include "SimBrain.h"
#include "SimClock.h"

namespace
{
	std::size_t K(EObjectKind Kind)
	{
		return static_cast<std::size_t>(Kind);
	}

	std::size_t D(EDrive Drive)
	{
		return static_cast<std::size_t>(Drive);
	}

	int Ki(EObjectKind Kind)
	{
		return static_cast<int>(Kind);
	}

	int Di(EDrive Drive)
	{
		return static_cast<int>(Drive);
	}

	// Reward and punishment fade with a two second half-life, as in the chemistry.
	constexpr double FadePerStep = 0.9659363289248456;

	// Runs the brain for a number of decisions and counts how often it chose Target.
	// Each time it chooses Target it is given the reward and punishment named.
	int CountAction(FBrain& Brain, FBrainInputs Inputs, FSimRandom& Random, int Decisions,
		EAction Target, double RewardOnTarget = 0.0, double PunishOnTarget = 0.0)
	{
		int Count = 0;
		int Made = 0;
		while (Made < Decisions)
		{
			Inputs.Reward *= FadePerStep;
			Inputs.Punishment *= FadePerStep;
			const FBrainOutput& Output = Brain.Step(Inputs, Random);
			if (!Output.bNewDecision)
			{
				continue;
			}
			++Made;
			if (Output.Action == Target)
			{
				++Count;
				Inputs.Reward += RewardOnTarget;
				Inputs.Punishment += PunishOnTarget;
				if (Inputs.Reward > 1.0)
				{
					Inputs.Reward = 1.0;
				}
				if (Inputs.Punishment > 1.0)
				{
					Inputs.Punishment = 1.0;
				}
			}
		}
		return Count;
	}

	void StepMany(FBrain& Brain, const FBrainInputs& Inputs, FSimRandom& Random, int Steps)
	{
		for (int Index = 0; Index < Steps; ++Index)
		{
			Brain.Step(Inputs, Random);
		}
	}
}

SIM_TEST(Brain_BlankBrainTriesManyActions)
{
	FBrain Brain;
	FSimRandom Random(1);
	FBrainInputs Inputs;
	Inputs.Nearness[K(EObjectKind::Toy)] = 0.5;

	bool bSeen[SimTypes::ActionCount] = {};
	for (int Made = 0; Made < 1500;)
	{
		const FBrainOutput& Output = Brain.Step(Inputs, Random);
		if (Output.bNewDecision)
		{
			++Made;
			bSeen[static_cast<int>(Output.Action)] = true;
		}
	}
	int Distinct = 0;
	for (bool bOne : bSeen)
	{
		Distinct += bOne ? 1 : 0;
	}
	SIM_CHECK(Distinct >= 10);
}

SIM_TEST(Brain_KeepsAtWhatItChose)
{
	// Nothing to choose between the actions: only the noise that breaks ties.
	const auto Changes = [](double StayPull)
	{
		FBrainGenes Genes;
		Genes.StayPull = StayPull;
		Genes.ExploreBase = 0.0;
		Genes.ExploreWhenBored = 0.0;
		Genes.ExploreWhenYoung = 0.0;
		FBrain Brain(Genes);
		FSimRandom Random(3);
		FBrainInputs Inputs;
		Inputs.Nearness[K(EObjectKind::Toy)] = 0.5;
		EAction Last = Brain.Step(Inputs, Random).Action;
		int Count = 0;
		for (int Step = 0; Step < 300 * FSimClock::StepsPerSecond; ++Step)
		{
			const EAction Now = Brain.Step(Inputs, Random).Action;
			Count += Now != Last ? 1 : 0;
			Last = Now;
		}
		return Count;
	};
	const int Twitchy = Changes(0.0);
	const int Steady = Changes(FBrainGenes().StayPull);
	SIM_CHECK(Twitchy > 900);              // Nearly every decision, three or four times a second.
	SIM_CHECK(Steady < 200);               // Once in a second and a half at the most...
	SIM_CHECK(Steady > 30);                // ...and it never gets stuck.
}

SIM_TEST(Brain_AStrongerReasonStillWinsAtOnce)
{
	// It has just chosen something. Then it gets hungry beside a fruit.
	FBrain Brain;
	SIM_CHECK(Brain.AddInstinct(FInstinct{Di(EDrive::Hunger), Ki(EObjectKind::Fruit), EAction::Eat, true, 0.5}));
	FSimRandom Random(4);
	FBrainInputs Inputs;
	Inputs.Nearness[K(EObjectKind::Fruit)] = 0.9;
	int AtOnce = 0;
	for (int Try = 0; Try < 40; ++Try)
	{
		Inputs.Drives[D(EDrive::Hunger)] = 0.0;
		StepMany(Brain, Inputs, Random, 100);
		Inputs.Drives[D(EDrive::Hunger)] = 0.6;
		StepMany(Brain, Inputs, Random, FBrainGenes().DecisionIntervalSteps);
		AtOnce += Brain.GetOutput().Action == EAction::Eat ? 1 : 0;
	}
	SIM_CHECK(AtOnce >= 34);               // All but the odd time it was trying something at random.
}

SIM_TEST(Brain_SameSeedSameChoices)
{
	FBrain A;
	FBrain B;
	SimBrain::AddStarterInstincts(A);
	SimBrain::AddStarterInstincts(B);
	FSimRandom RandomA(9, 2);
	FSimRandom RandomB(9, 2);
	FBrainInputs Inputs;
	Inputs.Nearness[K(EObjectKind::Fruit)] = 0.6;
	Inputs.Nearness[K(EObjectKind::Hand)] = 0.4;
	for (int Index = 0; Index < 4000; ++Index)
	{
		Inputs.Drives[D(EDrive::Hunger)] = (Index % 1000) / 1000.0;
		Inputs.Reward = (Index % 300) == 0 ? 0.5 : Inputs.Reward * FadePerStep;
		const FBrainOutput& OutA = A.Step(Inputs, RandomA);
		const FBrainOutput& OutB = B.Step(Inputs, RandomB);
		SIM_CHECK(OutA.Action == OutB.Action);
		SIM_CHECK(OutA.FocusKind == OutB.FocusKind);
	}
	SIM_CHECK(A.GetLink(Di(EDrive::Hunger), Ki(EObjectKind::Fruit), EAction::Eat)
		== B.GetLink(Di(EDrive::Hunger), Ki(EObjectKind::Fruit), EAction::Eat));
}

SIM_TEST(Brain_NothingSensedNoFocus)
{
	FBrain Brain;
	FSimRandom Random(1);
	const FBrainOutput& Output = Brain.Step(FBrainInputs(), Random);
	SIM_CHECK(Output.bNewDecision);
	SIM_CHECK(Output.FocusKind == SimBrain::NoFocus);
}

SIM_TEST(Brain_AttendsToTheNearest)
{
	FBrain Brain;
	FSimRandom Random(1);
	FBrainInputs Inputs;
	Inputs.Nearness[K(EObjectKind::Food)] = 0.3;
	Inputs.Nearness[K(EObjectKind::Toy)] = 0.9;
	SIM_CHECK(Brain.Step(Inputs, Random).FocusKind == Ki(EObjectKind::Toy));
}

SIM_TEST(Brain_AttentionHoldsThenMoves)
{
	FBrain Brain;
	FSimRandom Random(1);
	FBrainInputs Inputs;
	Inputs.Nearness[K(EObjectKind::Toy)] = 0.9;
	SIM_CHECK(Brain.Step(Inputs, Random).FocusKind == Ki(EObjectKind::Toy));

	// Food is now a little nearer, but attention holds for a second.
	Inputs.Nearness[K(EObjectKind::Food)] = 0.95;
	StepMany(Brain, Inputs, Random, 5);
	SIM_CHECK(Brain.GetOutput().FocusKind == Ki(EObjectKind::Toy));
	StepMany(Brain, Inputs, Random, 20);
	SIM_CHECK(Brain.GetOutput().FocusKind == Ki(EObjectKind::Food));

	// Something that just hurt takes attention at once.
	Inputs.Nearness[K(EObjectKind::Hazard)] = 0.5;
	Inputs.ExtraPull[K(EObjectKind::Hazard)] = 2.0;
	StepMany(Brain, Inputs, Random, 5);
	SIM_CHECK(Brain.GetOutput().FocusKind == Ki(EObjectKind::Hazard));
}

SIM_TEST(Brain_HungerPullsAttentionToFood)
{
	FBrain Brain;
	SimBrain::AddStarterInstincts(Brain);
	FSimRandom Random(1);
	FBrainInputs Inputs;
	Inputs.Nearness[K(EObjectKind::Toy)] = 0.9;
	Inputs.Nearness[K(EObjectKind::Fruit)] = 0.3;
	SIM_CHECK(Brain.Step(Inputs, Random).FocusKind == Ki(EObjectKind::Toy));

	FBrain Hungry;
	SimBrain::AddStarterInstincts(Hungry);
	Inputs.Drives[D(EDrive::Hunger)] = 0.9;
	SIM_CHECK(Hungry.Step(Inputs, Random).FocusKind == Ki(EObjectKind::Fruit));
}

SIM_TEST(Brain_InstinctEatsWhenHungry)
{
	FSimRandom Random(3);
	FBrainInputs Inputs;
	Inputs.Nearness[K(EObjectKind::Fruit)] = 0.8;

	FBrain Full;
	SimBrain::AddStarterInstincts(Full);
	SIM_CHECK(CountAction(Full, Inputs, Random, 200, EAction::Eat) < 50);

	FBrain Hungry;
	SimBrain::AddStarterInstincts(Hungry);
	Inputs.Drives[D(EDrive::Hunger)] = 0.8;
	SIM_CHECK(CountAction(Hungry, Inputs, Random, 200, EAction::Eat) > 150);
}

SIM_TEST(Brain_InstinctKeepsAwayFromHazards)
{
	FBrain Brain;
	SimBrain::AddStarterInstincts(Brain);
	FSimRandom Random(4);
	FBrainInputs Inputs;
	Inputs.Nearness[K(EObjectKind::Hazard)] = 0.8;
	SIM_CHECK(CountAction(Brain, Inputs, Random, 500, EAction::Come) < 10);
}

SIM_TEST(Brain_LearnsFromReward)
{
	// No instincts: a blank brain finds out that eating fruit when hungry is good.
	FBrain Brain;
	FSimRandom Random(5);
	FBrainInputs Inputs;
	Inputs.Nearness[K(EObjectKind::Fruit)] = 0.8;
	Inputs.Drives[D(EDrive::Hunger)] = 0.8;

	CountAction(Brain, Inputs, Random, 800, EAction::Eat, 0.5);
	Inputs.Reward = 0.0;
	SIM_CHECK(CountAction(Brain, Inputs, Random, 200, EAction::Eat, 0.5) > 150);
	SIM_CHECK(Brain.GetLink(Di(EDrive::Hunger), Ki(EObjectKind::Fruit), EAction::Eat) > 0.5);

	// The rivals in the same situation stay low.
	SIM_CHECK(Brain.GetLink(Di(EDrive::Hunger), Ki(EObjectKind::Fruit), EAction::Hit) < 0.3);
	SIM_CHECK(Brain.GetAttentionLink(EDrive::Hunger, EObjectKind::Fruit) > 0.0);
}

SIM_TEST(Brain_PunishmentOverturnsAnInstinct)
{
	// Born drawn to the hand. Heavy slapping undoes it.
	FBrain Brain;
	SimBrain::AddStarterInstincts(Brain);
	FSimRandom Random(6);
	FBrainInputs Inputs;
	Inputs.Nearness[K(EObjectKind::Hand)] = 0.8;

	SIM_CHECK(Brain.GetLink(SimBrain::NoDrive, Ki(EObjectKind::Hand), EAction::Come) > 0.4);
	CountAction(Brain, Inputs, Random, 400, EAction::Come, 0.0, 0.5);
	Inputs.Punishment = 0.0;
	SIM_CHECK(CountAction(Brain, Inputs, Random, 200, EAction::Come, 0.0, 0.5) < 10);
	SIM_CHECK(Brain.GetLink(SimBrain::NoDrive, Ki(EObjectKind::Hand), EAction::Come) < 0.0);
}

SIM_TEST(Brain_RewardFromOutsideTeachesAboutTheThingNotTheFeelingAlone)
{
	// Hungry, looking at a toy, and rewarded from outside (a scratch) each time it wanders.
	FBrain Brain;
	FSimRandom Random(7);
	FBrainInputs Inputs;
	Inputs.Nearness[K(EObjectKind::Toy)] = 0.8;
	Inputs.Drives[D(EDrive::Hunger)] = 0.8;
	CountAction(Brain, Inputs, Random, 600, EAction::Wander, 0.5);

	// It learned to wander when it looks at the toy, hungry or not.
	SIM_CHECK(Brain.GetLink(Di(EDrive::Hunger), Ki(EObjectKind::Toy), EAction::Wander) > 0.5);
	SIM_CHECK(Brain.GetLink(SimBrain::NoDrive, Ki(EObjectKind::Toy), EAction::Wander) > 0.5);
	// It did not learn to wander whenever it is hungry, whatever it looks at.
	SIM_CHECK(Brain.GetLink(Di(EDrive::Hunger), SimBrain::AnyKind, EAction::Wander) == 0.0);

	// Punishment from outside is the same: it cannot undo what a creature is
	// born knowing to do about a feeling. Slapped each time it runs while
	// afraid, it still runs when afraid.
	FBrain Afraid;
	SimBrain::AddStarterInstincts(Afraid);
	FBrainInputs Scared;
	Scared.Nearness[K(EObjectKind::Hand)] = 0.8;
	Scared.Drives[D(EDrive::Fear)] = 0.9;
	const double Born = Afraid.GetLink(Di(EDrive::Fear), SimBrain::AnyKind, EAction::Run);
	SIM_CHECK(Born > 0.4);
	CountAction(Afraid, Scared, Random, 300, EAction::Run, 0.0, 0.5);
	SIM_CHECK(Afraid.GetLink(Di(EDrive::Fear), SimBrain::AnyKind, EAction::Run) > Born - 0.01);
	// What it learned is that running from the hand, afraid, goes badly.
	SIM_CHECK(Afraid.GetLink(Di(EDrive::Fear), Ki(EObjectKind::Hand), EAction::Run) < 0.0);

	// Relief of the feeling itself still teaches the feeling-alone cell:
	// eating when hungry is good whatever the food looks like.
	FBrain Eater;
	FBrainInputs Hungry;
	Hungry.Nearness[K(EObjectKind::Fruit)] = 0.8;
	Hungry.Drives[D(EDrive::Hunger)] = 0.8;
	int Made = 0;
	bool bJustAte = false;
	while (Made < 600)
	{
		// The step after it eats, its reward rises and all of the rise is hunger relieved.
		const double Faded = Hungry.Reward * FadePerStep;
		Hungry.Reward = bJustAte ? Faded + 0.3 : Faded;
		Hungry.DriveRelief = {};
		Hungry.DriveRelief[D(EDrive::Hunger)] = bJustAte ? 0.3 : 0.0;
		bJustAte = false;
		const FBrainOutput& Output = Eater.Step(Hungry, Random);
		if (Output.bNewDecision)
		{
			++Made;
			bJustAte = Output.Action == EAction::Eat;
		}
	}
	SIM_CHECK(Eater.GetLink(Di(EDrive::Hunger), SimBrain::AnyKind, EAction::Eat) > 0.3);
}

SIM_TEST(Brain_SleepMakesLessonsLast)
{
	FBrainInputs Lesson;
	Lesson.Nearness[K(EObjectKind::Fruit)] = 0.8;
	Lesson.Drives[D(EDrive::Hunger)] = 0.8;

	FBrain KeptAwake;
	FBrain Slept;
	FSimRandom RandomA(7);
	FSimRandom RandomB(7);
	CountAction(KeptAwake, Lesson, RandomA, 1500, EAction::Eat, 0.5);
	CountAction(Slept, Lesson, RandomB, 1500, EAction::Eat, 0.5);

	const int Hunger = Di(EDrive::Hunger);
	const int Fruit = Ki(EObjectKind::Fruit);
	const double Learned = Slept.GetLink(Hunger, Fruit, EAction::Eat);
	SIM_CHECK(Learned > 0.5);

	// Three hours with nothing happening. One creature sleeps the first half hour.
	FBrainInputs Idle;
	FBrainInputs Asleep;
	Asleep.bSleeping = true;
	const int HalfHour = 1800 * 20;
	StepMany(KeptAwake, Idle, RandomA, 6 * HalfHour);
	StepMany(Slept, Asleep, RandomB, HalfHour);
	StepMany(Slept, Idle, RandomB, 5 * HalfHour);

	const double AwakeLink = KeptAwake.GetLink(Hunger, Fruit, EAction::Eat);
	const double SleptLink = Slept.GetLink(Hunger, Fruit, EAction::Eat);
	SIM_CHECK(AwakeLink < Learned * 0.2);
	SIM_CHECK(SleptLink > Learned * 0.6);
}

SIM_TEST(Brain_SleepingDoesNotDecide)
{
	FBrain Brain;
	FSimRandom Random(8);
	FBrainInputs Inputs;
	Inputs.bSleeping = true;
	for (int Index = 0; Index < 100; ++Index)
	{
		const FBrainOutput& Output = Brain.Step(Inputs, Random);
		SIM_CHECK(Output.bNewDecision == false);
		SIM_CHECK(Output.Action == EAction::Sleep);
	}
	// It decides at once on waking.
	Inputs.bSleeping = false;
	SIM_CHECK(Brain.Step(Inputs, Random).bNewDecision);
}

SIM_TEST(Brain_HasLimitedRoom)
{
	FBrainGenes Genes;
	Genes.SituationCellCount = 4;
	FBrain Brain(Genes);

	FInstinct Instinct;
	Instinct.Drive = Di(EDrive::Hunger);
	Instinct.Kind = Ki(EObjectKind::Food);
	Instinct.Action = EAction::Eat;
	SIM_CHECK(Brain.AddInstinct(Instinct));

	// Many different situations, far more than there are cells.
	FSimRandom Random(10);
	for (int Round = 0; Round < 5; ++Round)
	{
		for (int Kind = 0; Kind < SimTypes::ObjectKindCount; ++Kind)
		{
			FBrainInputs Inputs;
			Inputs.Nearness[static_cast<std::size_t>(Kind)] = 0.9;
			Inputs.Drives[D(EDrive::Boredom)] = 0.8;
			StepMany(Brain, Inputs, Random, 30);
		}
	}
	SIM_CHECK(Brain.GetUsedCellCount() <= 4);

	// The cell that holds an instinct is never freed.
	SIM_CHECK(Brain.GetLink(Di(EDrive::Hunger), Ki(EObjectKind::Food), EAction::Eat) > 0.49);
}

SIM_TEST(Brain_PunishmentNeverTeachesLookingAway)
{
	// Hungry, with fruit in front of it, and punished every time it eats.
	// It learns not to eat. It does not learn to stop looking at fruit when hungry.
	FBrain Brain;
	SimBrain::AddStarterInstincts(Brain);
	FSimRandom Random(21);
	FBrainInputs Inputs;
	Inputs.Nearness[K(EObjectKind::Fruit)] = 0.8;
	Inputs.Drives[D(EDrive::Hunger)] = 0.8;

	const double Before = Brain.GetAttentionLink(EDrive::Hunger, EObjectKind::Fruit);
	const double EatBefore = Brain.GetLink(Di(EDrive::Hunger), Ki(EObjectKind::Fruit), EAction::Eat);
	SIM_CHECK(Before > 0.0);
	SIM_CHECK(EatBefore > 0.4);
	CountAction(Brain, Inputs, Random, 400, EAction::Eat, 0.0, 0.5);
	Inputs.Punishment = 0.0;
	SIM_CHECK(Brain.GetLink(Di(EDrive::Hunger), Ki(EObjectKind::Fruit), EAction::Eat) < EatBefore * 0.5);
	SIM_CHECK(CountAction(Brain, Inputs, Random, 200, EAction::Eat) < 40);
	const double After = Brain.GetAttentionLink(EDrive::Hunger, EObjectKind::Fruit);
	SIM_CHECK(After > 0.0);
	SIM_CHECK(After > Before * 0.9);   // Only the slow fading of any link.
}

SIM_TEST(Brain_ReliefTeachesOnlyItsOwnDrive)
{
	// Hungry and bored at once, with a toy in front of it. Pushing the toy
	// lowers boredom. That teaches "bored, toy: push", and teaches nothing
	// about what to do with a toy when hungry.
	FBrain Brain;
	FSimRandom Random(22);
	FBrainInputs Inputs;
	Inputs.Nearness[K(EObjectKind::Toy)] = 0.8;
	Inputs.Drives[D(EDrive::Hunger)] = 0.8;
	Inputs.Drives[D(EDrive::Boredom)] = 0.8;

	double Reward = 0.0;
	int Made = 0;
	while (Made < 800)
	{
		Reward *= FadePerStep;
		Inputs.Reward = Reward;
		const FBrainOutput& Output = Brain.Step(Inputs, Random);
		Inputs.DriveRelief[D(EDrive::Boredom)] = 0.0;
		if (!Output.bNewDecision)
		{
			continue;
		}
		++Made;
		if (Output.Action == EAction::Push)
		{
			// The reward that arrives next step is all relief from boredom.
			Reward = Reward + 0.2 > 1.0 ? 1.0 : Reward + 0.2;
			Inputs.DriveRelief[D(EDrive::Boredom)] = 0.2;
		}
	}
	SIM_CHECK(Brain.GetLink(Di(EDrive::Boredom), Ki(EObjectKind::Toy), EAction::Push) > 0.4);
	SIM_CHECK(Brain.GetLink(Di(EDrive::Hunger), Ki(EObjectKind::Toy), EAction::Push) == 0.0);
	SIM_CHECK(Brain.GetAttentionLink(EDrive::Boredom, EObjectKind::Toy) > 0.0);
	SIM_CHECK(Brain.GetAttentionLink(EDrive::Hunger, EObjectKind::Toy) == 0.0);
}

SIM_TEST(Brain_GettingOverAFrightTeachesOnlyAboutWhatFrightenedIt)
{
	// Afraid, with fruit in front of it. Running ends the fear. Unless the
	// fruit is what frightened it, that is no reason to run from fruit once
	// it is calm again.
	for (const bool bFruitFrightens : {false, true})
	{
		FBrain Brain;
		FSimRandom Random(24);
		FBrainInputs Inputs;
		Inputs.Nearness[K(EObjectKind::Fruit)] = 0.8;
		Inputs.Drives[D(EDrive::Fear)] = 0.8;
		Inputs.bFrightening[K(EObjectKind::Hazard)] = true;
		Inputs.bFrightening[K(EObjectKind::Fruit)] = bFruitFrightens;

		double Reward = 0.0;
		int Made = 0;
		while (Made < 800)
		{
			Reward *= FadePerStep;
			Inputs.Reward = Reward;
			const FBrainOutput& Output = Brain.Step(Inputs, Random);
			Inputs.DriveRelief[D(EDrive::Fear)] = 0.0;
			if (!Output.bNewDecision)
			{
				continue;
			}
			++Made;
			if (Output.Action == EAction::Run)
			{
				Reward = Reward + 0.2 > 1.0 ? 1.0 : Reward + 0.2;
				Inputs.DriveRelief[D(EDrive::Fear)] = 0.2;
			}
		}
		// Either way it learns to run when it is afraid.
		SIM_CHECK(Brain.GetLink(Di(EDrive::Fear), Ki(EObjectKind::Fruit), EAction::Run) > 0.4);
		const double Calm = Brain.GetLink(SimBrain::NoDrive, Ki(EObjectKind::Fruit), EAction::Run);
		SIM_CHECK(bFruitFrightens ? Calm > 0.4 : Calm == 0.0);
	}
}

SIM_TEST(Brain_ARandomTryIsKeptUpForAMoment)
{
	// With nothing pulling it any way, its random tries come in runs: the same
	// action for about a second and a half, long enough to come to something.
	FBrainGenes Genes;
	Genes.ExploreBase = 0.1;
	Genes.ScoreNoise = 0.0;
	FBrain Brain(Genes);
	FSimRandom Random(23);
	FBrainInputs Inputs;
	Inputs.Nearness[K(EObjectKind::Toy)] = 0.8;

	int Decisions = 0;
	int Explored = 0;
	int Runs = 0;
	bool bWasExploring = false;
	while (Decisions < 8000)
	{
		const FBrainOutput& Output = Brain.Step(Inputs, Random);
		if (!Output.bNewDecision)
		{
			continue;
		}
		++Decisions;
		if (Output.bExplored)
		{
			++Explored;
			if (!bWasExploring)
			{
				++Runs;
			}
		}
		bWasExploring = Output.bExplored;
	}
	// About a tenth of its time goes on random tries, as the gene says.
	SIM_CHECK(Explored > 600 && Explored < 1000);
	// And each try lasts several decisions.
	SIM_CHECK(Runs > 0 && Explored / Runs >= 3);
}
