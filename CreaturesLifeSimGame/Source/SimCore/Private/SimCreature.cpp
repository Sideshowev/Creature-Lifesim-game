#include "SimCreature.h"

#include "SimClock.h"

#include <cstddef>

FCreature::FCreature(const FCreatureGenes& InGenes, std::uint64_t Seed, std::uint64_t Stream)
	: Genes(InGenes)
	, Chemistry(InGenes.Chemistry)
	, Brain(InGenes.Brain)
	, Random(Seed, Stream)
{
	// The lessons it is born knowing.
	WireInstincts(Genes.Instincts);
}

FCreature::FCreature(const FGenome& InGenome, ESex InSex, std::uint64_t Seed, std::uint64_t Stream)
	: Genes(SimGenome::Express(InGenome, InSex, ELifeStage::Baby))
	, Chemistry(Genes.Chemistry)
	, Brain(Genes.Brain)
	, Random(Seed, Stream)
	, Genome(InGenome)
	, bHasGenome(true)
	, Sex(InSex)
	, Stage(ELifeStage::Baby)
	, Maturity(0.0)
{
	WireInstincts(Genes.Instincts);
}

void FCreature::WireInstincts(const FInstinctSet& Lessons)
{
	for (int Index = 0; Index < Lessons.InstinctCount; ++Index)
	{
		Brain.AddInstinct(Lessons.Instincts[static_cast<std::size_t>(Index)]);
	}
	for (int Index = 0; Index < Lessons.AttentionPullCount; ++Index)
	{
		const FAttentionInstinct& Pull = Lessons.AttentionPulls[static_cast<std::size_t>(Index)];
		Brain.AddAttentionInstinct(Pull.Drive, Pull.Kind, Pull.Strength);
	}
}

void FCreature::UpdateStage()
{
	const double Age = Chemistry.Get(EChemical::Age);

	// A stage starts when the age chemical reaches the point set in the genome.
	// Age never falls, so a creature never goes back a stage.
	ELifeStage Now = ELifeStage::Baby;
	if (Age >= Genes.Stages.OldAtAge)
	{
		Now = ELifeStage::Old;
	}
	else if (Age >= Genes.Stages.AdultAtAge)
	{
		Now = ELifeStage::Adult;
	}
	else if (Age >= Genes.Stages.ChildAtAge)
	{
		Now = ELifeStage::Child;
	}

	if (static_cast<int>(Now) > static_cast<int>(Stage))
	{
		// The lessons that switch on at each stage it has now reached.
		for (int Next = static_cast<int>(Stage) + 1; Next <= static_cast<int>(Now); ++Next)
		{
			WireInstincts(SimGenome::InstinctsSwitchingOnAt(Genome, Sex, static_cast<ELifeStage>(Next)));
		}

		// The numbers for the new stage. Nothing it has learned is touched.
		Stage = Now;
		Genes = SimGenome::Express(Genome, Sex, Stage);
		Chemistry.SetGenes(Genes.Chemistry);
		Brain.SetGenes(Genes.Brain);
	}

	const double AdultAt = Genes.Stages.AdultAtAge;
	Maturity = AdultAt > 0.0 ? Age / AdultAt : 1.0;
	if (Maturity > 1.0)
	{
		Maturity = 1.0;
	}

	const double OldAt = Genes.Stages.OldAtAge;
	OldAge = 0.0;
	if (Age >= OldAt)
	{
		OldAge = OldAt < 1.0 ? (Age - OldAt) / (1.0 - OldAt) : 1.0;
		if (OldAge > 1.0)
		{
			OldAge = 1.0;
		}
	}
}

void FCreature::Step(const FCreatureSenses& Senses)
{
	bDecidedThisStep = false;
	if (Chemistry.IsDead())
	{
		return;
	}

	// Growing up and growing old.
	if (bHasGenome)
	{
		UpdateStage();
	}
	else
	{
		Maturity = Senses.Maturity;
	}

	// A mother's egg and her rest after laying, awake or asleep.
	if (bCarryingEgg && CarrySecondsLeft > 0.0)
	{
		CarrySecondsLeft -= FSimClock::StepSeconds;
	}
	if (RestSecondsLeft > 0.0)
	{
		RestSecondsLeft -= FSimClock::StepSeconds;
	}

	const EAction Action = Brain.GetOutput().Action;
	const double Tiredness = Chemistry.GetDrive(EDrive::Tiredness);

	// Falling asleep and waking.
	if (bSleeping)
	{
		if (Tiredness <= Genes.WakeWhenTirednessBelow || Chemistry.Get(EChemical::Pain) > Genes.WakeWhenPainAbove)
		{
			bSleeping = false;
		}
	}
	else
	{
		// A tired creature that keeps resting dozes off.
		const bool bTired = Tiredness >= Genes.SleepNeedsTiredness;
		TiredRestSteps = (bTired && Action == EAction::Rest) ? TiredRestSteps + 1 : 0;
		const bool bDozedOff = TiredRestSteps >= static_cast<int>(Genes.RestToSleepSeconds * FSimClock::StepsPerSecond);

		const bool bChoseSleep = bTired && Action == EAction::Sleep && (!Senses.bInWorld || Senses.bMaySleep);
		if (Chemistry.MustSleep() || bDozedOff || bChoseSleep)
		{
			bSleeping = true;
			TiredRestSteps = 0;
		}
	}

	// The body: what the creature is doing changes its chemistry.
	FBodyState Body;
	Body.bSleeping = bSleeping;
	Body.bResting = !bSleeping && Action == EAction::Rest;
	Body.bMoving = !bSleeping && (Senses.bInWorld
		? Senses.bWalked
		: (Action == EAction::Come || Action == EAction::Run || Action == EAction::Wander));
	Body.bOnBed = Senses.bOnBed;
	Body.bAdult = bHasGenome ? Stage == ELifeStage::Adult : Maturity >= 1.0;
	Body.OldAge = OldAge;
	Body.bCarryingEgg = bCarryingEgg;
	Body.bMotherResting = bCarryingEgg || RestSecondsLeft > 0.0;
	Body.HazardNearness = Senses.bInWorld ? Senses.Danger : Senses.Nearness[static_cast<std::size_t>(EObjectKind::Hazard)];
	Body.Darkness = Senses.bInWorld ? Senses.Darkness : 0.0;
	Chemistry.Step(Body);

	if (Chemistry.IsDead())
	{
		return;
	}

	// The brain: what the creature feels and notices becomes one action.
	FBrainInputs Inputs;
	for (int Drive = 0; Drive < SimTypes::DriveCount; ++Drive)
	{
		Inputs.Drives[static_cast<std::size_t>(Drive)] = Chemistry.GetDrive(static_cast<EDrive>(Drive));
		Inputs.DriveRelief[static_cast<std::size_t>(Drive)] = Chemistry.GetRelief(static_cast<EDrive>(Drive));
	}
	Inputs.Nearness = Senses.Nearness;
	Inputs.ExtraPull = Senses.ExtraPull;
	Inputs.AttentionNudge = Senses.AttentionNudge;
	Inputs.ActionNudge = Senses.ActionNudge;
	Inputs.Reward = Chemistry.Get(EChemical::Reward);
	Inputs.Punishment = Chemistry.Get(EChemical::Punishment);
	Inputs.Maturity = Maturity;
	Inputs.bSleeping = bSleeping;

	bDecidedThisStep = Brain.Step(Inputs, Random).bNewDecision;
}

