#include "SimTest.h"
#include "SimGenome.h"
#include "TestLife.h"

#include <cmath>
#include <cstddef>
#include <cstring>

namespace
{
	using namespace TestLife;

	ENumberGene Number(int Index)
	{
		return static_cast<ENumberGene>(Index);
	}

	std::size_t At(int Index)
	{
		return static_cast<std::size_t>(Index);
	}

	// The width of the range a gene's value must stay inside.
	double RangeOf(const FGene& Gene)
	{
		if (Gene.Type == EGeneType::Number)
		{
			const FNumberGeneInfo& Info = SimGenome::InfoOf(Number(Gene.Id));
			return Info.Max - Info.Min;
		}
		return SimGenome::MaxInstinctStrength - SimGenome::MinInstinctStrength;
	}

	bool InRange(const FGene& Gene)
	{
		if (Gene.Type == EGeneType::Number)
		{
			const FNumberGeneInfo& Info = SimGenome::InfoOf(Number(Gene.Id));
			return Gene.Value >= Info.Min && Gene.Value <= Info.Max;
		}
		return Gene.Value >= SimGenome::MinInstinctStrength && Gene.Value <= SimGenome::MaxInstinctStrength;
	}

	// A genome with every number gene at one place in its range: 0 is the
	// lowest allowed value, 1 the highest. Instincts stay as they are.
	FGenome AllAt(double Share)
	{
		FGenome Genome = SimGenome::MakeStarter(0);
		for (int Index = 0; Index < Genome.Count; ++Index)
		{
			FGene& Gene = Genome.Genes[At(Index)];
			if (Gene.Type == EGeneType::Number)
			{
				const FNumberGeneInfo& Info = SimGenome::InfoOf(Number(Gene.Id));
				Gene.Value = Info.Min + Share * (Info.Max - Info.Min);
			}
		}
		return Genome;
	}

	// A genome with every gene somewhere at random in its range.
	FGenome RandomGenome(FSimRandom& Random)
	{
		FGenome Genome = SimGenome::MakeStarter(0);
		for (int Index = 0; Index < Genome.Count; ++Index)
		{
			FGene& Gene = Genome.Genes[At(Index)];
			const double Share = Random.NextUnit();
			if (Gene.Type == EGeneType::Number)
			{
				const FNumberGeneInfo& Info = SimGenome::InfoOf(Number(Gene.Id));
				Gene.Value = Info.Min + Share * (Info.Max - Info.Min);
			}
			else
			{
				Gene.Value = SimGenome::MinInstinctStrength + Share * (SimGenome::MaxInstinctStrength - SimGenome::MinInstinctStrength);
			}
		}
		return Genome;
	}

	void SetNumber(FGenome& Genome, ENumberGene Which, double Share)
	{
		const FNumberGeneInfo& Info = SimGenome::InfoOf(Which);
		for (int Index = 0; Index < Genome.Count; ++Index)
		{
			FGene& Gene = Genome.Genes[At(Index)];
			if (Gene.Type == EGeneType::Number && Gene.Id == static_cast<std::uint16_t>(Which))
			{
				Gene.Value = Info.Min + Share * (Info.Max - Info.Min);
			}
		}
	}

	// The hardest body to keep fed that the ranges allow: it burns the most,
	// digests the slowest, learns the slowest and feels the least relief.
	FGenome HardLife()
	{
		FGenome Genome = SimGenome::MakeStarter(0);
		SetNumber(Genome, ENumberGene::BasalEnergyPerSecond, 1.0);
		SetNumber(Genome, ENumberGene::MovingEnergyPerSecond, 1.0);
		SetNumber(Genome, ENumberGene::DigestPerSecond, 0.0);
		SetNumber(Genome, ENumberGene::LearnRate, 0.0);
		SetNumber(Genome, ENumberGene::RewardPerDriveFall, 0.0);
		SetNumber(Genome, ENumberGene::PunishmentPerFoodWhenFull, 1.0);
		SetNumber(Genome, ENumberGene::HungerReserveForNone, 0.0);
		SetNumber(Genome, ENumberGene::HungerRisePerSecond, 0.0);
		SetNumber(Genome, ENumberGene::ExploreBase, 1.0);
		SetNumber(Genome, ENumberGene::ExploreWhenBored, 1.0);
		SetNumber(Genome, ENumberGene::ScoreNoise, 1.0);
		SetNumber(Genome, ENumberGene::TirednessAwakePerSecond, 1.0);
		SetNumber(Genome, ENumberGene::TirednessSleepPerSecond, 0.0);
		SetNumber(Genome, ENumberGene::StarveHealthPerSecond, 1.0);
		SetNumber(Genome, ENumberGene::DecisionIntervalSteps, 1.0);
		return Genome;
	}

