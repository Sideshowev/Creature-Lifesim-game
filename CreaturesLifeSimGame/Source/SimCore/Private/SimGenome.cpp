#include "SimGenome.h"

#include <cmath>
#include <cstddef>

namespace
{
	std::size_t Idx(int Index)
	{
		return static_cast<std::size_t>(Index);
	}

	double Clamp(double Value, double Low, double High)
	{
		if (!(Value > Low))
		{
			return Low; // Also catches NaN.
		}
		return Value > High ? High : Value;
	}

	// Reads one number out of a creature's genes.
	double ReadField(const FCreatureGenes& Genes, ENumberGene Number)
	{
		switch (Number)
		{
#define SIM_READ(Name, Kind, Path, Min, Max) \
		case ENumberGene::Name: \
			return static_cast<double>(Genes.Path);
			SIM_NUMBER_GENES(SIM_READ, SIM_READ)
#undef SIM_READ
		case ENumberGene::Count:
			break;
		}
		return 0.0;
	}

	// Writes one number into a creature's genes.
	void WriteField(FCreatureGenes& Genes, ENumberGene Number, double Value)
	{
		switch (Number)
		{
#define SIM_WRITE(Name, Kind, Path, Min, Max) \
		case ENumberGene::Name: \
			Genes.Path = Value; \
			break;
#define SIM_WRITE_WHOLE(Name, Kind, Path, Min, Max) \
		case ENumberGene::Name: \
			Genes.Path = static_cast<int>(std::lround(Value)); \
			break;
			SIM_NUMBER_GENES(SIM_WRITE, SIM_WRITE_WHOLE)
#undef SIM_WRITE
#undef SIM_WRITE_WHOLE
		case ENumberGene::Count:
			break;
		}
	}

	struct FInfoTable
	{
		std::array<FNumberGeneInfo, SimGenome::NumberGeneCount> Infos{};
	};

