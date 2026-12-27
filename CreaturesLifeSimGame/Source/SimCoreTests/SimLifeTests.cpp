// A creature's life from hatching to old age (scope doc, Step 8: Life).

#include "SimTest.h"
#include "SimGenome.h"
#include "TestLife.h"

#include <cmath>
#include <cstddef>

namespace
{
	using namespace TestLife;

	const FCreatureSenses Nothing;

	double LinkToMate(const FCreature& Creature)
	{
		return Creature.GetBrain().GetLink(
			static_cast<int>(EDrive::UrgeToMate), static_cast<int>(EObjectKind::Creature), EAction::Come);
	}

	void SetAge(FCreature& Creature, double Age)
	{
		Creature.GetChemistry().Set(EChemical::Age, Age);
		Creature.Step(Nothing);
	}

	// All of a genome's genes for one number, at one place in its range (0 lowest, 1 highest).
	void SetNumber(FGenome& Genome, ENumberGene Which, double Share)
	{
		const FNumberGeneInfo& Info = SimGenome::InfoOf(Which);
		for (int Index = 0; Index < Genome.Count; ++Index)
		{
			FGene& Gene = Genome.Genes[static_cast<std::size_t>(Index)];
			if (Gene.Type == EGeneType::Number && Gene.Id == static_cast<std::uint16_t>(Which))
			{
				Gene.Value = Info.Min + Share * (Info.Max - Info.Min);
			}
		}
	}

	// Lives in the test world from just before old age until it dies.
	// Returns its age in hours of play at death, or 0 if it outlived the test.
	double HoursAtDeath(const FGenome& Genome, std::uint64_t Seed)
	{
		FLifeSetup Setup;
		Setup.bFromGenome = true;
		Setup.Genome = Genome;
		const double Lifespan = SimGenome::ReadNumber(Genome, ENumberGene::LifespanHours, ESex::Female, ELifeStage::Old);
		Setup.StartAge = SimGenome::ReadNumber(Genome, ENumberGene::OldAtAge, ESex::Female, ELifeStage::Adult) - 0.01;
		const FLifeResult Life = LiveBesideFruit(Setup, 40 * StepsPerHour, Seed);
		// It was fed to the end: old age is what ended it.
		SIM_CHECK(Life.LowestEnergy > 0.3);
		if (!Life.bDead)
		{
			return 0.0;
		}
		return Setup.StartAge * Lifespan + static_cast<double>(Life.StepsLived) / StepsPerHour;
	}
}

SIM_TEST(Life_AHatchlingIsABaby)
{
	const FGenome Genome = SimGenome::MakeStarter(0);
	FCreature Creature(Genome, ESex::Male, 1, 1);
	SIM_CHECK(Creature.HasGenome());
	SIM_CHECK(SimGenome::AreSame(Creature.GetGenome(), Genome));
	SIM_CHECK(Creature.GetSex() == ESex::Male);
	SIM_CHECK(Creature.GetStage() == ELifeStage::Baby);
	SIM_CHECK(Creature.GetMaturity() == 0.0);
	SIM_CHECK(Creature.GetOldAge() == 0.0);
	SIM_CHECK(Creature.IsBreedingAge() == false);
	SIM_CHECK(Creature.GetChemistry().Get(EChemical::Age) == 0.0);
	SIM_CHECK(Creature.GetChemistry().Get(EChemical::Health) == 1.0);

	// It has a baby's body, and the nine instincts.
	SIM_CHECK(Creature.GetGenes().Body.Size == 0.45);
	SIM_CHECK(Creature.GetBrain().GetGenes().LearnRate == 0.8);
	SIM_CHECK(Creature.GetBrain().GetLink(static_cast<int>(EDrive::Hunger), static_cast<int>(EObjectKind::Fruit), EAction::Eat) == 0.5);
	SIM_CHECK(LinkToMate(Creature) == 0.0);

	// A creature made without a genome is a grown one that never changes.
	FCreature Plain(FCreatureGenes(), 1, 1);
	SIM_CHECK(Plain.HasGenome() == false);
	SIM_CHECK(Plain.GetGenome().Count == 0);
	SIM_CHECK(Plain.GetStage() == ELifeStage::Adult);
	Plain.GetChemistry().Set(EChemical::Age, 0.99);
	Plain.Step(Nothing);
	SIM_CHECK(Plain.GetStage() == ELifeStage::Adult);
	SIM_CHECK(Plain.GetOldAge() == 0.0);
}