	FLifeResult LiveAs(const FGenome& Genome, ELifeStage Stage, int Hours, std::uint64_t Seed)
	{
		FLifeSetup Setup;
		Setup.Genes = SimGenome::Express(Genome, ESex::Female, Stage);
		Setup.Maturity = Stage == ELifeStage::Baby ? 0.0 : (Stage == ELifeStage::Child ? 0.5 : 1.0);
		return LiveBesideFruit(Setup, Hours * StepsPerHour, Seed);
	}
}

SIM_TEST(Genome_EveryNumberHasASoundRange)
{
	SIM_CHECK(SimGenome::NumberGeneCount > 50);
	for (int Index = 0; Index < SimGenome::NumberGeneCount; ++Index)
	{
		const FNumberGeneInfo& Info = SimGenome::InfoOf(Number(Index));
		SIM_CHECK(std::strlen(Info.Name) > 0);
		SIM_CHECK(Info.Min < Info.Max);
		// The starting value of every number is inside its own range.
		SIM_CHECK(Info.Default >= Info.Min);
		SIM_CHECK(Info.Default <= Info.Max);
	}
	// A number that does not exist has a blank info.
	SIM_CHECK(std::strlen(SimGenome::InfoOf(ENumberGene::Count).Name) == 0);
}

SIM_TEST(Genome_StandardAdultHasTheDefaultNumbers)
{
	// The first starter, grown up, is exactly the creature the other tests use.
	const FGenome Genome = SimGenome::MakeStarter(0);
	const FCreatureGenes Built = SimGenome::Express(Genome, ESex::Female, ELifeStage::Adult);
	const FCreatureGenes Defaults;
	for (int Index = 0; Index < SimGenome::NumberGeneCount; ++Index)
	{
		SIM_CHECK(SimGenome::NumberOf(Built, Number(Index)) == SimGenome::NumberOf(Defaults, Number(Index)));
		SIM_CHECK(SimGenome::ReadNumber(Genome, Number(Index), ESex::Male, ELifeStage::Adult) == SimGenome::InfoOf(Number(Index)).Default);
	}
	SIM_CHECK(Built.Brain.SituationCellCount == Defaults.Brain.SituationCellCount);
	SIM_CHECK(Built.Chemistry.LifespanHours == 80.0);
}

SIM_TEST(Genome_HatchlingHasTheNineInstincts)
{
	// A creature built from the genome knows what SimBrain::AddStarterInstincts teaches.
	FBrain ByHand;
	SimBrain::AddStarterInstincts(ByHand);

	const FCreatureGenes Built = SimGenome::Express(SimGenome::MakeStarter(0), ESex::Male, ELifeStage::Baby);
	SIM_CHECK(Built.Instincts.InstinctCount == 9);
	SIM_CHECK(Built.Instincts.AttentionPullCount == 2);
	const FCreature Creature(Built, 1, 1);

	for (int Drive = SimBrain::NoDrive; Drive < SimTypes::DriveCount; ++Drive)
	{
		for (int Kind = SimBrain::AnyKind; Kind < SimTypes::ObjectKindCount; ++Kind)
		{
			for (int Action = 0; Action < SimTypes::ActionCount; ++Action)
			{
				SIM_CHECK(Creature.GetBrain().GetLink(Drive, Kind, static_cast<EAction>(Action))
					== ByHand.GetLink(Drive, Kind, static_cast<EAction>(Action)));
			}
		}
	}
	for (int Drive = 0; Drive < SimTypes::DriveCount; ++Drive)
	{
		for (int Kind = 0; Kind < SimTypes::ObjectKindCount; ++Kind)
		{
			SIM_CHECK(Creature.GetBrain().GetAttentionLink(static_cast<EDrive>(Drive), static_cast<EObjectKind>(Kind))
				== ByHand.GetAttentionLink(static_cast<EDrive>(Drive), static_cast<EObjectKind>(Kind)));
		}
	}
}

