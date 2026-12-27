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
	const FInstinctSet& Born = Genes.Instincts;
	for (int Index = 0; Index < Born.InstinctCount; ++Index)
	{
		Brain.AddInstinct(Born.Instincts[static_cast<std::size_t>(Index)]);
	}
	for (int Index = 0; Index < Born.AttentionPullCount; ++Index)
	{
		const FAttentionInstinct& Pull = Born.AttentionPulls[static_cast<std::size_t>(Index)];
		Brain.AddAttentionInstinct(Pull.Drive, Pull.Kind, Pull.Strength);
	}
}

void FCreature::Step(const FCreatureSenses& Senses)
{
	bDecidedThisStep = false;
	if (Chemistry.IsDead())
	{
		return;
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

		if (Chemistry.MustSleep() || bDozedOff || (bTired && Action == EAction::Sleep))
		{
			bSleeping = true;
			TiredRestSteps = 0;
		}
	}

	// The body: what the creature is doing changes its chemistry.
	FBodyState Body;
	Body.bSleeping = bSleeping;
	Body.bResting = !bSleeping && Action == EAction::Rest;
	Body.bMoving = !bSleeping && (Action == EAction::Come || Action == EAction::Run || Action == EAction::Wander);
	Body.bOnBed = Senses.bOnBed;
	Body.bAdult = Senses.Maturity >= 1.0;
	Body.HazardNearness = Senses.Nearness[static_cast<std::size_t>(EObjectKind::Hazard)];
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
	}
	Inputs.Nearness = Senses.Nearness;
	Inputs.ExtraPull = Senses.ExtraPull;
	Inputs.AttentionNudge = Senses.AttentionNudge;
	Inputs.ActionNudge = Senses.ActionNudge;
	Inputs.Reward = Chemistry.Get(EChemical::Reward);
	Inputs.Punishment = Chemistry.Get(EChemical::Punishment);
	Inputs.Maturity = Senses.Maturity;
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
