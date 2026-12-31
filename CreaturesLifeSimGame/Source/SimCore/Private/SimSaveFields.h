// Every field that a saved world holds, in the order it is saved. The save
// file is written and read by the same lists, so they cannot drift apart.
//
// To add a field to a structure that is saved:
//   1. Add it to that structure's list here, at the END of the list.
//   2. Update the structure's size in the table at the bottom.
// An older save then still loads: the new field keeps its starting value.
//
// Never take a field out of a list, and never move one. If a field is no
// longer used, leave a spare of the same type in its place.
//
// If the new field is an index, a kind or a count, also check it in the
// Finish functions, so that an altered save cannot send the game outside a
// list. Numbers and enums have their own limits, checked for every field.
//
// The sizes are only checked where they are known, on 64-bit Linux with g++
// or clang++. The check is what catches a field that was never listed.

#pragma once

#include "SimWorld.h"

struct FSaveFields
{
	template <typename A>
	static void Of(A& Ar, FVec2& V)
	{
		Ar.All(V.X, V.Y);
	}

	template <typename A>
	static void Of(A& Ar, FAreaSetup& V)
	{
		Ar.All(V.Centre, V.HalfSize, V.Openness, V.Warmth, V.Lamp, V.bSealed, V.FloorHeight, V.RiseEast, V.RiseNorth);
	}

	template <typename A>
	static void Of(A& Ar, FArea& V)
	{
		Ar.All(V.Setup, V.Light, V.Smell, V.bUnsealed);
	}

	template <typename A>
	static void Of(A& Ar, FAreaLink& V)
	{
		Ar.All(V.AreaA, V.AreaB, V.Point, V.HalfWidth, V.bDoorway, V.bAlongY, V.bShut);
	}

	template <typename A>
	static void Of(A& Ar, FObjectType& V)
	{
		Ar.All(V.Kind, V.Radius, V.bLoose, V.Bites, V.FoodPerBite, V.RotSeconds, V.PlayValue, V.TouchPainPerSecond,
			V.TouchHealthPerSecond, V.DangerRange, V.BearsType, V.BearSeconds, V.MaxFruit, V.DropRadius, V.DispensesType,
			V.RefillSeconds, V.GivesAtMost, V.PushesNeeded, V.PushesWithinSeconds, V.bNeedsHand, V.bGate, V.Tool);
	}

	template <typename A>
	static void Of(A& Ar, FWorldObject& V)
	{
		Ar.All(V.Id, V.Type, V.Area, V.Position, V.BitesLeft, V.AgeSeconds, V.TimerSeconds, V.LiveFruit, V.TimesGiven, V.GateLink,
			V.PushesSoFar, V.LastPushStep, V.ParentId, V.CarriedById, V.MovedAtStep, V.bInHand, V.bRemoved);
	}

	template <typename A>
	static void Of(A& Ar, FWorldEgg& V)
	{
		Ar.All(V.ObjectId, V.Genome, V.Sex, V.MotherId, V.FatherId, V.SecondsLeft);
	}

	template <typename A>
	static void Of(A& Ar, FLifeRecord& V)
	{
		Ar.All(V.Id, V.MotherId, V.FatherId, V.Sex, V.HatchedAtSeconds, V.Children, V.bDead, V.DiedAtSeconds, V.AgeHours, V.Cause,
			V.Name);
	}

	template <typename A>
	static void Of(A& Ar, FUtterance& V)
	{
		Ar.All(V.SpeakerId, V.Area, V.Position, V.Words, V.WordCount, V.bBabble, V.bSaidBack, V.bCall, V.bBeacon, V.bCaretakerHeard,
			V.Step, V.Heard);
	}

	template <typename A>
	static void Of(A& Ar, FSensedKind& V)
	{
		Ar.All(V.Nearness, V.ObjectId, V.CreatureId, V.bSmellOnly, V.bTouching, V.bHand, V.Position);
	}

	template <typename A>
	static void Of(A& Ar, FWorldHand& V)
	{
		Ar.All(V.bPresent, V.Area, V.Position, V.CarryingId, V.PointingAtObjectId, V.PointingAtCreatureId, V.MovedAtStep, V.Kit, V.LastPutDownId);
	}