SIM_TEST(Genome_StagesOfLifeSwitchGenesOn)
{
	const FGenome Genome = SimGenome::MakeStarter(0);
	const FCreatureGenes Baby = SimGenome::Express(Genome, ESex::Female, ELifeStage::Baby);
	const FCreatureGenes Child = SimGenome::Express(Genome, ESex::Female, ELifeStage::Child);
	const FCreatureGenes Adult = SimGenome::Express(Genome, ESex::Female, ELifeStage::Adult);
	const FCreatureGenes Old = SimGenome::Express(Genome, ESex::Female, ELifeStage::Old);

	// A baby is small and slow and learns fastest.
	SIM_CHECK(Baby.Body.Size < Child.Body.Size);
	SIM_CHECK(Child.Body.Size < Adult.Body.Size);
	SIM_CHECK(Baby.Body.WalkSpeed < Child.Body.WalkSpeed);
	SIM_CHECK(Child.Body.WalkSpeed == Adult.Body.WalkSpeed);
	SIM_CHECK(Baby.Brain.LearnRate > Child.Brain.LearnRate);
	SIM_CHECK(Child.Brain.LearnRate > Adult.Brain.LearnRate);

	// An old creature walks slower, tires sooner and heals more slowly. It keeps its size.
	SIM_CHECK(Old.Body.WalkSpeed < Adult.Body.WalkSpeed);
	SIM_CHECK(Old.Chemistry.TirednessAwakePerSecond > Adult.Chemistry.TirednessAwakePerSecond);
	SIM_CHECK(Old.Chemistry.HealPerSecond < Adult.Chemistry.HealPerSecond);
	SIM_CHECK(Old.Body.Size == Adult.Body.Size);

	// The instinct to come to another creature when it feels the urge to mate
	// switches on at adulthood and stays.
	SIM_CHECK(Baby.Instincts.InstinctCount == 9);
	SIM_CHECK(Child.Instincts.InstinctCount == 9);
	SIM_CHECK(Adult.Instincts.InstinctCount == 10);
	SIM_CHECK(Old.Instincts.InstinctCount == 10);

	const FInstinctSet AtAdult = SimGenome::InstinctsSwitchingOnAt(Genome, ESex::Female, ELifeStage::Adult);
	SIM_CHECK(AtAdult.InstinctCount == 1);
	SIM_CHECK(AtAdult.Instincts[0].Drive == static_cast<int>(EDrive::UrgeToMate));
	SIM_CHECK(AtAdult.Instincts[0].Kind == static_cast<int>(EObjectKind::Creature));
	SIM_CHECK(AtAdult.Instincts[0].Action == EAction::Come);
	SIM_CHECK(AtAdult.Instincts[0].bGood);
	SIM_CHECK(SimGenome::InstinctsSwitchingOnAt(Genome, ESex::Female, ELifeStage::Child).InstinctCount == 0);
	SIM_CHECK(SimGenome::InstinctsSwitchingOnAt(Genome, ESex::Female, ELifeStage::Baby).InstinctCount == 9);
}

SIM_TEST(Genome_AGeneCanBeForOneSex)
{
	FGenome Genome = SimGenome::MakeStarter(0);
	Genome.Add(SimGenome::MakeNumberGene(ENumberGene::EarSize, 1.3, ELifeStage::Baby, EGeneSex::FemaleOnly));
	Genome.Add(SimGenome::MakeNumberGene(ENumberGene::TailFluff, 1.4, ELifeStage::Adult, EGeneSex::MaleOnly));

	SIM_CHECK(SimGenome::Express(Genome, ESex::Female, ELifeStage::Baby).Looks.EarSize == 1.3);
	SIM_CHECK(SimGenome::Express(Genome, ESex::Male, ELifeStage::Baby).Looks.EarSize == 1.0);
	SIM_CHECK(SimGenome::Express(Genome, ESex::Male, ELifeStage::Adult).Looks.TailFluff == 1.4);
	SIM_CHECK(SimGenome::Express(Genome, ESex::Male, ELifeStage::Child).Looks.TailFluff == 1.0);
	SIM_CHECK(SimGenome::Express(Genome, ESex::Female, ELifeStage::Adult).Looks.TailFluff == 1.0);
}