SIM_TEST(Life_GrowsThroughItsStagesByAge)
{
	const FGenome Genome = SimGenome::MakeStarter(0);
	FCreature Creature(Genome, ESex::Female, 2, 1);
	const FLifeStageGenes Stages;

	// Each stage starts when the age chemical reaches the point in the genome.
	SetAge(Creature, Stages.ChildAtAge - 0.001);
	SIM_CHECK(Creature.GetStage() == ELifeStage::Baby);
	SetAge(Creature, Stages.ChildAtAge + 0.001);
	SIM_CHECK(Creature.GetStage() == ELifeStage::Child);
	SIM_CHECK(Creature.GetGenes().Body.Size == 0.75);
	SIM_CHECK(Creature.GetGenes().Body.WalkSpeed == FBodyGenes().WalkSpeed);
	SIM_CHECK(Creature.GetBrain().GetGenes().LearnRate == 0.65);
	SIM_CHECK(Creature.IsBreedingAge() == false);
	SIM_CHECK(LinkToMate(Creature) == 0.0);

	// Maturity rises evenly from hatching to adulthood.
	SetAge(Creature, Stages.AdultAtAge * 0.5);
	SIM_CHECK(std::fabs(Creature.GetMaturity() - 0.5) < 1e-4);

	SetAge(Creature, Stages.AdultAtAge + 0.001);
	SIM_CHECK(Creature.GetStage() == ELifeStage::Adult);
	SIM_CHECK(Creature.GetMaturity() == 1.0);
	SIM_CHECK(Creature.IsBreedingAge());
	SIM_CHECK(Creature.GetGenes().Body.Size == 1.0);
	SIM_CHECK(Creature.GetBrain().GetGenes().LearnRate == FBrainGenes().LearnRate);
	// The instinct to come to another creature when it feels the urge to mate has switched on.
	SIM_CHECK(LinkToMate(Creature) == 0.5);

	SetAge(Creature, Stages.OldAtAge + 0.001);
	SIM_CHECK(Creature.GetStage() == ELifeStage::Old);
	SIM_CHECK(Creature.IsBreedingAge() == false);
	SIM_CHECK(Creature.GetGenes().Body.WalkSpeed < FBodyGenes().WalkSpeed);
	SIM_CHECK(Creature.GetChemistry().GetGenes().HealPerSecond < FChemistryGenes().HealPerSecond);
	SIM_CHECK(Creature.GetOldAge() > 0.0 && Creature.GetOldAge() < 0.01);
	// The instinct was wired in once, not again.
	SIM_CHECK(std::fabs(LinkToMate(Creature) - 0.5) < 1e-6);

	// Old age runs from 0 when it starts to 1 at the end of a full life.
	SetAge(Creature, (Stages.OldAtAge + 1.0) * 0.5);
	SIM_CHECK(std::fabs(Creature.GetOldAge() - 0.5) < 1e-4);
	SetAge(Creature, 1.0);
	SIM_CHECK(Creature.GetOldAge() == 1.0);
}

SIM_TEST(Life_AStagePassedOverStillSwitchesItsGenesOn)
{
	// Straight from baby to old: the adult instinct is still wired in.
	FCreature Creature(SimGenome::MakeStarter(0), ESex::Female, 3, 1);
	SetAge(Creature, 0.9);
	SIM_CHECK(Creature.GetStage() == ELifeStage::Old);
	SIM_CHECK(LinkToMate(Creature) == 0.5);
}

SIM_TEST(Life_GrowingUpKeepsWhatItLearned)
{
	// A baby with no instincts at all learns to eat. Then it grows up.
	FGenome Genome;
	FCreature Creature(Genome, ESex::Female, 4, 1);
	Creature.GetChemistry().Set(EChemical::Energy, 0.3);
	Creature.GetChemistry().Set(EChemical::StoredFood, 0.1);
	FCreatureSenses Senses;
	const std::size_t Fruit = static_cast<std::size_t>(EObjectKind::Fruit);
	for (int Index = 0; Index < StepsPerHour; ++Index)
	{
		Senses.Nearness[Fruit] = (Index % 100 < 20 && !Creature.IsSleeping()) ? 0.9 : 0.0;
		Creature.GetChemistry().Set(EChemical::Boredom, 0.0);
		Creature.Step(Senses);
		if (Senses.Nearness[Fruit] > 0.0 && Creature.DecidedThisStep() && Creature.GetAction() == EAction::Eat
			&& Creature.GetFocusKind() == static_cast<int>(EObjectKind::Fruit))
		{
			Creature.GetChemistry().Add(EChemical::StoredFood, BiteSize);
		}
	}
	const auto Link = [&Creature](int Drive)
	{
		return Creature.GetBrain().GetLink(Drive, static_cast<int>(EObjectKind::Fruit), EAction::Eat);
	};
	const double LearnedHungry = Link(static_cast<int>(EDrive::Hunger));
	const double LearnedAnyway = Link(SimBrain::NoDrive);
	SIM_CHECK(LearnedHungry + LearnedAnyway > 0.01);
	const int CellsUsed = Creature.GetBrain().GetUsedCellCount();

	SetAge(Creature, 0.5);
	SIM_CHECK(Creature.GetStage() == ELifeStage::Adult);
	// One step later its links are what they were, less one step of fading.
	SIM_CHECK(std::fabs(Link(static_cast<int>(EDrive::Hunger)) - LearnedHungry) < 1e-3);
	SIM_CHECK(std::fabs(Link(SimBrain::NoDrive) - LearnedAnyway) < 1e-3);
	SIM_CHECK(Creature.GetBrain().GetUsedCellCount() >= CellsUsed);
}