	template <typename A>
	static void Of(A& Ar, FWorldCreature& V)
	{
		Ar.All(V.Id, V.Creature, V.Area, V.Position, V.Facing, V.CarryingId, V.bWalkedLastStep, V.DeadSeconds, V.Sensed, V.BitesEaten,
			V.MetresWalked, V.EggsLaid, V.TimesScratched, V.TimesSlapped, V.HandTouchedAtStep, V.bLastTouchWasSlap,
			V.SpeakWaitSteps, V.SecondsWithoutEnergy, V.bInTrouble, V.WalkedStepsSinceBreath, V.BreathStepsLeft, V.StepsSinceCall,
			V.TimesCalled, V.TimesSpoken, V.CalledUntilStep, V.BeaconUntilStep, V.PointedKind, V.MatePartnerId, V.MateSteps,
			V.EggFatherId, V.FleeFrom, V.FleeKind, V.FleeUntilStep, V.Danger, V.TouchPainPerSecond, V.TouchHealthPerSecond,
			V.bHasCompany, V.ActWaitSteps, V.bHasWanderGoal, V.WanderArea, V.WanderGoal, V.LastSensedStep, V.NewUntilStep,
			V.HurtUntilStep, V.PlayUntilStep, V.PlayWaitUntilStep, V.PlayAgainStep, V.PlaysWithId, V.TimesPlayed, V.TimesCaught,
			V.bChases, V.UpAtStep, V.NearestCame, V.BedUntilStep, V.PartnerId, V.LonelySteps, V.NoUrgeUntilStep);
	}

	template <typename A>
	static void Of(A& Ar, FWorldEvent& V)
	{
		Ar.All(V.Serial, V.Step, V.Type, V.bNotice, V.CreatureId, V.OtherId, V.ObjectId, V.Area, V.Position, V.Value, V.Word);
	}

	template <typename A>
	static void Of(A& Ar, FWorldHourSample& V)
	{
		Ar.All(V.Hour, V.Living, V.Babies, V.Children, V.Adults, V.Old, V.Eggs, V.Food, V.Hatched, V.Starved, V.Hurt, V.DiedOld,
			V.MeanEnergy, V.MeanHealth);
	}

	template <typename A>
	static void Of(A& Ar, FWorldRules& V)
	{
		Ar.All(V.DayLengthSeconds, V.SmellPerSourcePerSecond, V.SmellSpreadPerSecond, V.SmellFadePerSecond, V.SmellNearness,
			V.PlayNeedsBoredom, V.IdlePlayShare, V.BiteSeconds, V.PushSeconds, V.HitSeconds, V.MovingPull, V.NewPull,
			V.NewAfterSeconds, V.NewLastsSeconds, V.HurtPull, V.HurtLastsSeconds, V.DangerPull, V.CompanyRange,
			V.WanderLeaveChance, V.TurnPerSecond, V.FleeSeconds, V.BodyStaysSeconds, V.MateSeconds, V.HandReach,
			V.HandTouchGapSeconds, V.PointPull, V.CallPull, V.CallLastsSeconds, V.TroubleAfterSecondsWithoutEnergy,
			V.TroubleBelowHealth, V.EventsKept, V.HoursKept, V.HandVoiceRange, V.HandHearsRange, V.BeaconRange,
			V.BeaconLastsSeconds, V.PraiseWindowSeconds, V.SpeakSeconds, V.UtteranceStaysSeconds, V.MaxCreatures,
			V.RarerSexLean);
	}

	template <typename A>
	static void Of(A& Ar, FWordTie& V)
	{
		Ar.All(V.Type, V.Index, V.Strength);
	}

	template <typename A>
	static void Of(A& Ar, FWord& V)
	{
		Ar.All(V.Text, V.Ties, V.TimesHeard, V.TimesSaid, V.bWasFirm, V.bCaretakerHeard);
	}

	template <typename A>
	static void Of(A& Ar, FWordRules& V)
	{
		Ar.All(V.TieStep, V.RestTieShare, V.OtherTiesKeep, V.FirmStrength, V.AnswerStrength, V.LooseKeepPerHour, V.FirmKeepPerHour,
			V.ForgetBelow, V.NamedAlreadyShare, V.KindPull, V.ActionNudge, V.NudgeHalfLifeSeconds, V.ActionHeedGain,
			V.KindHeedGain, V.RequestMarkHalfLifeSeconds, V.HeedPerReward, V.HeedLostPerPunishment, V.StandardTouch,
			V.HeedKeepPerHour, V.RequestNeedsNudge, V.DriveNeeded, V.SpeakDriveNeeded);
	}

