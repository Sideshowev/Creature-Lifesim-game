#include "SimChemistry.h"

#include "SimClock.h"

#include <cmath>

namespace
{
	double Clamp01(double Value)
	{
		if (!(Value > 0.0))
		{
			return 0.0; // Also catches NaN.
		}
		return Value > 1.0 ? 1.0 : Value;
	}

	// The share of a fading chemical that is left after one step.
	double KeepPerStep(double HalfLifeSeconds)
	{
		if (!(HalfLifeSeconds > 0.0))
		{
			return 0.0; // Fades at once.
		}
		return std::pow(0.5, FSimClock::StepSeconds / HalfLifeSeconds);
	}

	int IndexOf(EChemical Chemical)
	{
		return static_cast<int>(Chemical);
	}

	bool IsValid(EChemical Chemical)
	{
		return IndexOf(Chemical) >= 0 && IndexOf(Chemical) < SimTypes::ChemicalCount;
	}
}

FChemistry::FChemistry()
	: FChemistry(FChemistryGenes())
{
}

FChemistry::FChemistry(const FChemistryGenes& InGenes)
	: Genes(InGenes)
{
	Level(EChemical::StoredFood) = 0.5;
	Level(EChemical::Energy) = 0.7;
	Level(EChemical::Health) = 1.0;
	UpdateFadeFactors();
	RememberDrives();
}

const FChemistryGenes& FChemistry::GetGenes() const
{
	return Genes;
}

void FChemistry::SetGenes(const FChemistryGenes& InGenes)
{
	Genes = InGenes;
	UpdateFadeFactors();
}

void FChemistry::UpdateFadeFactors()
{
	PainKeepPerStep = KeepPerStep(Genes.PainHalfLifeSeconds);
	FearKeepPerStep = KeepPerStep(Genes.FearHalfLifeSeconds);
	RewardKeepPerStep = KeepPerStep(Genes.RewardHalfLifeSeconds);
	PunishmentKeepPerStep = KeepPerStep(Genes.PunishmentHalfLifeSeconds);
}

double& FChemistry::Level(EChemical Chemical)
{
	return Levels[static_cast<std::size_t>(IndexOf(Chemical))];
}

void FChemistry::RememberDrives()
{
	for (int Drive = 0; Drive < SimTypes::DriveCount; ++Drive)
	{
		DrivesAtLastStep[static_cast<std::size_t>(Drive)] = GetDrive(static_cast<EDrive>(Drive));
	}
	PainAtLastStep = Get(EChemical::Pain);
}

