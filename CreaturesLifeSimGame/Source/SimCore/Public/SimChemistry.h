// A creature's body chemistry (scope doc, Step 3: Biochemistry and drives).
//
// Twelve chemicals, each a level from 0 (empty) to 1 (full). Everything a
// creature feels or learns from is one of these levels going up or down.
//
// The numbers in FChemistryGenes are starting values for tuning. The scope doc
// leaves all amounts to tuning, and says every one of them comes from the
// creature's genome, so creatures can differ and breeding can change them.

#pragma once

#include "SimApi.h"
#include "SimTypes.h"

#include <array>

// The speeds and amounts of one creature's chemistry. Filled from its genome.
// Rates are per second of play time.
struct FChemistryGenes
{
	// Age. A full life lasts this many hours of play.
	double LifespanHours = 80.0;

	// Food and energy.
	double DigestPerSecond = 1.0 / 600.0;         // Stored food turned into energy.
	double BasalEnergyPerSecond = 1.0 / 2400.0;   // Energy used just by living.
	double MovingEnergyPerSecond = 1.0 / 4800.0;  // Extra energy used while walking.

	// Health.
	double StarveHealthPerSecond = 1.0 / 14400.0; // Health lost while energy is empty. Four hours from full to dead.
	double HealPerSecond = 1.0 / 3600.0;          // Health regained while resting or asleep.
	double HealMinEnergy = 0.3;                   // Healing needs at least this much energy.

	// Old age. FBodyState::OldAge runs from 0 when old age starts to 1 at the
	// end of a full life. Healing slows in step with it, until it stops, and
	// health wears away faster and faster: this number x OldAge x OldAge each
	// second. That is how a long life ends. There is no hidden timer.
	double AgeingHealthPerSecond = 1.0 / 12600.0;

	// Hunger follows how empty the creature is. It never fades by itself.
	double HungerReserveForNone = 1.2;            // Energy plus stored food at which hunger is zero.
	double HungerRisePerSecond = 1.0 / 60.0;
	double HungerFallPerSecond = 1.0 / 5.0;

	// Tiredness.
	double TirednessAwakePerSecond = 1.0 / 2400.0;
	double TirednessMovingPerSecond = 1.0 / 4800.0; // Extra while walking.
	double TirednessRestPerSecond = 1.0 / 3600.0;   // Falls slowly when resting.
	double TirednessSleepPerSecond = 1.0 / 1200.0;  // Falls fast when asleep.
	double BedSleepMultiplier = 1.5;                // Faster still on a bed.
	double ForceSleepAt = 0.95;                     // At this level the creature falls asleep whatever its brain wants.
	double TirednessInDarkBoost = 0.5;              // Awake in full dark it tires this much faster, so creatures tire toward night.

	// Pain fades with time. Starving hurts.
	double PainHalfLifeSeconds = 20.0;
	double StarvePainPerSecond = 1.0 / 60.0;

	// Boredom rises while nothing new happens.
	double BoredomPerSecond = 1.0 / 600.0;

	// Fear rises with new pain and near a hazard, and fades once the hazard is gone.
	double FearHalfLifeSeconds = 15.0;
	double FearPerPain = 0.5;                     // Fear added for each unit of new pain.
	double FearNearHazardPerSecond = 0.2;         // At nearness 1.
	double FearOfDreadedPerSecond = 1.0;          // How fast fear climbs at the sight of what has hurt it before. A start, not a slow worry.

	// The urge to mate rises in adults that are healthy and well fed, and
	// fades at the same speed in any other creature.
	double UrgePerSecond = 1.0 / 1800.0;
	double UrgeMinHealth = 0.7;
	double UrgeMinEnergy = 0.5;

	// Going very hungry is unpleasant in itself. While awake and this hungry
	// or more, a creature feels a pang for every few seconds it spends on
	// anything but getting food, sharper the hungrier it is. Each pang is a
	// small punishment, so whatever it keeps doing instead of eating, it
	// learns to do less. Without this a habit picked up by accident could
	// outrank eating for hours, because nothing ever told the creature that
	// the habit was the trouble. A creature in a world with enough food
	// never gets this hungry.
	//
	// Time spent after food brings no pang (FBodyState::bAfterFood). Without
	// that, a creature in a valley short of food was punished for looking as
	// much as for anything else, and learned that nothing was worth doing.
	double HungerPangFrom = 0.8;
	double HungerPangEverySeconds = 5.0;
	double HungerPangPunishment = 0.05;           // At full hunger. The same as an act that fails. A slap is 0.6.

	// Reward and punishment fade within seconds, so they attach to what the creature just did.
	double RewardHalfLifeSeconds = 2.0;
	double PunishmentHalfLifeSeconds = 2.0;

	// A creature rewards itself a little whenever one of its drives falls,
	// so it can learn with nobody there. Relief counts for more the stronger the
	// drive was: reward added = this number x the fall x the drive's level before it.
	double RewardPerDriveFall = 2.0;