	template <typename A>
	static void Of(A& Ar, FWordMemory& V)
	{
		Ar.All(V.Count);
		Ar.FirstOf(V.Words, V.Count);
	}

	template <typename A>
	static void Of(A& Ar, FGene& V)
	{
		Ar.All(V.Type, V.Sex, V.SwitchOn, V.Id, V.Drive, V.Kind, V.Action, V.bGood, V.Value, V.Mutability);
	}

	template <typename A>
	static void Of(A& Ar, FGenome& V)
	{
		// Only the genes in use: the rest are blank.
		Ar.All(V.Count);
		Ar.FirstOf(V.Genes, V.Count);
	}

	template <typename A>
	static void Of(A& Ar, FReactionGenes& V)
	{
		Ar.All(V.ScratchReward, V.ScratchBoredomRelief, V.SlapPunishment, V.SlapPain, V.PraiseReward, V.ScoldPunishment, V.HitPain,
			V.WarinessPerPain, V.WarinessTolerated, V.WarinessHalfLifeHours, V.WarinessEasedPerScratch, V.WaryPull,
			V.WeakBelowHealth, V.WeakWalkSlowdown, V.WeakBreathSeconds, V.WeakWalkSecondsAtWorst, V.WeakCallSecondsAtWorst,
			V.FutileActPunishment, V.PlayBoredomRelief, V.WanderBoredomRelief, V.CompanyBoredomReliefPerSecond,
			V.JoyFadesFromHunger);
	}

	template <typename A>
	static void Of(A& Ar, FBreedingGenes& V)
	{
		Ar.All(V.MateUrgeNeeded, V.CarryEggSeconds, V.RestAfterLayingSeconds, V.RecoverNeedsEnergy, V.RecoverWhenFed,
			V.RecoverLostWhenNot, V.RestAtMostTimes, V.ComingOfAgeShare, V.EggHatchSeconds);
	}

	template <typename A>
	static void Of(A& Ar, FSenseGenes& V)
	{
		Ar.All(V.SightRange, V.SightHalfAngleDegrees, V.HearingRange, V.SmellThreshold);
	}

	template <typename A>
	static void Of(A& Ar, FBodyGenes& V)
	{
		Ar.All(V.Size, V.WalkSpeed, V.Reach);
	}

	template <typename A>
	static void Of(A& Ar, FLifeStageGenes& V)
	{
		Ar.All(V.ChildAtAge, V.AdultAtAge, V.OldAtAge);
	}

	template <typename A>
	static void Of(A& Ar, FLooksGenes& V)
	{
		Ar.All(V.CoatHue, V.CoatRichness, V.CoatLightness, V.MarkingHue, V.MarkingRichness, V.MarkingAmount, V.EyeHue, V.EarSize,
			V.TailFluff, V.FurLength, V.AntennaLength, V.Build);
	}

	template <typename A>
	static void Of(A& Ar, FAttentionInstinct& V)
	{
		Ar.All(V.Drive, V.Kind, V.Strength);
	}

	template <typename A>
	static void Of(A& Ar, FInstinctSet& V)
	{
		Ar.All(V.Instincts, V.InstinctCount, V.AttentionPulls, V.AttentionPullCount);
	}

	template <typename A>
	static void Of(A& Ar, FCreatureGenes& V)
	{
		Ar.All(V.Chemistry, V.Brain, V.WakeWhenTirednessBelow, V.WakeWhenPainAbove, V.SleepNeedsTiredness, V.RestToSleepSeconds,
			V.Reactions, V.Senses, V.Body, V.Stages, V.Breeding, V.Looks, V.Instincts);
	}

	template <typename A>
	static void Of(A& Ar, FChemistryGenes& V)
	{
		Ar.All(V.LifespanHours, V.DigestPerSecond, V.BasalEnergyPerSecond, V.MovingEnergyPerSecond, V.StarveHealthPerSecond,
			V.HealPerSecond, V.HealMinEnergy, V.AgeingHealthPerSecond, V.HungerReserveForNone, V.HungerRisePerSecond,
			V.HungerFallPerSecond, V.TirednessAwakePerSecond, V.TirednessMovingPerSecond, V.TirednessRestPerSecond,
			V.TirednessSleepPerSecond, V.BedSleepMultiplier, V.ForceSleepAt, V.TirednessInDarkBoost, V.PainHalfLifeSeconds,
			V.StarvePainPerSecond, V.BoredomPerSecond, V.FearHalfLifeSeconds, V.FearPerPain, V.FearNearHazardPerSecond,
			V.FearOfDreadedPerSecond, V.UrgePerSecond, V.UrgeMinHealth, V.UrgeMinEnergy, V.HungerPangFrom,
			V.HungerPangEverySeconds, V.HungerPangPunishment, V.RewardHalfLifeSeconds, V.PunishmentHalfLifeSeconds,
			V.RewardPerDriveFall, V.RewardMinDrive, V.CarryingEnergyBoost, V.PunishmentPerHurtRise, V.PunishmentPerFoodWhenFull);
	}