SIM_TEST(Genome_NoGenomeCanBuildABrokenCreature)
{
	// Values far outside their ranges, a number that does not exist and a
	// lesson with no such action: the creature is still built inside the ranges.
	FGenome Genome;
	Genome.Add(SimGenome::MakeNumberGene(ENumberGene::LifespanHours, 0.001));
	Genome.Add(SimGenome::MakeNumberGene(ENumberGene::BasalEnergyPerSecond, 50.0));
	Genome.Add(SimGenome::MakeNumberGene(ENumberGene::SituationCellCount, 1e9));
	Genome.Add(SimGenome::MakeNumberGene(ENumberGene::LearnRate, std::nan("")));
	Genome.Add(SimGenome::MakeNumberGene(ENumberGene::Count, 5.0));
	FGene Odd = SimGenome::MakeInstinctGene(0, 0, EAction::Eat, true, 99.0);
	Odd.Action = static_cast<EAction>(200);
	Genome.Add(Odd);
	Genome.Add(SimGenome::MakeInstinctGene(999, -50, EAction::Rest, true, 99.0));

	const FCreatureGenes Built = SimGenome::Express(Genome, ESex::Female, ELifeStage::Adult);
	SIM_CHECK(Built.Chemistry.LifespanHours == SimGenome::InfoOf(ENumberGene::LifespanHours).Min);
	SIM_CHECK(Built.Chemistry.BasalEnergyPerSecond == SimGenome::InfoOf(ENumberGene::BasalEnergyPerSecond).Max);
	SIM_CHECK(Built.Brain.SituationCellCount == 200);
	SIM_CHECK(Built.Brain.LearnRate == SimGenome::InfoOf(ENumberGene::LearnRate).Min);
	// Numbers with no gene keep their defaults.
	SIM_CHECK(Built.Body.WalkSpeed == FBodyGenes().WalkSpeed);
	// The lesson with no such action is dropped. The other is kept, as "whatever
	// it feels, whatever it attends to", at the strongest an instinct may be.
	SIM_CHECK(Built.Instincts.InstinctCount == 1);
	SIM_CHECK(Built.Instincts.Instincts[0].Drive == SimBrain::NoDrive);
	SIM_CHECK(Built.Instincts.Instincts[0].Kind == SimBrain::AnyKind);
	SIM_CHECK(Built.Instincts.Instincts[0].Strength == SimGenome::MaxInstinctStrength);

	// Repair brings the stored values inside their ranges too.
	SIM_CHECK(SimGenome::Repair(Genome) == 6);
	SIM_CHECK(SimGenome::Repair(Genome) == 0);
	SIM_CHECK(Genome.Genes[0].Value == SimGenome::InfoOf(ENumberGene::LifespanHours).Min);

	// An empty genome builds the default creature, with no instincts.
	const FCreatureGenes Blank = SimGenome::Express(FGenome(), ESex::Male, ELifeStage::Baby);
	SIM_CHECK(Blank.Body.Size == FBodyGenes().Size);
	SIM_CHECK(Blank.Instincts.InstinctCount == 0);
}

SIM_TEST(Genome_ALaterGeneOverridesAnEarlierOne)
{
	FGenome Genome;
	Genome.Add(SimGenome::MakeNumberGene(ENumberGene::WalkSpeed, 1.0));
	Genome.Add(SimGenome::MakeNumberGene(ENumberGene::WalkSpeed, 1.4));
	SIM_CHECK(SimGenome::Express(Genome, ESex::Female, ELifeStage::Baby).Body.WalkSpeed == 1.4);
	SIM_CHECK(SimGenome::ReadNumber(Genome, ENumberGene::WalkSpeed, ESex::Female, ELifeStage::Baby) == 1.4);
}