void FChemistry::Step(const FBodyState& Body)
{
	if (IsDead())
	{
		return;
	}

	const double Dt = FSimClock::StepSeconds;

	double& StoredFood = Level(EChemical::StoredFood);
	double& Energy = Level(EChemical::Energy);
	double& Health = Level(EChemical::Health);
	double& Age = Level(EChemical::Age);
	double& Hunger = Level(EChemical::Hunger);
	double& Tiredness = Level(EChemical::Tiredness);
	double& Pain = Level(EChemical::Pain);
	double& Boredom = Level(EChemical::Boredom);
	double& Fear = Level(EChemical::Fear);
	double& Urge = Level(EChemical::UrgeToMate);
	double& Reward = Level(EChemical::Reward);
	double& Punishment = Level(EChemical::Punishment);

	// Pain added since the last step (a hit, a slap, a hazard) frightens the creature.
	const double NewPain = Pain - PainAtLastStep;

	// Food eaten since the last step. Eating while already full is uncomfortable.
	// Fullness is measured before this step's digestion, with the new food counted in.
	const double Eaten = FoodEatenSinceLastStep;
	FoodEatenSinceLastStep = 0.0;
	double FullnessDiscomfort = 0.0;
	if (Eaten > 0.0 && Genes.HungerReserveForNone < 2.0)
	{
		const double Fullness = Clamp01((Energy + StoredFood - Genes.HungerReserveForNone) / (2.0 - Genes.HungerReserveForNone));
		FullnessDiscomfort = Genes.PunishmentPerFoodWhenFull * Eaten * Fullness;
	}

	// Age: the body's clock. It only ever rises.
	if (Genes.LifespanHours > 0.0)
	{
		Age = Clamp01(Age + Dt / (Genes.LifespanHours * 3600.0));
	}

	// Digestion: stored food becomes energy, as far as there is room for it.
	double Digested = Genes.DigestPerSecond * Dt;
	if (Digested > StoredFood)
	{
		Digested = StoredFood;
	}
	if (Digested > 1.0 - Energy)
	{
		Digested = 1.0 - Energy;
	}
	if (Digested > 0.0)
	{
		StoredFood -= Digested;
		Energy += Digested;
	}

	// Living and moving use energy.
	double EnergyUsed = Genes.BasalEnergyPerSecond * Dt;
	if (Body.bCarryingEgg)
	{
		EnergyUsed *= 1.0 + Genes.CarryingEnergyBoost;
	}
	if (Body.bMoving)
	{
		EnergyUsed += Genes.MovingEnergyPerSecond * Dt;
	}
	Energy = Clamp01(Energy - EnergyUsed);

	// Health: falls while energy is empty, recovers while resting with enough energy.
	// In old age it recovers more and more slowly, and wears away by itself.
	const double OldAge = Clamp01(Body.OldAge);
	const bool bStarving = Energy <= 0.0;
	if (bStarving)
	{
		Health = Clamp01(Health - Genes.StarveHealthPerSecond * Dt);
	}
	else if ((Body.bResting || Body.bSleeping) && Energy >= Genes.HealMinEnergy)
	{
		Health = Clamp01(Health + Genes.HealPerSecond * (1.0 - OldAge) * Dt);
	}
	if (OldAge > 0.0)
	{
		Health = Clamp01(Health - Genes.AgeingHealthPerSecond * OldAge * OldAge * Dt);
	}

	// Hunger follows how empty the creature is. It rises slowly and falls quickly after a meal.
	double HungerTarget = 1.0;
	if (Genes.HungerReserveForNone > 0.0)
	{
		HungerTarget = Clamp01(1.0 - (Energy + StoredFood) / Genes.HungerReserveForNone);
	}
	if (Hunger < HungerTarget)
	{
		Hunger += Genes.HungerRisePerSecond * Dt;
		if (Hunger > HungerTarget)
		{
			Hunger = HungerTarget;
		}
	}
	else if (Hunger > HungerTarget)
	{
		Hunger -= Genes.HungerFallPerSecond * Dt;
		if (Hunger < HungerTarget)
		{
			Hunger = HungerTarget;
		}
	}
	Hunger = Clamp01(Hunger);

	// Tiredness.
	if (Body.bSleeping)
	{
		const double BedBoost = Body.bOnBed ? Genes.BedSleepMultiplier : 1.0;
		Tiredness = Clamp01(Tiredness - Genes.TirednessSleepPerSecond * BedBoost * Dt);
	}
	else if (Body.bResting)
	{
		Tiredness = Clamp01(Tiredness - Genes.TirednessRestPerSecond * Dt);
	}
	else
	{
		double Rise = Genes.TirednessAwakePerSecond * Dt;
		if (Body.bMoving)
		{
			Rise += Genes.TirednessMovingPerSecond * Dt;
		}
		Rise *= 1.0 + Genes.TirednessInDarkBoost * Clamp01(Body.Darkness);
		Tiredness = Clamp01(Tiredness + Rise);
	}

	// Pain fades with time. Starving hurts. Pain wearing off by itself is not
	// relief the creature earned, so it brings no reward.
	const double PainBeforeFading = Pain;
	Pain *= PainKeepPerStep;
	const double PainFaded = PainBeforeFading - Pain;
	if (bStarving)
	{
		Pain += Genes.StarvePainPerSecond * Dt;
	}
	Pain = Clamp01(Pain);

	// Boredom rises while nothing new happens. Play and attention lower it through Add().
	Boredom = Clamp01(Boredom + Genes.BoredomPerSecond * Dt);

	// Fear: rises with new pain and near a hazard, fades once the creature is away from it.
	const double HazardNearness = Clamp01(Body.HazardNearness);
	if (NewPain > 0.0)
	{
		Fear += Genes.FearPerPain * NewPain;
	}
	if (HazardNearness > 0.0)
	{
		Fear += Genes.FearNearHazardPerSecond * HazardNearness * Dt;
	}
	else
	{
		Fear *= FearKeepPerStep;
	}
	// What has hurt it before holds its fear up while it is near.
	const double Dread = Clamp01(Body.Dread);
	if (Fear < Dread)
	{
		const double Raised = Fear + Genes.FearOfDreadedPerSecond * Dt;
		Fear = Raised < Dread ? Raised : Dread;
	}
	Fear = Clamp01(Fear);

	// The urge to mate rises in adults that are healthy and well fed. In any
	// other creature it fades. Fading this way is not relief, so it earns no reward.
	double UrgeFaded = 0.0;
	if (Body.bAdult && !Body.bMotherResting && Health >= Genes.UrgeMinHealth && Energy >= Genes.UrgeMinEnergy)
	{
		Urge = Clamp01(Urge + Genes.UrgePerSecond * Dt);
	}
	else if (Urge > 0.0)
	{
		const double Before = Urge;
		Urge = Clamp01(Urge - Genes.UrgePerSecond * Dt);
		UrgeFaded = Before - Urge;
	}

	// Reward and punishment fade within seconds.
	Reward *= RewardKeepPerStep;
	Punishment *= PunishmentKeepPerStep;

	// A falling drive is its own small reward, so a creature can learn alone.
	// This counts falls since the last step, including ones caused by Add().
	double DriveFall = 0.0;
	ReliefByDrive.fill(0.0);
	for (int Drive = 0; Drive < SimTypes::DriveCount; ++Drive)
	{
		const double Before = DrivesAtLastStep[static_cast<std::size_t>(Drive)];
		double Fall = Before - GetDrive(static_cast<EDrive>(Drive));
		if (Drive == static_cast<int>(EDrive::UrgeToMate))
		{
			Fall -= UrgeFaded;
		}
		else if (Drive == static_cast<int>(EDrive::Pain))
		{
			Fall -= PainFaded;
		}
		if (Fall > 0.0 && Before >= Genes.RewardMinDrive)
		{
			// Relief from a strong drive counts for more than relief from a faint one.
			DriveFall += Fall * Before;
			ReliefByDrive[static_cast<std::size_t>(Drive)] = Genes.RewardPerDriveFall * Fall * Before;
		}
	}
	Reward = Clamp01(Reward + Genes.RewardPerDriveFall * DriveFall);

	// Pain and fear arriving are their own punishment. This counts rises since
	// the last step, including ones caused by Add(): a hit, a slap, a hazard.
	double HurtRise = 0.0;
	const EDrive HurtDrives[2] = {EDrive::Pain, EDrive::Fear};
	for (const EDrive Drive : HurtDrives)
	{
		const double Now = GetDrive(Drive);
		const double Rise = Now - DrivesAtLastStep[static_cast<std::size_t>(static_cast<int>(Drive))];
		if (Rise > 0.0)
		{
			HurtRise += Rise * Now;
		}
	}
	double HungerPang = 0.0;
	const double HungerNow = GetDrive(EDrive::Hunger);
	if (!Body.bSleeping && Genes.HungerPangFrom < 1.0 && HungerNow > Genes.HungerPangFrom)
	{
		// In pangs, not a steady ache: the brain learns from punishment arriving.
		SecondsSincePang += Body.bAfterFood ? 0.0 : Dt;
		if (SecondsSincePang >= Genes.HungerPangEverySeconds)
		{
			SecondsSincePang = 0.0;
			HungerPang = Genes.HungerPangPunishment * (HungerNow - Genes.HungerPangFrom) / (1.0 - Genes.HungerPangFrom);
		}
	}
	else
	{
		SecondsSincePang = 0.0;
	}
	Punishment = Clamp01(Punishment + FullnessDiscomfort + HungerPang + Genes.PunishmentPerHurtRise * HurtRise);

	RememberDrives();
}