	template <typename A>
	static void Of(A& Ar, FChemistry& V)
	{
		Ar.All(V.Genes, V.Levels, V.DrivesAtLastStep, V.PainAtLastStep, V.FoodEatenSinceLastStep, V.ReliefByDrive, V.SecondsSincePang,
			V.PainKeepPerStep, V.FearKeepPerStep, V.RewardKeepPerStep, V.PunishmentKeepPerStep);
	}

	template <typename A>
	static void Of(A& Ar, FBrainGenes& V)
	{
		Ar.All(V.SituationCellCount, V.DecisionIntervalSteps, V.LearnRate, V.Competition, V.MarkHalfLifeSeconds,
			V.MarkKeepOnNewAction, V.QuickHalfLifeHours, V.SlowHalfLifeHours, V.ConsolidatePerSecond, V.InstinctStrength,
			V.InstinctReplayPerSecond, V.ExploreBase, V.ExploreWhenBored, V.ExploreWhenYoung, V.ExploreHoldSeconds, V.ScoreNoise,
			V.StayPull, V.StayHalfLifeSeconds, V.DriveThreshold, V.BaselineActivity, V.NearnessPull, V.AttentionHoldSeconds,
			V.UrgentMargin);
	}

	template <typename A>
	static void Of(A& Ar, FInstinct& V)
	{
		Ar.All(V.Drive, V.Kind, V.Action, V.bGood, V.Strength);
	}

	template <typename A>
	static void Of(A& Ar, FBrainOutput& V)
	{
		Ar.All(V.Action, V.FocusKind, V.bNewDecision, V.bExplored, V.Favourite, V.FavouriteScore, V.RunnerUp, V.RunnerUpScore,
			V.WordNudge, V.StrongestDrive, V.StrongestDriveLevel);
	}

	template <typename A>
	static void Of(A& Ar, FBrain::FCell& V)
	{
		Ar.All(V.Key, V.LastUsedStep, V.bPinned, V.bMarked);
	}

	template <typename A>
	static void Of(A& Ar, FBrain::FStoredInstinct& V)
	{
		Ar.All(V.Key, V.Action, V.Value);
	}

	template <typename A>
	static void Of(A& Ar, FBrain& V)
	{
		// Only the cells in use, and their links: the rest are blank.
		// CellOfKey is worked out again from the cells.
		Ar.All(V.Genes, V.CellCount, V.UsedLimit, V.bAttentionMarked);
		Ar.FirstOf(V.Cells, V.UsedLimit);
		Ar.FirstOf(V.Quick, V.UsedLimit * FBrain::ActionCount);
		Ar.FirstOf(V.Slow, V.UsedLimit * FBrain::ActionCount);
		Ar.FirstOf(V.Mark, V.UsedLimit * FBrain::ActionCount);
		Ar.All(V.AttentionQuick, V.AttentionSlow, V.AttentionMark, V.InstinctCount);
		Ar.FirstOf(V.Instincts, V.InstinctCount);
		Ar.All(V.Output, V.StepNow, V.LastActionIndex, V.DecisionsAtIt, V.StepsUntilDecision, V.ExploreDecisionsLeft, V.ExploreAction,
			V.StepsUntilFade, V.AttentionHoldSteps, V.LastReward, V.LastPunishment, V.MarkKeepPerStep, V.QuickKeepPerSecond,
			V.SlowKeepPerSecond);
	}

	template <typename A>
	static void Of(A& Ar, FSimRandom& V)
	{
		Ar.All(V.State, V.Increment);
	}