	FInfoTable BuildInfoTable()
	{
		FInfoTable Table;
		const FCreatureGenes Defaults;
#define SIM_INFO(Name, KindName, Path, MinValue, MaxValue) \
		Table.Infos[Idx(static_cast<int>(ENumberGene::Name))] = \
			FNumberGeneInfo{#Name, EGeneKind::KindName, MinValue, MaxValue, static_cast<double>(Defaults.Path), false};
#define SIM_INFO_WHOLE(Name, KindName, Path, MinValue, MaxValue) \
		Table.Infos[Idx(static_cast<int>(ENumberGene::Name))] = \
			FNumberGeneInfo{#Name, EGeneKind::KindName, MinValue, MaxValue, static_cast<double>(Defaults.Path), true};
		SIM_NUMBER_GENES(SIM_INFO, SIM_INFO_WHOLE)
#undef SIM_INFO
#undef SIM_INFO_WHOLE
		return Table;
	}

	const FInfoTable& GetInfoTable()
	{
		static const FInfoTable Table = BuildInfoTable();
		return Table;
	}

	bool IsNumber(int Id)
	{
		return Id >= 0 && Id < SimGenome::NumberGeneCount;
	}

	// Does this gene do anything for a creature of this sex at this stage?
	bool Applies(const FGene& Gene, ESex Sex, ELifeStage Stage)
	{
		if (Gene.Sex == EGeneSex::FemaleOnly && Sex != ESex::Female)
		{
			return false;
		}
		if (Gene.Sex == EGeneSex::MaleOnly && Sex != ESex::Male)
		{
			return false;
		}
		return static_cast<int>(Stage) >= static_cast<int>(Gene.SwitchOn);
	}

	double InstinctStrength(const FGene& Gene)
	{
		return Clamp(Gene.Value, SimGenome::MinInstinctStrength, SimGenome::MaxInstinctStrength);
	}

	// Adds the lesson a gene carries, if it is a sound one.
	void AddLesson(const FGene& Gene, FInstinctSet& Out)
	{
		const int Action = static_cast<int>(Gene.Action);
		if (Gene.Type == EGeneType::Instinct)
		{
			if (Action < 0 || Action >= SimTypes::ActionCount)
			{
				return;
			}
			FInstinct Instinct;
			Instinct.Drive = (Gene.Drive >= 0 && Gene.Drive < SimTypes::DriveCount) ? Gene.Drive : SimBrain::NoDrive;
			Instinct.Kind = (Gene.Kind >= 0 && Gene.Kind < SimTypes::ObjectKindCount) ? Gene.Kind : SimBrain::AnyKind;
			Instinct.Action = Gene.Action;
			Instinct.bGood = Gene.bGood;
			Instinct.Strength = InstinctStrength(Gene);
			Out.Add(Instinct);
		}
		else if (Gene.Type == EGeneType::Attention)
		{
			if (Gene.Drive < 0 || Gene.Drive >= SimTypes::DriveCount || Gene.Kind < 0 || Gene.Kind >= SimTypes::ObjectKindCount)
			{
				return;
			}
			FAttentionInstinct Pull;
			Pull.Drive = static_cast<EDrive>(Gene.Drive);
			Pull.Kind = static_cast<EObjectKind>(Gene.Kind);
			Pull.Strength = InstinctStrength(Gene);
			Out.Add(Pull);
		}
	}

	// Brings one gene's value inside its allowed range. Returns true if it changed.
	bool RepairGene(FGene& Gene)
	{
		bool bChanged = false;
		double Low = SimGenome::MinInstinctStrength;
		double High = SimGenome::MaxInstinctStrength;
		if (Gene.Type == EGeneType::Number)
		{
			if (!IsNumber(Gene.Id))
			{
				return false; // Not a number this game knows. It is ignored when a creature is built.
			}
			const FNumberGeneInfo& Info = GetInfoTable().Infos[Idx(Gene.Id)];
			Low = Info.Min;
			High = Info.Max;
		}
		const double Value = Clamp(Gene.Value, Low, High);
		if (!(Value == Gene.Value))
		{
			Gene.Value = Value;
			bChanged = true;
		}
		const double Mutability = Clamp(Gene.Mutability, 0.0, 2.0);
		if (!(Mutability == Gene.Mutability))
		{
			Gene.Mutability = Mutability;
			bChanged = true;
		}
		return bChanged;
	}

	// Multiplies every gene for one number, at every stage, keeping each inside its range.
	void Scale(FGenome& Genome, ENumberGene Number, double Factor)
	{
		for (int Index = 0; Index < Genome.Count; ++Index)
		{
			FGene& Gene = Genome.Genes[Idx(Index)];
			if (Gene.Type == EGeneType::Number && Gene.Id == static_cast<std::uint16_t>(Number))
			{
				Gene.Value *= Factor;
				RepairGene(Gene);
			}
		}
	}

	// Sets every gene for one number, at every stage.
	void Set(FGenome& Genome, ENumberGene Number, double Value)
	{
		for (int Index = 0; Index < Genome.Count; ++Index)
		{
			FGene& Gene = Genome.Genes[Idx(Index)];
			if (Gene.Type == EGeneType::Number && Gene.Id == static_cast<std::uint16_t>(Number))
			{
				Gene.Value = Value;
				RepairGene(Gene);
			}
		}
	}

	// Sets the strength of the instinct for one action toward one kind of object.
	void SetInstinct(FGenome& Genome, EObjectKind Kind, EAction Action, double Strength)
	{
		for (int Index = 0; Index < Genome.Count; ++Index)
		{
			FGene& Gene = Genome.Genes[Idx(Index)];
			if (Gene.Type == EGeneType::Instinct && Gene.Kind == static_cast<std::int8_t>(Kind) && Gene.Action == Action)
			{
				Gene.Value = Strength;
				RepairGene(Gene);
			}
		}
	}

	// The genes every starter has, in the order every starter has them.
	FGenome MakeTemplate()
	{
		FGenome Genome;
		const FCreatureGenes Adult;

		// One gene for every number, from birth.
		for (int Number = 0; Number < SimGenome::NumberGeneCount; ++Number)
		{
			const ENumberGene Which = static_cast<ENumberGene>(Number);
			Genome.Add(SimGenome::MakeNumberGene(Which, SimGenome::InfoOf(Which).Default));
		}

		// A baby is small and slow, uses less energy, and learns fastest.
		Set(Genome, ENumberGene::Size, 0.45);
		Set(Genome, ENumberGene::WalkSpeed, 0.6);
		Set(Genome, ENumberGene::LearnRate, 0.8);
		Set(Genome, ENumberGene::BasalEnergyPerSecond, 0.85 * Adult.Chemistry.BasalEnergyPerSecond);

		// A child moves at full speed and still learns quickly.
		Genome.Add(SimGenome::MakeNumberGene(ENumberGene::Size, 0.75, ELifeStage::Child));
		Genome.Add(SimGenome::MakeNumberGene(ENumberGene::WalkSpeed, Adult.Body.WalkSpeed, ELifeStage::Child));
		Genome.Add(SimGenome::MakeNumberGene(ENumberGene::LearnRate, 0.65, ELifeStage::Child));
		Genome.Add(SimGenome::MakeNumberGene(ENumberGene::BasalEnergyPerSecond, Adult.Chemistry.BasalEnergyPerSecond, ELifeStage::Child));

		// An adult is full size, and its learning settles to its normal speed.
		Genome.Add(SimGenome::MakeNumberGene(ENumberGene::Size, Adult.Body.Size, ELifeStage::Adult));
		Genome.Add(SimGenome::MakeNumberGene(ENumberGene::LearnRate, Adult.Brain.LearnRate, ELifeStage::Adult));

		// An old creature walks slower, tires sooner and heals more slowly.
		Genome.Add(SimGenome::MakeNumberGene(ENumberGene::WalkSpeed, 0.7 * Adult.Body.WalkSpeed, ELifeStage::Old));
		Genome.Add(SimGenome::MakeNumberGene(ENumberGene::TirednessAwakePerSecond, 1.3 * Adult.Chemistry.TirednessAwakePerSecond, ELifeStage::Old));
		Genome.Add(SimGenome::MakeNumberGene(ENumberGene::TirednessMovingPerSecond, 1.3 * Adult.Chemistry.TirednessMovingPerSecond, ELifeStage::Old));
		Genome.Add(SimGenome::MakeNumberGene(ENumberGene::HealPerSecond, 0.5 * Adult.Chemistry.HealPerSecond, ELifeStage::Old));

		// The nine instincts of a hatchling.
		const auto D = [](EDrive Drive) { return static_cast<int>(Drive); };
		const auto K = [](EObjectKind Kind) { return static_cast<int>(Kind); };
		const double Strength = Adult.Brain.InstinctStrength;
		Genome.Add(SimGenome::MakeInstinctGene(D(EDrive::Hunger), K(EObjectKind::Food), EAction::Eat, true, Strength));
		Genome.Add(SimGenome::MakeInstinctGene(D(EDrive::Hunger), K(EObjectKind::Fruit), EAction::Eat, true, Strength));
		Genome.Add(SimGenome::MakeInstinctGene(D(EDrive::Tiredness), K(EObjectKind::Bed), EAction::Sleep, true, Strength));
		Genome.Add(SimGenome::MakeInstinctGene(D(EDrive::Tiredness), SimBrain::AnyKind, EAction::Rest, true, Strength));
		Genome.Add(SimGenome::MakeInstinctGene(D(EDrive::Boredom), K(EObjectKind::Toy), EAction::Push, true, Strength));
		Genome.Add(SimGenome::MakeInstinctGene(D(EDrive::Fear), SimBrain::AnyKind, EAction::Run, true, Strength));
		Genome.Add(SimGenome::MakeInstinctGene(D(EDrive::Pain), K(EObjectKind::Hazard), EAction::Run, true, Strength));
		Genome.Add(SimGenome::MakeInstinctGene(SimBrain::NoDrive, K(EObjectKind::Hazard), EAction::Come, false, Strength));
		Genome.Add(SimGenome::MakeInstinctGene(SimBrain::NoDrive, K(EObjectKind::Hand), EAction::Come, true, Strength));

		// A hungry hatchling's attention is pulled toward food and fruit.
		Genome.Add(SimGenome::MakeAttentionGene(EDrive::Hunger, EObjectKind::Food, Strength));
		Genome.Add(SimGenome::MakeAttentionGene(EDrive::Hunger, EObjectKind::Fruit, Strength));

		// One more instinct switches on at adulthood (scope doc, Step 8):
		// when it feels the urge to mate, coming to another creature is good.
		Genome.Add(SimGenome::MakeInstinctGene(D(EDrive::UrgeToMate), K(EObjectKind::Creature), EAction::Come, true, Strength, ELifeStage::Adult));

		return Genome;
	}

	constexpr int StarterTotal = 5;
	const char* const StarterNames[StarterTotal] = {"Steady", "Curious", "Hearty", "Gentle", "Lively"};
}

bool FGenome::Add(const FGene& Gene)
{
	if (Count >= SimGenome::MaxGenes)
	{
		return false;
	}
	Genes[Idx(Count)] = Gene;
	++Count;
	return true;
}

const FNumberGeneInfo& SimGenome::InfoOf(ENumberGene Number)
{
	static const FNumberGeneInfo Blank;
	const int Id = static_cast<int>(Number);
	return IsNumber(Id) ? GetInfoTable().Infos[Idx(Id)] : Blank;
}

FGene SimGenome::MakeNumberGene(ENumberGene Number, double Value, ELifeStage SwitchOn, EGeneSex Sex)
{
	FGene Gene;
	Gene.Type = EGeneType::Number;
	Gene.Id = static_cast<std::uint16_t>(Number);
	Gene.Value = Value;
	Gene.SwitchOn = SwitchOn;
	Gene.Sex = Sex;
	return Gene;
}

FGene SimGenome::MakeInstinctGene(int Drive, int Kind, EAction Action, bool bGood, double Strength, ELifeStage SwitchOn)
{
	FGene Gene;
	Gene.Type = EGeneType::Instinct;
	Gene.Drive = static_cast<std::int8_t>((Drive >= 0 && Drive < SimTypes::DriveCount) ? Drive : SimBrain::NoDrive);
	Gene.Kind = static_cast<std::int8_t>((Kind >= 0 && Kind < SimTypes::ObjectKindCount) ? Kind : SimBrain::AnyKind);
	Gene.Action = Action;
	Gene.bGood = bGood;
	Gene.Value = Strength;
	Gene.SwitchOn = SwitchOn;
	return Gene;
}

FGene SimGenome::MakeAttentionGene(EDrive Drive, EObjectKind Kind, double Strength, ELifeStage SwitchOn)
{
	FGene Gene;
	Gene.Type = EGeneType::Attention;
	Gene.Drive = static_cast<std::int8_t>(Drive);
	Gene.Kind = static_cast<std::int8_t>(Kind);
	Gene.Value = Strength;
	Gene.SwitchOn = SwitchOn;
	return Gene;
}

int SimGenome::StarterCount()
{
	return StarterTotal;
}

const char* SimGenome::StarterName(int Starter)
{
	return (Starter >= 0 && Starter < StarterTotal) ? StarterNames[Starter] : StarterNames[0];
}

FGenome SimGenome::MakeStarter(int Starter)
{
	FGenome Genome = MakeTemplate();

	switch (Starter)
	{
	case 1:
		// Curious: bores sooner, tries more, sees further and learns a little faster.
		// Cream with russet dapples and long antennae.
		Scale(Genome, ENumberGene::BoredomPerSecond, 1.3);
		Scale(Genome, ENumberGene::ExploreBase, 1.3);
		Scale(Genome, ENumberGene::ExploreWhenBored, 1.3);
		Scale(Genome, ENumberGene::LearnRate, 1.1);
		Scale(Genome, ENumberGene::SightRange, 1.15);
		Scale(Genome, ENumberGene::AttentionHoldSeconds, 0.85);
		Set(Genome, ENumberGene::CoatHue, 0.09);
		Set(Genome, ENumberGene::MarkingHue, 0.05);
		Set(Genome, ENumberGene::MarkingRichness, 0.55);
		Set(Genome, ENumberGene::MarkingAmount, 0.45);
		Set(Genome, ENumberGene::AntennaLength, 1.25);
		break;

	case 2:
		// Hearty: bigger and slower, with a bigger appetite, and quick to heal.
		// A dark, shaggy coat with paler dapples.
		Scale(Genome, ENumberGene::Size, 1.1);
		Scale(Genome, ENumberGene::WalkSpeed, 0.9);
		Scale(Genome, ENumberGene::DigestPerSecond, 1.2);
		Scale(Genome, ENumberGene::BasalEnergyPerSecond, 1.1);
		Scale(Genome, ENumberGene::HealPerSecond, 1.2);
		Set(Genome, ENumberGene::HungerReserveForNone, 1.3);
		Set(Genome, ENumberGene::Build, 0.75);
		Set(Genome, ENumberGene::CoatHue, 0.06);
		Set(Genome, ENumberGene::CoatRichness, 0.35);
		Set(Genome, ENumberGene::CoatLightness, 0.5);
		Set(Genome, ENumberGene::FurLength, 1.25);
		break;

	case 3:
		// Gentle: calm, slow to frighten and quick to settle, and fond of the hand.
		// A pale coat with few dapples, big ears and a full tail.
		Set(Genome, ENumberGene::FearPerPain, 0.4);
		Set(Genome, ENumberGene::FearHalfLifeSeconds, 12.0);
		Set(Genome, ENumberGene::PainHalfLifeSeconds, 16.0);
		Set(Genome, ENumberGene::ScratchReward, 0.7);
		Scale(Genome, ENumberGene::ExploreWhenBored, 0.8);
		SetInstinct(Genome, EObjectKind::Hand, EAction::Come, 0.65);
		Set(Genome, ENumberGene::CoatRichness, 0.12);
		Set(Genome, ENumberGene::CoatLightness, 0.92);
		Set(Genome, ENumberGene::MarkingAmount, 0.12);
		Set(Genome, ENumberGene::EarSize, 1.2);
		Set(Genome, ENumberGene::TailFluff, 1.3);
		break;

	case 4:
		// Lively: small, slim and fast. It tires sooner and sleeps it off sooner.
		// A sage coat with cream dapples and short antennae.
		Scale(Genome, ENumberGene::Size, 0.92);
		Scale(Genome, ENumberGene::WalkSpeed, 1.2);
		Scale(Genome, ENumberGene::MovingEnergyPerSecond, 1.15);
		Scale(Genome, ENumberGene::TirednessAwakePerSecond, 1.15);
		Scale(Genome, ENumberGene::TirednessSleepPerSecond, 1.15);
		Set(Genome, ENumberGene::DecisionIntervalSteps, 4.0);
		Set(Genome, ENumberGene::Build, 0.3);
		Set(Genome, ENumberGene::CoatHue, 0.25);
		Set(Genome, ENumberGene::CoatRichness, 0.2);
		Set(Genome, ENumberGene::CoatLightness, 0.8);
		Set(Genome, ENumberGene::MarkingHue, 0.12);
		Set(Genome, ENumberGene::EarSize, 0.85);
		Set(Genome, ENumberGene::AntennaLength, 0.8);
		break;

	default:
		// Steady: the standard wembit. Cream with sage dapples.
		break;
	}

	return Genome;
}

FCreatureGenes SimGenome::Express(const FGenome& Genome, ESex Sex, ELifeStage Stage)
{
	FCreatureGenes Out;
	const int Count = Genome.Count < MaxGenes ? Genome.Count : MaxGenes;
	for (int Index = 0; Index < Count; ++Index)
	{
		const FGene& Gene = Genome.Genes[Idx(Index)];
		if (!Applies(Gene, Sex, Stage))
		{
			continue;
		}
		if (Gene.Type == EGeneType::Number)
		{
			if (IsNumber(Gene.Id))
			{
				const FNumberGeneInfo& Info = GetInfoTable().Infos[Idx(Gene.Id)];
				WriteField(Out, static_cast<ENumberGene>(Gene.Id), Clamp(Gene.Value, Info.Min, Info.Max));
			}
		}
		else
		{
			AddLesson(Gene, Out.Instincts);
		}
	}
	return Out;
}

FInstinctSet SimGenome::InstinctsSwitchingOnAt(const FGenome& Genome, ESex Sex, ELifeStage Stage)
{
	FInstinctSet Out;
	const int Count = Genome.Count < MaxGenes ? Genome.Count : MaxGenes;
	for (int Index = 0; Index < Count; ++Index)
	{
		const FGene& Gene = Genome.Genes[Idx(Index)];
		if (Gene.Type != EGeneType::Number && Gene.SwitchOn == Stage && Applies(Gene, Sex, Stage))
		{
			AddLesson(Gene, Out);
		}
	}
	return Out;
}

double SimGenome::NumberOf(const FCreatureGenes& Genes, ENumberGene Number)
{
	return ReadField(Genes, Number);
}

double SimGenome::ReadNumber(const FGenome& Genome, ENumberGene Number, ESex Sex, ELifeStage Stage)
{
	const int Id = static_cast<int>(Number);
	if (!IsNumber(Id))
	{
		return 0.0;
	}
	const FNumberGeneInfo& Info = GetInfoTable().Infos[Idx(Id)];
	double Value = Info.Default;
	const int Count = Genome.Count < MaxGenes ? Genome.Count : MaxGenes;
	for (int Index = 0; Index < Count; ++Index)
	{
		const FGene& Gene = Genome.Genes[Idx(Index)];
		if (Gene.Type == EGeneType::Number && Gene.Id == Id && Applies(Gene, Sex, Stage))
		{
			Value = Clamp(Gene.Value, Info.Min, Info.Max);
		}
	}
	return Value;
}

FGenome SimGenome::MakeChild(const FGenome& Mother, const FGenome& Father, FSimRandom& Random, const FMutationRules& Rules)
{
	FGenome Child;
	const int MotherCount = Mother.Count < MaxGenes ? Mother.Count : MaxGenes;
	const int FatherCount = Father.Count < MaxGenes ? Father.Count : MaxGenes;
	const int Count = MotherCount > FatherCount ? MotherCount : FatherCount;

	bool bFromMother = Random.NextChance(0.5);
	for (int Index = 0; Index < Count; ++Index)
	{
		// The random numbers are always drawn, so the sequence stays in step.
		const bool bSwitch = Random.NextChance(Rules.SwitchParentChance);
		const double Luck = Random.NextUnit();
		const double Nudge = Random.NextUnit() * 2.0 - 1.0;

		if (Index > 0 && bSwitch)
		{
			bFromMother = !bFromMother;
		}

		// Take the gene from the parent whose run this is. Where that parent's
		// genome is shorter, take the other's.
		const bool bMotherHas = Index < MotherCount;
		const bool bFatherHas = Index < FatherCount;
		const bool bUseMother = bFromMother ? bMotherHas : !bFatherHas;
		FGene Gene = bUseMother ? Mother.Genes[Idx(Index)] : Father.Genes[Idx(Index)];
		RepairGene(Gene);

		// A small chance of a small nudge.
		if (Luck < Rules.MutateChance * Gene.Mutability)
		{
			double Range = MaxInstinctStrength - MinInstinctStrength;
			if (Gene.Type == EGeneType::Number)
			{
				Range = IsNumber(Gene.Id) ? InfoOf(static_cast<ENumberGene>(Gene.Id)).Max - InfoOf(static_cast<ENumberGene>(Gene.Id)).Min : 0.0;
			}
			Gene.Value += Nudge * Rules.MutateStepShare * Range;
			RepairGene(Gene);
		}

		Child.Add(Gene);
	}
	return Child;
}

int SimGenome::Repair(FGenome& Genome)
{
	int Changed = 0;
	if (Genome.Count < 0)
	{
		Genome.Count = 0;
		++Changed;
	}
	if (Genome.Count > MaxGenes)
	{
		Genome.Count = MaxGenes;
		++Changed;
	}
	for (int Index = 0; Index < Genome.Count; ++Index)
	{
		if (RepairGene(Genome.Genes[Idx(Index)]))
		{
			++Changed;
		}
	}
	return Changed;
}

bool SimGenome::AreSame(const FGenome& A, const FGenome& B)
{
	if (A.Count != B.Count)
	{
		return false;
	}
	for (int Index = 0; Index < A.Count && Index < MaxGenes; ++Index)
	{
		const FGene& X = A.Genes[Idx(Index)];
		const FGene& Y = B.Genes[Idx(Index)];
		const bool bSame = X.Type == Y.Type && X.Sex == Y.Sex && X.SwitchOn == Y.SwitchOn && X.Id == Y.Id
			&& X.Drive == Y.Drive && X.Kind == Y.Kind && X.Action == Y.Action && X.bGood == Y.bGood
			&& X.Value == Y.Value && X.Mutability == Y.Mutability;
		if (!bSame)
		{
			return false;
		}
	}
	return true;
}