SIM_TEST(Genome_HoldsNoMoreThanItsLimit)
{
	FGenome Genome;
	for (int Index = 0; Index < SimGenome::MaxGenes; ++Index)
	{
		SIM_CHECK(Genome.Add(SimGenome::MakeNumberGene(ENumberGene::Build, 0.5)));
	}
	SIM_CHECK(Genome.Add(SimGenome::MakeNumberGene(ENumberGene::Build, 0.5)) == false);
	SIM_CHECK(Genome.Count == SimGenome::MaxGenes);
}

SIM_TEST(Genome_StartersShareOneLayoutAndDiffer)
{
	SIM_CHECK(SimGenome::StarterCount() >= 3);
	const FGenome First = SimGenome::MakeStarter(0);
	SIM_CHECK(First.Count > SimGenome::NumberGeneCount);
	SIM_CHECK(SimGenome::AreSame(First, SimGenome::MakeStarter(0)));
	// A starter that does not exist is the first one.
	SIM_CHECK(SimGenome::AreSame(First, SimGenome::MakeStarter(-1)));
	SIM_CHECK(SimGenome::AreSame(First, SimGenome::MakeStarter(SimGenome::StarterCount())));

	for (int Starter = 0; Starter < SimGenome::StarterCount(); ++Starter)
	{
		FGenome Genome = SimGenome::MakeStarter(Starter);
		SIM_CHECK(std::strlen(SimGenome::StarterName(Starter)) > 0);
		// Every value is already inside its range.
		SIM_CHECK(SimGenome::Repair(Genome) == 0);
		// Same genes in the same order, so any two starters can breed.
		SIM_CHECK(Genome.Count == First.Count);
		for (int Index = 0; Index < Genome.Count && Index < First.Count; ++Index)
		{
			const FGene& A = Genome.Genes[At(Index)];
			const FGene& B = First.Genes[At(Index)];
			SIM_CHECK(A.Type == B.Type && A.Id == B.Id && A.SwitchOn == B.SwitchOn && A.Sex == B.Sex);
			SIM_CHECK(A.Drive == B.Drive && A.Kind == B.Kind && A.Action == B.Action && A.bGood == B.bGood);
		}
		for (int Other = 0; Other < Starter; ++Other)
		{
			SIM_CHECK(SimGenome::AreSame(Genome, SimGenome::MakeStarter(Other)) == false);
		}
	}
}

SIM_TEST(Genome_ChildWithoutMutationIsRunsFromBothParents)
{
	const FGenome Mother = AllAt(0.0);
	const FGenome Father = AllAt(1.0);
	FMutationRules Rules;
	Rules.MutateChance = 0.0;

	FSimRandom Random(31, 1);
	int FromMother = 0;
	int FromFather = 0;
	int Switches = 0;
	const int Children = 20;
	for (int ChildIndex = 0; ChildIndex < Children; ++ChildIndex)
	{
		const FGenome Child = SimGenome::MakeChild(Mother, Father, Random, Rules);
		SIM_CHECK(Child.Count == Mother.Count);
		int Last = -1;
		for (int Index = 0; Index < Child.Count; ++Index)
		{
			const FGene& Gene = Child.Genes[At(Index)];
			if (Gene.Type != EGeneType::Number)
			{
				continue; // The parents' instincts are the same here.
			}
			const bool bMothers = Gene.Value == Mother.Genes[At(Index)].Value;
			const bool bFathers = Gene.Value == Father.Genes[At(Index)].Value;
			SIM_CHECK(bMothers != bFathers);
			const int Now = bMothers ? 0 : 1;
			FromMother += bMothers ? 1 : 0;
			FromFather += bFathers ? 1 : 0;
			if (Last >= 0 && Now != Last)
			{
				++Switches;
			}
			Last = Now;
		}
	}
	// Both parents give about half, in runs and not gene by gene.
	const int Total = FromMother + FromFather;
	SIM_CHECK(FromMother > Total / 4);
	SIM_CHECK(FromFather > Total / 4);
	SIM_CHECK(Switches > Children);            // More than one run in a child.
	SIM_CHECK(Switches < Total / 5);           // Far fewer switches than genes.
}