	template <typename A>
	static void Of(A& Ar, FCreature& V)
	{
		Ar.All(V.Genes, V.Chemistry, V.Brain, V.Random, V.Genome, V.bHasGenome, V.Sex, V.Stage, V.Maturity, V.OldAge, V.bSleeping,
			V.bDecidedThisStep, V.TiredRestSteps, V.Words, V.WordRules, V.HeardKindPull, V.Wariness, V.Dread, V.HeardActionNudge,
			V.StepsSinceWordFade, V.AskedKind, V.AskedAction, V.Heeding, V.RequestMark, V.RewardSeen, V.PunishmentSeen,
			V.bSpokeOfNeedLast, V.bCarryingEgg, V.EggGenome, V.EggSex, V.CarrySecondsLeft, V.RestSecondsLeft,
			V.RestLongestSecondsLeft);
	}

	template <typename A>
	static void Of(A& Ar, FSnaggle& V)
	{
		Ar.All(V.Id, V.Area, V.Position, V.Facing, V.Doing, V.bWalkedLastStep, V.Hunger, V.Tiredness, V.Fear, V.Trust, V.DenArea, V.Den,
			V.FoodSeen, V.HandTouchedAtStep, V.bLastTouchWasSlap, V.BitesEaten, V.TimesWarned, V.MetresWalked, V.GoalArea, V.Goal,
			V.bToDen, V.FoodId, V.AwayFrom, V.UntilStep, V.CalmUntilStep, V.PlanUntilStep, V.NextBiteStep, V.Random,
			V.Temper, V.TargetId, V.TimesCharged, V.TimesStruck, V.TimesTookEgg, V.NextEggStep, V.GetsUpUntilStep);
	}

	template <typename A>
	static void Of(A& Ar, FWorld& V)
	{
		// Left out: Routes, bRoutesStale and SmellScratch, which are worked out again.
		Ar.All(V.Seed, V.Rules, V.Random, V.StepCount, V.Daylight, V.NextObjectId, V.NextCreatureId, V.StepsUntilSecond, V.EggTypeIndex,
			V.Hand, V.Areas, V.Links, V.Types, V.Objects, V.NewObjects, V.Creatures, V.Eggs, V.Records, V.Utterances, V.SaidBack,
			V.Events, V.NextEventSerial, V.HourSamples, V.ThisHour, V.SecondsThisHour, V.Snaggles, V.bSnagglesOn, V.bSnagglesHarmless);
	}

	// How many values each saved enum has. Reading refuses any other value.
	// An enum that is not here does not compile.
	static constexpr int CountOf(EObjectKind) { return SimTypes::ObjectKindCount; }
	static constexpr int CountOf(EAction) { return SimTypes::ActionCount; }
	static constexpr int CountOf(EDrive) { return SimTypes::DriveCount; }
	static constexpr int CountOf(ESex) { return 2; }
	static constexpr int CountOf(ELifeStage) { return static_cast<int>(ELifeStage::Count); }
	static constexpr int CountOf(EGeneType) { return static_cast<int>(EGeneType::Attention) + 1; }
	static constexpr int CountOf(EGeneSex) { return static_cast<int>(EGeneSex::MaleOnly) + 1; }
	static constexpr int CountOf(EWordMeaning) { return static_cast<int>(EWordMeaning::OwnName) + 1; }
	static constexpr int CountOf(ETool) { return SimWorld::ToolCount; }
	static constexpr int CountOf(ECauseOfDeath) { return static_cast<int>(ECauseOfDeath::Snaggle) + 1; }
	static constexpr int CountOf(ESnaggleDoing) { return static_cast<int>(ESnaggleDoing::Playing) + 1; }
	static constexpr int CountOf(EWorldEvent) { return static_cast<int>(EWorldEvent::SnaggleTookEgg) + 1; }

	// A place in a list of Count things, or -1 for none.
	static bool IsPlaceOrNone(int Value, int Count)
	{
		return Value >= -1 && Value < Count;
	}

	static bool IsPlace(int Value, int Count)
	{
		return Value >= 0 && Value < Count;
	}

	// Called once a structure has been read. Checks the numbers that say
	// where in a list to look or how much of one is in use, and works out
	// what was left out of the save. False if the structure makes no sense.
	template <typename T>
	static bool Finish(T&)
	{
		return true;
	}

	static bool Finish(FWordTie& V)
	{
		switch (V.Type)
		{
		case EWordMeaning::Kind:
			return IsPlace(V.Index, SimTypes::ObjectKindCount);
		case EWordMeaning::Action:
			return IsPlace(V.Index, SimTypes::ActionCount);
		case EWordMeaning::Drive:
			return IsPlace(V.Index, SimTypes::DriveCount);
		default:
			return true;
		}
	}