SIM_TEST(Life_BrainSizeIsFixedAtBirth)
{
	FGenome Genome;
	Genome.Add(SimGenome::MakeNumberGene(ENumberGene::SituationCellCount, 130.0));
	Genome.Add(SimGenome::MakeNumberGene(ENumberGene::SituationCellCount, 190.0, ELifeStage::Adult));
	Genome.Add(SimGenome::MakeNumberGene(ENumberGene::LearnRate, 0.4, ELifeStage::Adult));
	FCreature Creature(Genome, ESex::Female, 5, 1);
	SIM_CHECK(Creature.GetBrain().GetGenes().SituationCellCount == 130);
	SetAge(Creature, 0.5);
	SIM_CHECK(Creature.GetBrain().GetGenes().SituationCellCount == 130);
	SIM_CHECK(Creature.GetBrain().GetGenes().LearnRate == 0.4);
}

SIM_TEST(Life_OnlyAdultsFeelTheUrgeToMate)
{
	const FGenome Genome = SimGenome::MakeStarter(0);
	const FLifeStageGenes Stages;

	const auto UrgeAfterAnHourAt = [&Genome](double Age, double StartUrge)
	{
		FLifeSetup Setup;
		Setup.bFromGenome = true;
		Setup.Genome = Genome;
		Setup.StartAge = Age;
		FCreature Creature(Setup.Genome, ESex::Female, 6, 1);
		Creature.GetChemistry().Set(EChemical::Age, Age);
		Creature.GetChemistry().Set(EChemical::UrgeToMate, StartUrge);
		for (int Index = 0; Index < StepsPerHour; ++Index)
		{
			// Kept well fed and rested, so only its age decides.
			Creature.GetChemistry().Set(EChemical::Energy, 0.9);
			Creature.GetChemistry().Set(EChemical::Tiredness, 0.0);
			Creature.Step(Nothing);
		}
		return Creature.GetChemistry().GetDrive(EDrive::UrgeToMate);
	};

	SIM_CHECK(UrgeAfterAnHourAt(0.0, 0.0) == 0.0);                          // Baby
	SIM_CHECK(UrgeAfterAnHourAt(Stages.ChildAtAge + 0.01, 0.0) == 0.0);     // Child
	SIM_CHECK(UrgeAfterAnHourAt(Stages.AdultAtAge + 0.01, 0.0) > 0.9);      // Adult
	SIM_CHECK(UrgeAfterAnHourAt(Stages.OldAtAge + 0.01, 1.0) == 0.0);       // Old: what it had fades away
}

SIM_TEST(Life_AWellFedCreatureDiesOfOldAgeAtAboutEightyHours)
{
	// Nothing ends a long life but old age wearing its health away.
	const double Hours = HoursAtDeath(SimGenome::MakeStarter(0), 7);
	SIM_CHECK(Hours > 77.0);
	SIM_CHECK(Hours < 83.0);
}

SIM_TEST(Life_NoCreatureIsBornShortLived)
{
	// The shortest life the gene ranges allow: the shortest lifespan, the
	// earliest old age, the fastest ageing and the slowest healing.
	FGenome Short = SimGenome::MakeStarter(0);
	SetNumber(Short, ENumberGene::LifespanHours, 0.0);
	SetNumber(Short, ENumberGene::OldAtAge, 0.0);
	SetNumber(Short, ENumberGene::AgeingHealthPerSecond, 1.0);
	SetNumber(Short, ENumberGene::HealPerSecond, 0.0);
	const double ShortHours = HoursAtDeath(Short, 8);
	SIM_CHECK(ShortHours > 70.0);

	// And the longest: the other end of each.
	FGenome Long = SimGenome::MakeStarter(0);
	SetNumber(Long, ENumberGene::LifespanHours, 1.0);
	SetNumber(Long, ENumberGene::OldAtAge, 1.0);
	SetNumber(Long, ENumberGene::AgeingHealthPerSecond, 0.0);
	SetNumber(Long, ENumberGene::HealPerSecond, 1.0);
	const double LongHours = HoursAtDeath(Long, 9);
	SIM_CHECK(LongHours > ShortHours);
	SIM_CHECK(LongHours < 92.0);
}

SIM_TEST(Life_SameSeedSameLife)
{
	FLifeSetup Setup;
	Setup.bFromGenome = true;
	Setup.Genome = SimGenome::MakeStarter(1);
	const FLifeResult A = LiveBesideFruit(Setup, 2 * StepsPerHour, 10);
	const FLifeResult B = LiveBesideFruit(Setup, 2 * StepsPerHour, 10);
	SIM_CHECK(A.Bites == B.Bites);
	SIM_CHECK(A.Energy == B.Energy);
	SIM_CHECK(A.EatLink == B.EatLink);
	SIM_CHECK(A.Age == B.Age);
	SIM_CHECK(A.Stage == ELifeStage::Baby);
	SIM_CHECK(A.bDead == false);
}