	// A drive fainter than this gives no relief when it falls. Without this, a
	// creature learns to rest all day from the tiny relief of not being tired.
	double RewardMinDrive = 0.2;

	// A mother carrying an egg uses this much more energy just by living.
	double CarryingEnergyBoost = 0.3;

	// Pain and fear arriving are their own punishment, the mirror of relief:
	// punishment added = this number x the rise x the level it rose to.
	// Without this a creature can earn reward by stepping in and out of danger.
	double PunishmentPerHurtRise = 2.0;

	// Food eaten when the creature is already full is uncomfortable, so it
	// learns to eat when hungry and to leave food alone when full.
	// Punishment added = this number x the food eaten x how full it is.
	// "How full" is 0 at the reserve where hunger is zero (HungerReserveForNone)
	// and rises to 1 when energy and stored food are both at the top.
	double PunishmentPerFoodWhenFull = 2.0;
};

// What the body is doing during one step. The chemistry does not decide any of this.
struct FBodyState
{
	bool bSleeping = false;
	bool bResting = false;
	bool bMoving = false;
	bool bOnBed = false;
	bool bAdult = false;                          // An adult that is not yet old.

	// It is going for food it can see or smell, or wandering in search with
	// none to see or smell. Hunger pangs do not come for time spent so.
	bool bAfterFood = false;

	// 0 until old age starts, then rising to 1 at the end of a full life.
	double OldAge = 0.0;

	// A mother carrying an egg uses more energy, so she gets hungry faster.
	bool bCarryingEgg = false;

	// A mother who carries an egg, or rests after laying one, feels no urge to mate.
	bool bMotherResting = false;

	// 0 in full light, 1 in the dark.
	double Darkness = 0.0;

	// 0 when no hazard is near, up to 1 when one is right beside the creature.
	double HazardNearness = 0.0;

	// How frightening the things around it are from what they did to it
	// before, 0 to 1. Its fear does not fall below this while they are near.
	double Dread = 0.0;
};

struct FSaveFields;

class SIMCORE_API FChemistry
{
public:
	// A healthy, part-fed hatchling with default genes.
	FChemistry();
	explicit FChemistry(const FChemistryGenes& InGenes);

	const FChemistryGenes& GetGenes() const;
	void SetGenes(const FChemistryGenes& InGenes);

	// Runs one simulation step (FSimClock::StepSeconds of play time).
	// Does nothing once the creature is dead.
	void Step(const FBodyState& Body);

	double Get(EChemical Chemical) const;
	double GetDrive(EDrive Drive) const;

	// Sets a level outright. Used when building or loading a creature.
	void Set(EChemical Chemical, double Level);

	// Raises or lowers a level. This is how objects, the hand and words act on
	// a creature: eating adds stored food, a scratch adds reward, a slap adds
	// punishment with a little pain and fear. The result stays between 0 and 1.
	// Stored food added here counts as eaten: see PunishmentPerFoodWhenFull.
	// Age cannot be lowered.
	void Add(EChemical Chemical, double Delta);

	// Only health reaching empty kills. Pain alone never does.
	bool IsDead() const;

	// True when tiredness is so high that the creature must fall asleep.
	bool MustSleep() const;

	// How much of the last step's new reward came from this drive falling.
	// The brain uses it so that relief from hunger teaches what the creature
	// did about hunger, and not what it happened to do while bored.
	double GetRelief(EDrive Drive) const;

	// The state that must be saved with a creature, besides its genes.
	struct FSavedState
	{
		std::array<double, SimTypes::ChemicalCount> Levels{};
		std::array<double, SimTypes::DriveCount> DrivesAtLastStep{};
		double PainAtLastStep = 0.0;
		double FoodEatenSinceLastStep = 0.0;
	};
	FSavedState GetSavedState() const;
	void SetSavedState(const FSavedState& InState);

private:
	friend struct FSaveFields;             // Lists every field for the save file.

	double& Level(EChemical Chemical);
	void RememberDrives();
	void UpdateFadeFactors();

	FChemistryGenes Genes;
	std::array<double, SimTypes::ChemicalCount> Levels{};

	// Drive levels at the end of the last step, to notice a drive falling.
	std::array<double, SimTypes::DriveCount> DrivesAtLastStep{};
	double PainAtLastStep = 0.0;

	// Stored food added through Add() since the last step, including any there
	// was no room for. Eating while full is felt on the next step.
	double FoodEatenSinceLastStep = 0.0;

	// Reward added in the last step for each drive that fell. Not saved: it lasts one step.
	std::array<double, SimTypes::DriveCount> ReliefByDrive{};
	double SecondsSincePang = 0.0;

	// How much of each fading chemical is left after one step. Worked out from the genes.
	double PainKeepPerStep = 1.0;
	double FearKeepPerStep = 1.0;
	double RewardKeepPerStep = 1.0;
	double PunishmentKeepPerStep = 1.0;
};