	static bool Finish(FUtterance& V)
	{
		return V.WordCount >= 0 && V.WordCount <= SimWords::MaxWordsSaidAtOnce;
	}

	static bool Finish(FGene& V)
	{
		return IsPlaceOrNone(V.Drive, SimTypes::DriveCount) && IsPlaceOrNone(V.Kind, SimTypes::ObjectKindCount);
	}

	static bool Finish(FInstinct& V)
	{
		return IsPlaceOrNone(V.Drive, SimTypes::DriveCount) && IsPlaceOrNone(V.Kind, SimTypes::ObjectKindCount);
	}

	static bool Finish(FInstinctSet& V)
	{
		return V.InstinctCount >= 0 && V.InstinctCount <= static_cast<int>(V.Instincts.size())
			&& V.AttentionPullCount >= 0 && V.AttentionPullCount <= static_cast<int>(V.AttentionPulls.size());
	}

	static bool Finish(FBrainGenes& V)
	{
		return V.SituationCellCount >= 0 && V.DecisionIntervalSteps >= 1;
	}

	static bool Finish(FBrainOutput& V)
	{
		return IsPlaceOrNone(V.FocusKind, SimTypes::ObjectKindCount) && IsPlaceOrNone(V.StrongestDrive, SimTypes::DriveCount);
	}

	static bool Finish(FBrain::FStoredInstinct& V)
	{
		return IsPlaceOrNone(V.Key, FBrain::KeyCount) && IsPlace(V.Action, SimTypes::ActionCount);
	}

	static bool Finish(FWorldCreature& V)
	{
		return IsPlaceOrNone(V.PointedKind, SimTypes::ObjectKindCount) && IsPlaceOrNone(V.FleeKind, SimTypes::ObjectKindCount);
	}

	static bool Finish(FGenome& V)
	{
		return V.Count >= 0 && V.Count <= SimGenome::MaxGenes;
	}

	static bool Finish(FWordMemory& V)
	{
		return V.Count >= 0 && V.Count <= SimWords::MaxWords;
	}

	static bool Finish(FBrain& V)
	{
		if (V.CellCount < 0 || V.CellCount > FBrain::MaxCells || V.UsedLimit < 0 || V.UsedLimit > V.CellCount
			|| V.InstinctCount < 0 || V.InstinctCount > SimBrain::MaxInstincts
			|| !IsPlaceOrNone(V.LastActionIndex, SimTypes::ActionCount) || !IsPlace(V.ExploreAction, SimTypes::ActionCount))
		{
			return false;
		}
		V.CellOfKey.fill(-1);
		for (int Cell = 0; Cell < V.UsedLimit; ++Cell)
		{
			const int Key = V.Cells[static_cast<std::size_t>(Cell)].Key;
			if (!IsPlaceOrNone(Key, FBrain::KeyCount))
			{
				return false;
			}
			if (Key >= 0)
			{
				V.CellOfKey[static_cast<std::size_t>(Key)] = static_cast<std::int16_t>(Cell);
			}
		}
		return true;
	}

	static bool Finish(FWorld& V)
	{
		V.bRoutesStale = true;
		const int AreaCount = V.GetAreaCount();
		const int LinkCount = V.GetLinkCount();
		const int TypeCount = V.GetObjectTypeCount();
		const int RecordCount = V.GetRecordCount();

		for (const FAreaLink& Join : V.Links)
		{
			if (!IsPlace(Join.AreaA, AreaCount) || !IsPlace(Join.AreaB, AreaCount))
			{
				return false;
			}
		}
		for (const FObjectType& Type : V.Types)
		{
			if (!IsPlaceOrNone(Type.BearsType, TypeCount) || !IsPlaceOrNone(Type.DispensesType, TypeCount))
			{
				return false;
			}
		}
		const auto IsGoodObject = [&](const FWorldObject& Object) {
			return IsPlace(Object.Type, TypeCount) && IsPlace(Object.Area, AreaCount) && IsPlaceOrNone(Object.GateLink, LinkCount)
				&& (!V.GetObjectType(Object.Type).bGate || Object.GateLink >= 0) && Object.Id >= 0 && Object.Id < V.NextObjectId;
		};
		for (const FWorldObject& Object : V.Objects)
		{
			if (!IsGoodObject(Object))
			{
				return false;
			}
		}
		for (const FWorldObject& Object : V.NewObjects)
		{
			if (!IsGoodObject(Object))
			{
				return false;
			}
		}
		for (const FWorldCreature& Body : V.Creatures)
		{
			if (!IsPlace(Body.Id, RecordCount) || !IsPlace(Body.Area, AreaCount) || !IsPlaceOrNone(Body.WanderArea, AreaCount))
			{
				return false;
			}
		}
		for (std::size_t Index = 0; Index < V.Snaggles.size(); ++Index)
		{
			const FSnaggle& Snaggle = V.Snaggles[Index];
			if (Snaggle.Id != static_cast<int>(Index) || !IsPlace(Snaggle.Area, AreaCount) || !IsPlace(Snaggle.DenArea, AreaCount)
				|| !IsPlace(Snaggle.GoalArea, AreaCount) || Snaggle.FoodSeen.size() != static_cast<std::size_t>(AreaCount))
			{
				return false;
			}
		}
		// A creature's id is its place in the records.
		return V.NextCreatureId == RecordCount && IsPlaceOrNone(V.EggTypeIndex, TypeCount)
			&& (!V.Hand.bPresent || IsPlace(V.Hand.Area, AreaCount));
	}

