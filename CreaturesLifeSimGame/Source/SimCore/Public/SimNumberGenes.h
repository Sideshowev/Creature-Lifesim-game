// Every number a gene can set, and the range it must stay inside.
//
// Each line is: name, kind of gene, where the number lives in FCreatureGenes,
// lowest allowed value, highest allowed value. The starting value of each
// number is its default in FCreatureGenes (SimCreatureGenes.h, SimChemistry.h,
// SimBrain.h), and what each number means is explained there.
//
// The ranges are deliberately narrow where a number keeps the creature alive,
// so that no mix of genes can build a creature that cannot feed itself, and
// wider for looks and temperament. They are starting values for tuning.
//
// Saved genomes store a number's place in this list. Never reorder or remove
// a line: add new ones at the end.
//
// X is for ordinary numbers and XI for whole numbers.

#pragma once

#include <cstdint>

#define SIM_NUMBER_GENES(X, XI) \
	/* Chemistry: food, energy and health */ \
	X(LifespanHours, Chemistry, Chemistry.LifespanHours, 75.0, 88.0) \
	X(DigestPerSecond, Chemistry, Chemistry.DigestPerSecond, 0.7 / 600.0, 1.4 / 600.0) \
	X(BasalEnergyPerSecond, Chemistry, Chemistry.BasalEnergyPerSecond, 0.8 / 2400.0, 1.2 / 2400.0) \
	X(MovingEnergyPerSecond, Body, Chemistry.MovingEnergyPerSecond, 0.7 / 4800.0, 1.4 / 4800.0) \
	X(StarveHealthPerSecond, Chemistry, Chemistry.StarveHealthPerSecond, 0.8 / 14400.0, 1.25 / 14400.0) \
	X(HealPerSecond, Chemistry, Chemistry.HealPerSecond, 0.4 / 3600.0, 1.4 / 3600.0) \
	X(HealMinEnergy, Chemistry, Chemistry.HealMinEnergy, 0.2, 0.4) \
	/* Chemistry: the drives */ \
	X(HungerReserveForNone, Chemistry, Chemistry.HungerReserveForNone, 1.05, 1.35) \
	X(HungerRisePerSecond, Chemistry, Chemistry.HungerRisePerSecond, 0.7 / 60.0, 1.4 / 60.0) \
	X(HungerFallPerSecond, Chemistry, Chemistry.HungerFallPerSecond, 0.7 / 5.0, 1.4 / 5.0) \
	X(TirednessAwakePerSecond, Chemistry, Chemistry.TirednessAwakePerSecond, 0.75 / 2400.0, 1.5 / 2400.0) \
	X(TirednessMovingPerSecond, Chemistry, Chemistry.TirednessMovingPerSecond, 0.75 / 4800.0, 1.5 / 4800.0) \
	X(TirednessRestPerSecond, Chemistry, Chemistry.TirednessRestPerSecond, 0.75 / 3600.0, 1.33 / 3600.0) \
	X(TirednessSleepPerSecond, Chemistry, Chemistry.TirednessSleepPerSecond, 0.85 / 1200.0, 1.33 / 1200.0) \
	X(BedSleepMultiplier, Chemistry, Chemistry.BedSleepMultiplier, 1.2, 1.8) \
	X(ForceSleepAt, Chemistry, Chemistry.ForceSleepAt, 0.9, 0.98) \
	X(PainHalfLifeSeconds, Chemistry, Chemistry.PainHalfLifeSeconds, 14.0, 28.0) \
	X(StarvePainPerSecond, Chemistry, Chemistry.StarvePainPerSecond, 0.7 / 60.0, 1.4 / 60.0) \
	X(BoredomPerSecond, Chemistry, Chemistry.BoredomPerSecond, 0.6 / 600.0, 1.6 / 600.0) \
	X(FearHalfLifeSeconds, Chemistry, Chemistry.FearHalfLifeSeconds, 10.0, 22.0) \
	X(FearPerPain, Chemistry, Chemistry.FearPerPain, 0.3, 0.7) \
	X(FearNearHazardPerSecond, Chemistry, Chemistry.FearNearHazardPerSecond, 0.12, 0.3) \
	X(UrgePerSecond, Chemistry, Chemistry.UrgePerSecond, 0.7 / 1800.0, 1.4 / 1800.0) \
	X(UrgeMinHealth, Chemistry, Chemistry.UrgeMinHealth, 0.6, 0.8) \
	X(UrgeMinEnergy, Chemistry, Chemistry.UrgeMinEnergy, 0.4, 0.6) \
	/* Chemistry: reward and punishment */ \
	X(RewardHalfLifeSeconds, Chemistry, Chemistry.RewardHalfLifeSeconds, 1.5, 2.6) \
	X(PunishmentHalfLifeSeconds, Chemistry, Chemistry.PunishmentHalfLifeSeconds, 1.5, 2.6) \
	X(RewardPerDriveFall, Chemistry, Chemistry.RewardPerDriveFall, 1.5, 2.6) \
	X(RewardMinDrive, Chemistry, Chemistry.RewardMinDrive, 0.15, 0.25) \
	X(PunishmentPerFoodWhenFull, Chemistry, Chemistry.PunishmentPerFoodWhenFull, 1.5, 2.5) \
	/* Chemistry: falling asleep and waking */ \
	X(WakeWhenTirednessBelow, Chemistry, WakeWhenTirednessBelow, 0.06, 0.14) \
	X(WakeWhenPainAbove, Chemistry, WakeWhenPainAbove, 0.4, 0.6) \
	X(SleepNeedsTiredness, Chemistry, SleepNeedsTiredness, 0.15, 0.25) \
	X(RestToSleepSeconds, Chemistry, RestToSleepSeconds, 20.0, 45.0) \
	/* Brain */ \
	XI(SituationCellCount, Brain, Brain.SituationCellCount, 128.0, 200.0) \
	XI(DecisionIntervalSteps, Brain, Brain.DecisionIntervalSteps, 4.0, 6.0) \
	X(LearnRate, Brain, Brain.LearnRate, 0.35, 0.9) \
	X(Competition, Brain, Brain.Competition, 0.07, 0.14) \
	X(MarkHalfLifeSeconds, Brain, Brain.MarkHalfLifeSeconds, 2.2, 4.0) \
	X(MarkKeepOnNewAction, Brain, Brain.MarkKeepOnNewAction, 0.2, 0.4) \
	X(QuickHalfLifeHours, Brain, Brain.QuickHalfLifeHours, 0.7, 1.4) \
	X(SlowHalfLifeHours, Brain, Brain.SlowHalfLifeHours, 30.0, 55.0) \
	X(ConsolidatePerSecond, Brain, Brain.ConsolidatePerSecond, 0.7 / 600.0, 1.4 / 600.0) \
	X(InstinctReplayPerSecond, Brain, Brain.InstinctReplayPerSecond, 0.7 * 0.5 / 28800.0, 1.4 * 0.5 / 28800.0) \
	X(ExploreBase, Brain, Brain.ExploreBase, 0.012, 0.03) \
	X(ExploreWhenBored, Brain, Brain.ExploreWhenBored, 0.12, 0.3) \
	X(ExploreWhenYoung, Brain, Brain.ExploreWhenYoung, 0.06, 0.15) \
	X(ScoreNoise, Brain, Brain.ScoreNoise, 0.012, 0.03) \
	X(DriveThreshold, Brain, Brain.DriveThreshold, 0.15, 0.25) \
	X(BaselineActivity, Brain, Brain.BaselineActivity, 0.4, 0.6) \
	X(NearnessPull, Brain, Brain.NearnessPull, 0.35, 0.65) \
	X(AttentionHoldSeconds, Brain, Brain.AttentionHoldSeconds, 0.7, 1.4) \
	X(UrgentMargin, Brain, Brain.UrgentMargin, 0.35, 0.65) \
	/* Reactions */ \
	X(ScratchReward, Reactions, Reactions.ScratchReward, 0.45, 0.75) \
	X(ScratchBoredomRelief, Reactions, Reactions.ScratchBoredomRelief, 0.03, 0.08) \
	X(SlapPunishment, Reactions, Reactions.SlapPunishment, 0.45, 0.75) \
	X(SlapPain, Reactions, Reactions.SlapPain, 0.1, 0.2) \
	X(PraiseReward, Reactions, Reactions.PraiseReward, 0.12, 0.3) \
	X(ScoldPunishment, Reactions, Reactions.ScoldPunishment, 0.12, 0.3) \
	X(HitPain, Reactions, Reactions.HitPain, 0.14, 0.28) \
	X(PlayBoredomRelief, Reactions, Reactions.PlayBoredomRelief, 0.1, 0.22) \
	X(WanderBoredomRelief, Reactions, Reactions.WanderBoredomRelief, 0.06, 0.15) \
	X(CompanyBoredomReliefPerSecond, Reactions, Reactions.CompanyBoredomReliefPerSecond, 0.7 / 1200.0, 1.4 / 1200.0) \
	/* Senses */ \
	X(SightRange, Senses, Senses.SightRange, 9.0, 16.0) \
	X(SightHalfAngleDegrees, Senses, Senses.SightHalfAngleDegrees, 55.0, 85.0) \
	X(HearingRange, Senses, Senses.HearingRange, 11.0, 20.0) \
	X(SmellThreshold, Senses, Senses.SmellThreshold, 0.03, 0.08) \
	/* Body */ \
	X(Size, Body, Body.Size, 0.35, 1.2) \
	X(WalkSpeed, Body, Body.WalkSpeed, 0.45, 1.6) \
	X(Reach, Body, Body.Reach, 0.3, 0.8) \
	/* Life stages */ \
	X(ChildAtAge, LifeStages, Stages.ChildAtAge, 4.0 / 80.0, 6.5 / 80.0) \
	X(AdultAtAge, LifeStages, Stages.AdultAtAge, 14.0 / 80.0, 20.0 / 80.0) \
	X(OldAtAge, LifeStages, Stages.OldAtAge, 56.0 / 80.0, 66.0 / 80.0) \
	/* Looks */ \
	X(CoatHue, Looks, Looks.CoatHue, 0.0, 1.0) \
	X(CoatRichness, Looks, Looks.CoatRichness, 0.05, 0.6) \
	X(CoatLightness, Looks, Looks.CoatLightness, 0.45, 0.95) \
	X(MarkingHue, Looks, Looks.MarkingHue, 0.0, 1.0) \
	X(MarkingRichness, Looks, Looks.MarkingRichness, 0.1, 0.7) \
	X(MarkingAmount, Looks, Looks.MarkingAmount, 0.0, 0.7) \
	X(EyeHue, Looks, Looks.EyeHue, 0.0, 1.0) \
	X(EarSize, Looks, Looks.EarSize, 0.7, 1.4) \
	X(TailFluff, Looks, Looks.TailFluff, 0.6, 1.5) \
	X(FurLength, Looks, Looks.FurLength, 0.6, 1.5) \
	X(AntennaLength, Looks, Looks.AntennaLength, 0.5, 1.6) \
	X(Build, Looks, Looks.Build, 0.1, 0.9) \
	/* Added after the first list: keep new numbers at the end */ \
	X(AgeingHealthPerSecond, Chemistry, Chemistry.AgeingHealthPerSecond, 0.8 / 12600.0, 1.25 / 12600.0) \
	X(TirednessInDarkBoost, Chemistry, Chemistry.TirednessInDarkBoost, 0.3, 0.7) \
	X(ExploreHoldSeconds, Brain, Brain.ExploreHoldSeconds, 1.0, 2.2) \
	X(FutileActPunishment, Reactions, Reactions.FutileActPunishment, 0.03, 0.08) \
	X(PunishmentPerHurtRise, Chemistry, Chemistry.PunishmentPerHurtRise, 1.5, 2.6) \
	/* Breeding */ \
	X(MateUrgeNeeded, LifeStages, Breeding.MateUrgeNeeded, 0.4, 0.6) \
	X(CarryEggSeconds, LifeStages, Breeding.CarryEggSeconds, 6000.0, 8400.0) \
	X(RestAfterLayingSeconds, LifeStages, Breeding.RestAfterLayingSeconds, 30000.0, 42000.0) \
	X(EggHatchSeconds, LifeStages, Breeding.EggHatchSeconds, 3000.0, 4200.0) \
	X(CarryingEnergyBoost, Chemistry, Chemistry.CarryingEnergyBoost, 0.2, 0.4)

enum class ENumberGene : std::uint16_t
{
#define SIM_NUMBER_GENE_NAME(Name, Kind, Path, Min, Max) Name,
	SIM_NUMBER_GENES(SIM_NUMBER_GENE_NAME, SIM_NUMBER_GENE_NAME)
#undef SIM_NUMBER_GENE_NAME
	Count
};