SIM_TEST(Genome_MutationIsGentle)
{
	const FGenome Parent = SimGenome::MakeStarter(0);
	const FMutationRules Rules;
	FSimRandom Random(32, 1);

	int Changed = 0;
	int Genes = 0;
	const int Children = 200;
	for (int ChildIndex = 0; ChildIndex < Children; ++ChildIndex)
	{
		const FGenome Child = SimGenome::MakeChild(Parent, Parent, Random, Rules);
		SIM_CHECK(Child.Count == Parent.Count);
		for (int Index = 0; Index < Child.Count; ++Index)
		{
			const FGene& Was = Parent.Genes[At(Index)];
			const FGene& Is = Child.Genes[At(Index)];
			++Genes;
			// A mutation never changes what a gene is, only its value.
			SIM_CHECK(Is.Type == Was.Type && Is.Id == Was.Id && Is.SwitchOn == Was.SwitchOn);
			SIM_CHECK(Is.Drive == Was.Drive && Is.Kind == Was.Kind && Is.Action == Was.Action && Is.bGood == Was.bGood);
			SIM_CHECK(InRange(Is));
			if (Is.Value != Was.Value)
			{
				++Changed;
				// And it moves the value only a little.
				SIM_CHECK(std::fabs(Is.Value - Was.Value) <= Rules.MutateStepShare * RangeOf(Was) * 1.000001);
			}
		}
	}
	// About one gene in twenty changes: a child differs a little from its parents.
	SIM_CHECK(Changed > Genes / 40);
	SIM_CHECK(Changed < Genes / 10);
}

SIM_TEST(Genome_AGeneCanBeKeptFromMutating)
{
	FGenome Parent = SimGenome::MakeStarter(0);
	for (int Index = 0; Index < Parent.Count; ++Index)
	{
		Parent.Genes[At(Index)].Mutability = 0.0;
	}
	FMutationRules Rules;
	Rules.MutateChance = 1.0;
	FSimRandom Random(33, 1);
	SIM_CHECK(SimGenome::AreSame(Parent, SimGenome::MakeChild(Parent, Parent, Random, Rules)));
}

SIM_TEST(Genome_SameSeedSameChild)
{
	const FGenome Mother = SimGenome::MakeStarter(1);
	const FGenome Father = SimGenome::MakeStarter(2);
	FSimRandom A(34, 1);
	FSimRandom B(34, 1);
	FSimRandom C(35, 1);
	const FGenome ChildA = SimGenome::MakeChild(Mother, Father, A);
	const FGenome ChildB = SimGenome::MakeChild(Mother, Father, B);
	const FGenome ChildC = SimGenome::MakeChild(Mother, Father, C);
	SIM_CHECK(SimGenome::AreSame(ChildA, ChildB));
	SIM_CHECK(SimGenome::AreSame(ChildA, ChildC) == false);
	// The second child from the same stream is a different sibling.
	SIM_CHECK(SimGenome::AreSame(ChildA, SimGenome::MakeChild(Mother, Father, A)) == false);
}

SIM_TEST(Genome_ParentsOfDifferentLengthCanBreed)
{
	const FGenome Long = SimGenome::MakeStarter(0);
	FGenome Short;
	for (int Index = 0; Index < 10; ++Index)
	{
		Short.Add(Long.Genes[At(Index)]);
	}
	FSimRandom Random(36, 1);
	const FGenome Child = SimGenome::MakeChild(Short, Long, Random);
	SIM_CHECK(Child.Count == Long.Count);
	const FGenome Other = SimGenome::MakeChild(Long, Short, Random);
	SIM_CHECK(Other.Count == Long.Count);
}