	// The size of every structure above when its list was last brought up to
	// date. If one of these fails, a field was added or taken out: follow the
	// steps at the top of this file.
#if defined(__linux__) && defined(__x86_64__)
#define SIM_SAVE_SIZE(Type, Bytes) \
	static_assert(sizeof(Type) == (Bytes), "A saved structure has changed. See the top of SimSaveFields.h.")
	SIM_SAVE_SIZE(FVec2, 16);
	SIM_SAVE_SIZE(FAreaSetup, 88);
	SIM_SAVE_SIZE(FArea, 136);
	SIM_SAVE_SIZE(FAreaLink, 40);
	SIM_SAVE_SIZE(FObjectType, 144);
	SIM_SAVE_SIZE(FWorldObject, 104);
	SIM_SAVE_SIZE(FWorldEgg, 8232);
	SIM_SAVE_SIZE(FLifeRecord, 80);
	SIM_SAVE_SIZE(FUtterance, 104);
	SIM_SAVE_SIZE(FSensedKind, 40);
	SIM_SAVE_SIZE(FWorldHand, 56);
	SIM_SAVE_SIZE(FWorldCreature, 110848);
	SIM_SAVE_SIZE(FWorldEvent, 80);
	SIM_SAVE_SIZE(FWorldHourSample, 64);
	SIM_SAVE_SIZE(FWorldRules, 320);
	SIM_SAVE_SIZE(FWordTie, 16);
	SIM_SAVE_SIZE(FWord, 128);
	SIM_SAVE_SIZE(FWordRules, 176);
	SIM_SAVE_SIZE(FWordMemory, 6152);
	SIM_SAVE_SIZE(FGene, 32);
	SIM_SAVE_SIZE(FGenome, 8200);
	SIM_SAVE_SIZE(FReactionGenes, 176);
	SIM_SAVE_SIZE(FBreedingGenes, 72);
	SIM_SAVE_SIZE(FSenseGenes, 32);
	SIM_SAVE_SIZE(FBodyGenes, 24);
	SIM_SAVE_SIZE(FLifeStageGenes, 24);
	SIM_SAVE_SIZE(FLooksGenes, 96);
	SIM_SAVE_SIZE(FAttentionInstinct, 16);
	SIM_SAVE_SIZE(FInstinctSet, 1040);
	SIM_SAVE_SIZE(FCreatureGenes, 1976);
	SIM_SAVE_SIZE(FChemistryGenes, 304);
	SIM_SAVE_SIZE(FChemistry, 552);
	SIM_SAVE_SIZE(FBrainGenes, 176);
	SIM_SAVE_SIZE(FInstinct, 24);
	SIM_SAVE_SIZE(FBrainOutput, 64);
	SIM_SAVE_SIZE(FBrain::FCell, 24);
	SIM_SAVE_SIZE(FBrain::FStoredInstinct, 16);
	SIM_SAVE_SIZE(FBrain, 83432);
	SIM_SAVE_SIZE(FSimRandom, 16);
	SIM_SAVE_SIZE(FCreature, 109424);
	SIM_SAVE_SIZE(FSnaggle, 288);
	SIM_SAVE_SIZE(FWorld, 896);
#undef SIM_SAVE_SIZE
#endif
};