double FChemistry::Get(EChemical Chemical) const
{
	return IsValid(Chemical) ? Levels[static_cast<std::size_t>(IndexOf(Chemical))] : 0.0;
}

double FChemistry::GetDrive(EDrive Drive) const
{
	const int Index = static_cast<int>(Drive);
	if (Index < 0 || Index >= SimTypes::DriveCount)
	{
		return 0.0;
	}
	return Get(SimTypes::ChemicalOfDrive(Drive));
}

void FChemistry::Set(EChemical Chemical, double InLevel)
{
	if (IsValid(Chemical))
	{
		Level(Chemical) = Clamp01(InLevel);
	}
}

void FChemistry::Add(EChemical Chemical, double Delta)
{
	if (!IsValid(Chemical) || std::isnan(Delta))
	{
		return;
	}
	if (Chemical == EChemical::Age && Delta < 0.0)
	{
		return;
	}
	if (Chemical == EChemical::StoredFood && Delta > 0.0)
	{
		FoodEatenSinceLastStep += Delta;
	}
	Level(Chemical) = Clamp01(Level(Chemical) + Delta);
}

bool FChemistry::IsDead() const
{
	return Get(EChemical::Health) <= 0.0;
}

bool FChemistry::MustSleep() const
{
	return Get(EChemical::Tiredness) >= Genes.ForceSleepAt;
}

double FChemistry::GetRelief(EDrive Drive) const
{
	const int Index = static_cast<int>(Drive);
	if (Index < 0 || Index >= SimTypes::DriveCount)
	{
		return 0.0;
	}
	return ReliefByDrive[static_cast<std::size_t>(Index)];
}

FChemistry::FSavedState FChemistry::GetSavedState() const
{
	FSavedState Result;
	Result.Levels = Levels;
	Result.DrivesAtLastStep = DrivesAtLastStep;
	Result.PainAtLastStep = PainAtLastStep;
	Result.FoodEatenSinceLastStep = FoodEatenSinceLastStep;
	return Result;
}

void FChemistry::SetSavedState(const FSavedState& InState)
{
	for (int Index = 0; Index < SimTypes::ChemicalCount; ++Index)
	{
		Levels[static_cast<std::size_t>(Index)] = Clamp01(InState.Levels[static_cast<std::size_t>(Index)]);
	}
	for (int Index = 0; Index < SimTypes::DriveCount; ++Index)
	{
		DrivesAtLastStep[static_cast<std::size_t>(Index)] = Clamp01(InState.DrivesAtLastStep[static_cast<std::size_t>(Index)]);
	}
	PainAtLastStep = Clamp01(InState.PainAtLastStep);
	FoodEatenSinceLastStep = InState.FoodEatenSinceLastStep > 0.0 ? InState.FoodEatenSinceLastStep : 0.0; // Also catches NaN.
}