SIM_TEST(Genome_ManyGenerationsStayInsideTheRanges)
{
	// Eight creatures breed at random for 300 generations, mutating ten times
	// as often as normal. Every value stays inside its allowed range.
	constexpr int Population = 8;
	std::array<FGenome, Population> Now;
	for (int Index = 0; Index < Population; ++Index)
	{
		Now[At(Index)] = SimGenome::MakeStarter(Index % SimGenome::StarterCount());
	}
	FMutationRules Rules;
	Rules.MutateChance = 0.5;
	FSimRandom Random(37, 1);

	for (int Generation = 0; Generation < 300; ++Generation)
	{
		std::array<FGenome, Population> Next;
		for (int Index = 0; Index < Population; ++Index)
		{
			const FGenome& Mother = Now[At(Random.NextInt(Population))];
			const FGenome& Father = Now[At(Random.NextInt(Population))];
			Next[At(Index)] = SimGenome::MakeChild(Mother, Father, Random, Rules);
		}
		Now = Next;
	}

	bool bSomeDrift = false;
	const FGenome First = SimGenome::MakeStarter(0);
	for (int Index = 0; Index < Population; ++Index)
	{
		FGenome& Genome = Now[At(Index)];
		SIM_CHECK(Genome.Count == First.Count);
		SIM_CHECK(SimGenome::Repair(Genome) == 0);
		bSomeDrift = bSomeDrift || !SimGenome::AreSame(Genome, First);
	}
	SIM_CHECK(bSomeDrift);
}

SIM_TEST(Genome_EveryStarterFeedsItselfAtEveryAge)
{
	for (int Starter = 0; Starter < SimGenome::StarterCount(); ++Starter)
	{
		const FGenome Genome = SimGenome::MakeStarter(Starter);
		for (int Stage = 0; Stage < static_cast<int>(ELifeStage::Count); ++Stage)
		{
			const FLifeResult Life = LiveAs(Genome, static_cast<ELifeStage>(Stage), 4, static_cast<std::uint64_t>(40 + Starter * 4 + Stage));
			SIM_CHECK(Life.bDead == false);
			SIM_CHECK(Life.Health > 0.9);
			SIM_CHECK(Life.LowestEnergy > 0.3);
			// Chance alone would give about 145 bites in four hours.
			SIM_CHECK(Life.Bites > 220);
		}
	}
}

SIM_TEST(Genome_NoMixOfGenesIsBornUnableToLive)
{
	// The scope doc: every hatchling is healthy, and none is born crippled.
	// So a creature must be able to feed itself wherever its genes sit in
	// their ranges: all at the bottom, all at the top, the hardest body the
	// ranges allow (as a baby and as an adult), and twenty genomes drawn at random.
	// A creature starts with enough in reserve for about forty minutes, so
	// four hours shows whether it can keep itself fed.
	const FLifeResult Low = LiveAs(AllAt(0.0), ELifeStage::Adult, 4, 60);
	SIM_CHECK(Low.bDead == false && Low.Health > 0.9 && Low.LowestEnergy > 0.3);
	const FLifeResult High = LiveAs(AllAt(1.0), ELifeStage::Adult, 4, 61);
	SIM_CHECK(High.bDead == false && High.Health > 0.9 && High.LowestEnergy > 0.3);
	const FLifeResult Hard = LiveAs(HardLife(), ELifeStage::Adult, 4, 62);
	SIM_CHECK(Hard.bDead == false && Hard.Health > 0.9 && Hard.LowestEnergy > 0.3);
	const FLifeResult HardBaby = LiveAs(HardLife(), ELifeStage::Baby, 4, 63);
	SIM_CHECK(HardBaby.bDead == false && HardBaby.Health > 0.9 && HardBaby.LowestEnergy > 0.3);

	FSimRandom Random(64, 1);
	for (int Index = 0; Index < 20; ++Index)
	{
		const FGenome Genome = RandomGenome(Random);
		const ELifeStage Stage = static_cast<ELifeStage>(Index % static_cast<int>(ELifeStage::Count));
		const FLifeResult Life = LiveAs(Genome, Stage, 4, static_cast<std::uint64_t>(70 + Index));
		SIM_CHECK(Life.bDead == false);
		SIM_CHECK(Life.Health > 0.9);
		SIM_CHECK(Life.LowestEnergy > 0.3);
	}
}