EAction FCreature::GetAction() const
{
	return Brain.GetOutput().Action;
}

int FCreature::GetFocusKind() const
{
	return Brain.GetOutput().FocusKind;
}

bool FCreature::DecidedThisStep() const
{
	return bDecidedThisStep;
}

bool FCreature::IsSleeping() const
{
	return bSleeping;
}

bool FCreature::IsDead() const
{
	return Chemistry.IsDead();
}

const FCreatureGenes& FCreature::GetGenes() const
{
	return Genes;
}

bool FCreature::HasGenome() const
{
	return bHasGenome;
}

const FGenome& FCreature::GetGenome() const
{
	return Genome;
}

ESex FCreature::GetSex() const
{
	return Sex;
}

ELifeStage FCreature::GetStage() const
{
	return Stage;
}

double FCreature::GetMaturity() const
{
	return Maturity;
}

double FCreature::GetOldAge() const
{
	return OldAge;
}

bool FCreature::IsBreedingAge() const
{
	return bHasGenome ? Stage == ELifeStage::Adult : Maturity >= 1.0;
}

bool FCreature::IsReadyToMate() const
{
	if (Chemistry.IsDead() || bSleeping || !IsBreedingAge())
	{
		return false;
	}
	if (Sex == ESex::Female && (bCarryingEgg || RestSecondsLeft > 0.0))
	{
		return false;
	}
	return Chemistry.GetDrive(EDrive::UrgeToMate) >= Genes.Breeding.MateUrgeNeeded
		&& Chemistry.Get(EChemical::Health) >= Genes.Chemistry.UrgeMinHealth
		&& Chemistry.Get(EChemical::Energy) >= Genes.Chemistry.UrgeMinEnergy;
}

void FCreature::Mated()
{
	Chemistry.Set(EChemical::UrgeToMate, 0.0);
}

bool FCreature::Conceive(const FGenome& Father)
{
	if (!bHasGenome || Sex != ESex::Female || bCarryingEgg || RestSecondsLeft > 0.0 || Chemistry.IsDead())
	{
		return false;
	}
	EggGenome = SimGenome::MakeChild(Genome, Father, Random);
	EggSex = Random.NextChance(0.5) ? ESex::Female : ESex::Male;
	bCarryingEgg = true;
	CarrySecondsLeft = Genes.Breeding.CarryEggSeconds;
	return true;
}

bool FCreature::IsCarryingEgg() const
{
	return bCarryingEgg;
}

double FCreature::GetCarrySecondsLeft() const
{
	return bCarryingEgg && CarrySecondsLeft > 0.0 ? CarrySecondsLeft : 0.0;
}

double FCreature::GetRestSecondsLeft() const
{
	return RestSecondsLeft > 0.0 ? RestSecondsLeft : 0.0;
}

bool FCreature::HasEggToLay() const
{
	return bCarryingEgg && CarrySecondsLeft <= 0.0 && !Chemistry.IsDead();
}

bool FCreature::LayEgg(FGenome& OutChild, ESex& OutSex)
{
	if (!HasEggToLay())
	{
		return false;
	}
	OutChild = EggGenome;
	OutSex = EggSex;
	bCarryingEgg = false;
	CarrySecondsLeft = 0.0;
	RestSecondsLeft = Genes.Breeding.RestAfterLayingSeconds;
	return true;
}

FChemistry& FCreature::GetChemistry()
{
	return Chemistry;
}

const FChemistry& FCreature::GetChemistry() const
{
	return Chemistry;
}

FBrain& FCreature::GetBrain()
{
	return Brain;
}

const FBrain& FCreature::GetBrain() const
{
	return Brain;
}
