#include "SimBrain.h"

#include "SimClock.h"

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

	double KeepOver(double Seconds, double HalfLifeSeconds)
	{
		if (!(HalfLifeSeconds > 0.0))
		{
			return 0.0;
		}
		return std::pow(0.5, Seconds / HalfLifeSeconds);
	}

	// Marks weaker than this count as gone.
	constexpr double MarkFloor = 1e-4;
}

FBrain::FBrain()
	: FBrain(FBrainGenes())
{
}

FBrain::FBrain(const FBrainGenes& InGenes)
	: Genes(InGenes)
{
	CellOfKey.fill(-1);
	CellCount = Genes.SituationCellCount;
	if (CellCount < 1)
	{
		CellCount = 1;
	}
	if (CellCount > MaxCells)
	{
		CellCount = MaxCells;
	}
	if (Genes.DecisionIntervalSteps < 1)
	{
		Genes.DecisionIntervalSteps = 1;
	}

	MarkKeepPerStep = KeepOver(FSimClock::StepSeconds, Genes.MarkHalfLifeSeconds);
	QuickKeepPerSecond = KeepOver(1.0, Genes.QuickHalfLifeHours * 3600.0);
	SlowKeepPerSecond = KeepOver(1.0, Genes.SlowHalfLifeHours * 3600.0);
	StepsUntilFade = FSimClock::StepsPerSecond;
}

const FBrainGenes& FBrain::GetGenes() const
{
	return Genes;
}

void FBrain::SetGenes(const FBrainGenes& InGenes)
{
	const int BornCellCount = Genes.SituationCellCount;
	Genes = InGenes;
	Genes.SituationCellCount = BornCellCount;
	if (Genes.DecisionIntervalSteps < 1)
	{
		Genes.DecisionIntervalSteps = 1;
	}
	MarkKeepPerStep = KeepOver(FSimClock::StepSeconds, Genes.MarkHalfLifeSeconds);
	QuickKeepPerSecond = KeepOver(1.0, Genes.QuickHalfLifeHours * 3600.0);
	SlowKeepPerSecond = KeepOver(1.0, Genes.SlowHalfLifeHours * 3600.0);
}

const FBrainOutput& FBrain::GetOutput() const
{
	return Output;
}

int FBrain::MakeKey(int Drive, int Kind)
{
	// Drive slot 0 is "whatever it feels". Kind slot 0 is "whatever it attends to".
	const int DriveSlot = (Drive >= 0 && Drive < DriveCount) ? Drive + 1 : 0;
	const int KindSlot = (Kind >= 0 && Kind < KindCount) ? Kind + 1 : 0;
	return DriveSlot * (KindCount + 1) + KindSlot;
}

int FBrain::FindCell(int Key) const
{
	if (Key < 0 || Key >= KeyCount)
	{
		return -1;
	}
	return CellOfKey[Idx(Key)];
}

int FBrain::ReadCells(FBrainCellView* Out, int Max) const
{
	if (Out == nullptr)
	{
		return 0;
	}
	std::int64_t LastDecision = -1;
	for (int Cell = 0; Cell < UsedLimit; ++Cell)
	{
		const FCell& Here = Cells[Idx(Cell)];
		LastDecision = Here.Key >= 0 && Here.LastUsedStep > LastDecision ? Here.LastUsedStep : LastDecision;
	}
	int Written = 0;
	for (int Cell = 0; Cell < UsedLimit && Written < Max; ++Cell)
	{
		const FCell& Here = Cells[Idx(Cell)];
		if (Here.Key < 0)
		{
			continue;
		}
		FBrainCellView View;
		View.Drive = Here.Key / (KindCount + 1) - 1;
		View.Kind = Here.Key % (KindCount + 1) - 1;
		View.bLit = LastDecision >= 0 && Here.LastUsedStep == LastDecision;
		View.bInborn = Here.bPinned;
		for (int Action = 0; Action < ActionCount; ++Action)
		{
			View.Links[Idx(Action)] = Quick[Idx(Cell * ActionCount + Action)] + Slow[Idx(Cell * ActionCount + Action)];
		}
		Out[Written++] = View;
	}
	return Written;
}

void FBrain::FreeCell(int Cell)
{
	const int OldKey = Cells[Idx(Cell)].Key;
	if (OldKey >= 0 && OldKey < KeyCount)
	{
		CellOfKey[Idx(OldKey)] = -1;
	}
	Cells[Idx(Cell)] = FCell();
	for (int Action = 0; Action < ActionCount; ++Action)
	{
		const std::size_t Link = Idx(Cell * ActionCount + Action);
		Quick[Link] = 0.0;
		Slow[Link] = 0.0;
		Mark[Link] = 0.0;
	}
}

int FBrain::FindOrMakeCell(int Key)
{
	if (Key < 0 || Key >= KeyCount)
	{
		return -1;
	}
	const int Existing = FindCell(Key);
	if (Existing >= 0)
	{
		return Existing;
	}

	// An unused cell if there is one.
	for (int Cell = 0; Cell < CellCount; ++Cell)
	{
		if (Cells[Idx(Cell)].Key < 0)
		{
			Cells[Idx(Cell)].Key = Key;
			CellOfKey[Idx(Key)] = static_cast<std::int16_t>(Cell);
			if (UsedLimit < Cell + 1)
			{
				UsedLimit = Cell + 1;
			}
			return Cell;
		}
	}

	// Otherwise free the least useful cell: the weakest links, then the longest unused.
	// Cells that hold an instinct, or that are lit right now, are never freed.
	int Best = -1;
	double BestStrength = 0.0;
	for (int Cell = 0; Cell < CellCount; ++Cell)
	{
		const FCell& Candidate = Cells[Idx(Cell)];
		if (Candidate.bPinned || Candidate.LastUsedStep == StepNow)
		{
			continue;
		}
		double Strength = 0.0;
		for (int Action = 0; Action < ActionCount; ++Action)
		{
			const std::size_t Link = Idx(Cell * ActionCount + Action);
			Strength += std::fabs(Quick[Link] + Slow[Link]);
		}
		const bool bBetter = Best < 0
			|| Strength < BestStrength
			|| (Strength == BestStrength && Candidate.LastUsedStep < Cells[Idx(Best)].LastUsedStep);
		if (bBetter)
		{
			Best = Cell;
			BestStrength = Strength;
		}
	}
	if (Best < 0)
	{
		return -1; // No room.
	}
	FreeCell(Best);
	Cells[Idx(Best)].Key = Key;
	CellOfKey[Idx(Key)] = static_cast<std::int16_t>(Best);
	return Best;
}

bool FBrain::AddInstinct(const FInstinct& Instinct)
{
	const int Action = static_cast<int>(Instinct.Action);
	if (Action < 0 || Action >= ActionCount || InstinctCount >= SimBrain::MaxInstincts)
	{
		return false;
	}

	const int Key = MakeKey(Instinct.Drive, Instinct.Kind);
	const int Cell = FindOrMakeCell(Key);
	if (Cell < 0)
	{
		return false;
	}
	Cells[Idx(Cell)].bPinned = true;

	const double Strength = Instinct.Strength < 0.0 ? Genes.InstinctStrength : Clamp(Instinct.Strength, 0.0, 1.0);
	const double Value = Instinct.bGood ? Strength : -Strength;
	const std::size_t Link = Idx(Cell * ActionCount + Action);
	Slow[Link] = Clamp(Slow[Link] + Value, -1.0, 1.0);

	FStoredInstinct& Stored = Instincts[Idx(InstinctCount)];
	Stored.Key = Key;
	Stored.Action = Action;
	Stored.Value = Value;
	++InstinctCount;
	return true;
}

void FBrain::AddAttentionInstinct(EDrive Drive, EObjectKind Kind, double Strength)
{
	const int DriveIndex = static_cast<int>(Drive);
	const int KindIndex = static_cast<int>(Kind);
	if (DriveIndex < 0 || DriveIndex >= DriveCount || KindIndex < 0 || KindIndex >= KindCount)
	{
		return;
	}
	const std::size_t Link = Idx(DriveIndex * KindCount + KindIndex);
	AttentionSlow[Link] = Clamp(AttentionSlow[Link] + Strength, -1.0, 1.0);
}

void FBrain::Learn(double Signal, const std::array<double, SimTypes::DriveCount>& Relief,
	const std::array<bool, SimTypes::ObjectKindCount>& bFrightening)
{
	// Fear and pain fall when a creature gets away from what frightened it.
	const double FrightRelief = Relief[Idx(static_cast<int>(EDrive::Fear))] + Relief[Idx(static_cast<int>(EDrive::Pain))];
	double OtherRelief = 0.0;
	for (int Drive = 0; Drive < DriveCount; ++Drive)
	{
		if (Drive != static_cast<int>(EDrive::Fear) && Drive != static_cast<int>(EDrive::Pain))
		{
			OtherRelief += Relief[Idx(Drive)];
		}
	}

	for (int Cell = 0; Cell < UsedLimit; ++Cell)
	{
		// Only links marked as just used can learn.
		if (Cells[Idx(Cell)].Key < 0 || !Cells[Idx(Cell)].bMarked)
		{
			continue;
		}

		// Relief from a drive teaches the cells that drive is part of. A cell
		// for the focus alone, "whenever I look at this, whatever I feel",
		// learns from any relief but one: relief from fear or pain teaches it
		// only if the thing is what frightened the creature. When it taught
		// every such cell, a creature that ran from a hazard while it was
		// still looking at fruit learned to run from fruit for good. One stood
		// in a corner bored for two hours, running from the fruit beside it.
		//
		// Reward and punishment from outside (a scratch, a slap, praise, a
		// hurt, an act that fails) teach what to do with the thing attended
		// to. They do not reach the cells for a feeling alone, "whenever I
		// feel this, whatever I am looking at". Those hold what a creature is
		// born knowing to do about a need, and learn only from that need
		// being met. When they learned from the hand too, a few scratches
		// that happened to land while a creature wandered taught it to
		// wander whenever it was hungry, and it starved beside its food.
		const int CellDrive = Cells[Idx(Cell)].Key / (KindCount + 1) - 1;
		const int CellKind = Cells[Idx(Cell)].Key % (KindCount + 1) - 1;
		const bool bFeelingAlone = CellDrive >= 0 && CellKind < 0;
		const double ReliefHere = CellDrive >= 0 ? Relief[Idx(CellDrive)]
			: OtherRelief + (CellKind >= 0 && bFrightening[Idx(CellKind)] ? FrightRelief : 0.0);
		const double Amount = Genes.LearnRate * ((bFeelingAlone ? 0.0 : Signal) + ReliefHere);
		if (Amount == 0.0)
		{
			continue;
		}

		double GainTotal = 0.0;
		std::array<double, ActionCount> Gain{};
		for (int Action = 0; Action < ActionCount; ++Action)
		{
			const std::size_t Link = Idx(Cell * ActionCount + Action);
			if (Mark[Link] < MarkFloor)
			{
				continue;
			}
			const double Change = Amount * Mark[Link];
			Quick[Link] = Clamp(Quick[Link] + Change, -1.0, 1.0);
			if (Change > 0.0)
			{
				Gain[Idx(Action)] = Change;
				GainTotal += Change;
			}
		}

		// A rewarded action pushes its rivals in the same situation back toward nothing.
		// Without this, every action tried just before a reward would creep up together.
		if (GainTotal > 0.0 && ActionCount > 1)
		{
			for (int Action = 0; Action < ActionCount; ++Action)
			{
				const std::size_t Link = Idx(Cell * ActionCount + Action);
				if (Quick[Link] > 0.0)
				{
					const double Push = Genes.Competition * (GainTotal - Gain[Idx(Action)]) / (ActionCount - 1);
					Quick[Link] = Quick[Link] > Push ? Quick[Link] - Push : 0.0;
				}
			}
		}
	}

	// The links that steered attention learn from good outcomes only: relief of
	// their own drive, and reward. Punishment teaches a creature what not to do
	// with a thing, never to stop looking at it. If it did, a hungry creature
	// that was hurt or disappointed near food would learn to look away from
	// food, and the hungrier it grew the less it would look.
	const double GoodSignal = Signal > 0.0 ? Signal : 0.0;
	for (int Link = 0; bAttentionMarked && Link < DriveCount * KindCount; ++Link)
	{
		if (AttentionMark[Idx(Link)] >= MarkFloor)
		{
			const double Amount = Genes.LearnRate * (GoodSignal + Relief[Idx(Link / KindCount)]);
			AttentionQuick[Idx(Link)] = Clamp(AttentionQuick[Idx(Link)] + Amount * AttentionMark[Idx(Link)], -1.0, 1.0);
		}
	}
}

void FBrain::FadeMarks()
{
	for (int Cell = 0; Cell < UsedLimit; ++Cell)
	{
		if (Cells[Idx(Cell)].Key < 0 || !Cells[Idx(Cell)].bMarked)
		{
			continue;
		}
		// A mark too faint to count is cleared, and a cell with no marks left is skipped from then on.
		bool bAnyLeft = false;
		for (int Action = 0; Action < ActionCount; ++Action)
		{
			double& LinkMark = Mark[Idx(Cell * ActionCount + Action)];
			if (LinkMark > 0.0)
			{
				LinkMark *= MarkKeepPerStep;
				if (LinkMark < MarkFloor)
				{
					LinkMark = 0.0;
				}
				else
				{
					bAnyLeft = true;
				}
			}
		}
		Cells[Idx(Cell)].bMarked = bAnyLeft;
	}

	if (bAttentionMarked)
	{
		bool bAnyLeft = false;
		for (int Link = 0; Link < DriveCount * KindCount; ++Link)
		{
			double& LinkMark = AttentionMark[Idx(Link)];
			if (LinkMark > 0.0)
			{
				LinkMark *= MarkKeepPerStep;
				if (LinkMark < MarkFloor)
				{
					LinkMark = 0.0;
				}
				else
				{
					bAnyLeft = true;
				}
			}
		}
		bAttentionMarked = bAnyLeft;
	}
}

void FBrain::FadeLinksOneSecond(bool bSleeping)
{
	// In sleep, part of each quick lesson settles into the slow part, which lasts.
	const double Settle = bSleeping ? Clamp(Genes.ConsolidatePerSecond, 0.0, 1.0) : 0.0;

	for (int Cell = 0; Cell < UsedLimit; ++Cell)
	{
		if (Cells[Idx(Cell)].Key < 0)
		{
			continue;
		}
		for (int Action = 0; Action < ActionCount; ++Action)
		{
			const std::size_t Link = Idx(Cell * ActionCount + Action);
			Quick[Link] *= QuickKeepPerSecond;
			Slow[Link] *= SlowKeepPerSecond;
			const double Moved = Quick[Link] * Settle;
			Quick[Link] -= Moved;
			Slow[Link] = Clamp(Slow[Link] + Moved, -1.0, 1.0);
		}
	}

	for (int Link = 0; Link < DriveCount * KindCount; ++Link)
	{
		AttentionQuick[Idx(Link)] *= QuickKeepPerSecond;
		AttentionSlow[Idx(Link)] *= SlowKeepPerSecond;
		const double Moved = AttentionQuick[Idx(Link)] * Settle;
		AttentionQuick[Idx(Link)] -= Moved;
		AttentionSlow[Idx(Link)] = Clamp(AttentionSlow[Idx(Link)] + Moved, -1.0, 1.0);
	}

	// Instincts replay faintly during sleep, which stops them fading.
	// The replay is far weaker than real experience, so experience can still overturn one.
	if (bSleeping)
	{
		for (int Index = 0; Index < InstinctCount; ++Index)
		{
			const FStoredInstinct& Stored = Instincts[Idx(Index)];
			const int Cell = FindCell(Stored.Key);
			if (Cell < 0)
			{
				continue;
			}
			double& Link = Slow[Idx(Cell * ActionCount + Stored.Action)];
			if (Stored.Value > 0.0 && Link < Stored.Value)
			{
				Link += Genes.InstinctReplayPerSecond;
				if (Link > Stored.Value)
				{
					Link = Stored.Value;
				}
			}
			else if (Stored.Value < 0.0 && Link > Stored.Value)
			{
				Link -= Genes.InstinctReplayPerSecond;
				if (Link < Stored.Value)
				{
					Link = Stored.Value;
				}
			}
		}
	}
}

void FBrain::ChooseFocus(const FBrainInputs& Inputs)
{
	int Best = SimBrain::NoFocus;
	double BestPull = 0.0;
	double CurrentPull = 0.0;
	bool bCurrentSensed = false;

	for (int Kind = 0; Kind < KindCount; ++Kind)
	{
		const double Nearness = Clamp(Inputs.Nearness[Idx(Kind)], 0.0, 1.0);
		if (!(Nearness > 0.0))
		{
			continue; // Cannot be sensed, so it cannot be attended to.
		}

		double Pull = Genes.NearnessPull * Nearness + Inputs.ExtraPull[Idx(Kind)] + Inputs.AttentionNudge[Idx(Kind)];
		for (int Drive = 0; Drive < DriveCount; ++Drive)
		{
			const std::size_t Link = Idx(Drive * KindCount + Kind);
			Pull += Clamp(Inputs.Drives[Idx(Drive)], 0.0, 1.0) * (AttentionQuick[Link] + AttentionSlow[Link]);
		}

		if (Best == SimBrain::NoFocus || Pull > BestPull)
		{
			Best = Kind;
			BestPull = Pull;
		}
		if (Kind == Output.FocusKind)
		{
			bCurrentSensed = true;
			CurrentPull = Pull;
		}
	}

	// Attention holds for a moment, unless something pulls much harder.
	const bool bHolding = bCurrentSensed && AttentionHoldSteps > 0 && !(BestPull > CurrentPull + Genes.UrgentMargin);
	if (bHolding || Best == Output.FocusKind)
	{
		return;
	}

	Output.FocusKind = Best;
	AttentionHoldSteps = static_cast<int>(Genes.AttentionHoldSeconds * FSimClock::StepsPerSecond);
}

void FBrain::Decide(const FBrainInputs& Inputs, FSimRandom& Random)
{
	ChooseFocus(Inputs);
	const int Focus = Output.FocusKind;

	// Light the situation cells that match this moment.
	std::array<int, MaxLit> LitCell{};
	std::array<double, MaxLit> LitActivity{};
	int LitCount = 0;

	const auto Light = [&](int Drive, int Kind, double Activity)
	{
		const int Cell = FindOrMakeCell(MakeKey(Drive, Kind));
		if (Cell < 0)
		{
			return;
		}
		Cells[Idx(Cell)].LastUsedStep = StepNow;
		LitCell[Idx(LitCount)] = Cell;
		LitActivity[Idx(LitCount)] = Activity;
		++LitCount;
	};

	double Boredom = 0.0;
	for (int Drive = 0; Drive < DriveCount; ++Drive)
	{
		const double Level = Clamp(Inputs.Drives[Idx(Drive)], 0.0, 1.0);
		if (Drive == static_cast<int>(EDrive::Boredom))
		{
			Boredom = Level;
		}
		if (Level < Genes.DriveThreshold)
		{
			continue;
		}
		Light(Drive, SimBrain::AnyKind, Level);
		if (Focus != SimBrain::NoFocus)
		{
			Light(Drive, Focus, Level);
			// Mark the link that steered attention here.
			double& AttMark = AttentionMark[Idx(Drive * KindCount + Focus)];
			if (AttMark < Level)
			{
				AttMark = Level;
			}
			bAttentionMarked = true;
		}
	}
	if (Focus != SimBrain::NoFocus)
	{
		Light(SimBrain::NoDrive, Focus, Genes.BaselineActivity);
	}

	// It leans toward keeping on with what it chose, less and less as time goes
	// by, so that near ties do not have it change its mind at every decision.
	double StayPull = 0.0;
	if (LastActionIndex >= 0 && !Output.bExplored && Genes.StayHalfLifeSeconds > 0.0)
	{
		const double SecondsAtIt = static_cast<double>(DecisionsAtIt) * Genes.DecisionIntervalSteps / FSimClock::StepsPerSecond;
		StayPull = Genes.StayPull * std::exp2(-SecondsAtIt / Genes.StayHalfLifeSeconds);
	}

	// Each action adds up its links from the lit cells.
	// The random numbers are always drawn, so the sequence stays in step.
	int BestAction = 0;
	double BestScore = 0.0;
	int SecondAction = 0;
	double SecondScore = 0.0;
	for (int Action = 0; Action < ActionCount; ++Action)
	{
		double Score = Inputs.ActionNudge[Idx(Action)] + Genes.ScoreNoise * Random.NextUnit() + (Action == LastActionIndex ? StayPull : 0.0);
		for (int Lit = 0; Lit < LitCount; ++Lit)
		{
			const std::size_t Link = Idx(LitCell[Idx(Lit)] * ActionCount + Action);
			Score += LitActivity[Idx(Lit)] * (Quick[Link] + Slow[Link]);
		}
		if (Action == 0 || Score > BestScore)
		{
			SecondAction = BestAction;
			SecondScore = BestScore;
			BestAction = Action;
			BestScore = Score;
		}
		else if (Action == 1 || Score > SecondScore)
		{
			SecondAction = Action;
			SecondScore = Score;
		}
	}

	// For the decision log: what its links favoured, and what it felt most.
	Output.Favourite = static_cast<EAction>(BestAction);
	Output.FavouriteScore = BestScore;
	Output.RunnerUp = static_cast<EAction>(SecondAction);
	Output.RunnerUpScore = SecondScore;
	Output.WordNudge = Inputs.ActionNudge[Idx(BestAction)];
	Output.StrongestDrive = -1;
	Output.StrongestDriveLevel = 0.0;
	for (int Drive = 0; Drive < DriveCount; ++Drive)
	{
		const double Level = Clamp(Inputs.Drives[Idx(Drive)], 0.0, 1.0);
		if (Level >= Genes.DriveThreshold && Level > Output.StrongestDriveLevel)
		{
			Output.StrongestDrive = Drive;
			Output.StrongestDriveLevel = Level;
		}
	}

	// Sometimes it tries something at random, more often when bored or young.
	// ExploreChance is the share of its time spent on random tries. A try is
	// kept up for a moment, so that it can come to something: a bite, a push.
	const double ExploreChance = Genes.ExploreBase
		+ Genes.ExploreWhenBored * Boredom
		+ Genes.ExploreWhenYoung * (1.0 - Clamp(Inputs.Maturity, 0.0, 1.0));
	int HoldDecisions = static_cast<int>(std::lround(Genes.ExploreHoldSeconds * FSimClock::StepsPerSecond / Genes.DecisionIntervalSteps));
	if (HoldDecisions < 1)
	{
		HoldDecisions = 1;
	}
	const bool bStartTry = Random.NextChance(ExploreChance / HoldDecisions);
	const int RandomAction = Random.NextInt(ActionCount);
	bool bExplore = false;
	if (ExploreDecisionsLeft > 0)
	{
		--ExploreDecisionsLeft;
		BestAction = ExploreAction;
		bExplore = true;
	}
	else if (bStartTry)
	{
		ExploreAction = RandomAction;
		ExploreDecisionsLeft = HoldDecisions - 1;
		BestAction = RandomAction;
		bExplore = true;
	}

	// Switching to another action dims the older marks, so a reward that follows
	// goes mostly to what the creature is doing now and less to what it did before.
	if (LastActionIndex >= 0 && BestAction != LastActionIndex)
	{
		const double Keep = Clamp(Genes.MarkKeepOnNewAction, 0.0, 1.0);
		for (int Cell = 0; Cell < UsedLimit; ++Cell)
		{
			if (Cells[Idx(Cell)].Key < 0 || !Cells[Idx(Cell)].bMarked)
			{
				continue;
			}
			for (int Action = 0; Action < ActionCount; ++Action)
			{
				Mark[Idx(Cell * ActionCount + Action)] *= Keep;
			}
		}
	}
	DecisionsAtIt = BestAction == LastActionIndex ? DecisionsAtIt + 1 : 1;
	LastActionIndex = BestAction;

	// Mark the links that led to this action.
	for (int Lit = 0; Lit < LitCount; ++Lit)
	{
		double& LinkMark = Mark[Idx(LitCell[Idx(Lit)] * ActionCount + BestAction)];
		if (LinkMark < LitActivity[Idx(Lit)])
		{
			LinkMark = LitActivity[Idx(Lit)];
		}
		Cells[Idx(LitCell[Idx(Lit)])].bMarked = true;
	}

	Output.Action = static_cast<EAction>(BestAction);
	Output.bExplored = bExplore;
	Output.bNewDecision = true;
}

const FBrainOutput& FBrain::Step(const FBrainInputs& Inputs, FSimRandom& Random)
{
	++StepNow;
	Output.bNewDecision = false;

	// Learning follows reward or punishment arriving, not its level, so one
	// scratch teaches one lesson however long the chemical takes to fade.
	const double Reward = Clamp(Inputs.Reward, 0.0, 1.0);
	const double Punishment = Clamp(Inputs.Punishment, 0.0, 1.0);
	std::array<double, DriveCount> Relief{};
	double ReliefTotal = 0.0;
	for (int Drive = 0; Drive < DriveCount; ++Drive)
	{
		Relief[Idx(Drive)] = Clamp(Inputs.DriveRelief[Idx(Drive)], 0.0, 1.0);
		ReliefTotal += Relief[Idx(Drive)];
	}
	// What is left of the new reward once relief is taken out came from somewhere else.
	double Signal = 0.0;
	if (Reward - LastReward > ReliefTotal)
	{
		Signal += Reward - LastReward - ReliefTotal;
	}
	if (Punishment > LastPunishment)
	{
		Signal -= Punishment - LastPunishment;
	}
	LastReward = Reward;
	LastPunishment = Punishment;
	if (Signal != 0.0 || ReliefTotal > 0.0)
	{
		Learn(Signal, Relief, Inputs.bFrightening);
	}

	FadeMarks();

	if (--StepsUntilFade <= 0)
	{
		StepsUntilFade = FSimClock::StepsPerSecond;
		FadeLinksOneSecond(Inputs.bSleeping);
	}

	if (AttentionHoldSteps > 0)
	{
		--AttentionHoldSteps;
	}

	if (Inputs.bSleeping)
	{
		// No decisions in sleep. It decides at once on waking.
		Output.Action = EAction::Sleep;
		Output.bExplored = false;
		StepsUntilDecision = 0;
		ExploreDecisionsLeft = 0;
		DecisionsAtIt = 0;
		return Output;
	}

	if (--StepsUntilDecision <= 0)
	{
		StepsUntilDecision = Genes.DecisionIntervalSteps;
		Decide(Inputs, Random);
	}
	return Output;
}

double FBrain::GetLink(int Drive, int Kind, EAction Action) const
{
	const int ActionIndex = static_cast<int>(Action);
	const int Cell = FindCell(MakeKey(Drive, Kind));
	if (Cell < 0 || ActionIndex < 0 || ActionIndex >= ActionCount)
	{
		return 0.0;
	}
	const std::size_t Link = Idx(Cell * ActionCount + ActionIndex);
	return Quick[Link] + Slow[Link];
}

double FBrain::GetAttentionLink(EDrive Drive, EObjectKind Kind) const
{
	const int DriveIndex = static_cast<int>(Drive);
	const int KindIndex = static_cast<int>(Kind);
	if (DriveIndex < 0 || DriveIndex >= DriveCount || KindIndex < 0 || KindIndex >= KindCount)
	{
		return 0.0;
	}
	const std::size_t Link = Idx(DriveIndex * KindCount + KindIndex);
	return AttentionQuick[Link] + AttentionSlow[Link];
}

int FBrain::GetUsedCellCount() const
{
	int Used = 0;
	for (int Cell = 0; Cell < CellCount; ++Cell)
	{
		if (Cells[Idx(Cell)].Key >= 0)
		{
			++Used;
		}
	}
	return Used;
}

void SimBrain::AddStarterInstincts(FBrain& Brain)
{
	const auto Add = [&Brain](int Drive, int Kind, EAction Action, bool bGood)
	{
		FInstinct Instinct;
		Instinct.Drive = Drive;
		Instinct.Kind = Kind;
		Instinct.Action = Action;
		Instinct.bGood = bGood;
		Brain.AddInstinct(Instinct);
	};
	const auto D = [](EDrive Drive) { return static_cast<int>(Drive); };
	const auto K = [](EObjectKind Kind) { return static_cast<int>(Kind); };

	Add(D(EDrive::Hunger), K(EObjectKind::Food), EAction::Eat, true);
	Add(D(EDrive::Hunger), K(EObjectKind::Fruit), EAction::Eat, true);
	Add(D(EDrive::Tiredness), K(EObjectKind::Bed), EAction::Sleep, true);
	Add(D(EDrive::Tiredness), AnyKind, EAction::Rest, true);
	Add(D(EDrive::Boredom), K(EObjectKind::Toy), EAction::Push, true);
	Add(D(EDrive::Fear), AnyKind, EAction::Run, true);
	Add(D(EDrive::Pain), K(EObjectKind::Hazard), EAction::Run, true);
	Add(NoDrive, K(EObjectKind::Hazard), EAction::Come, false);
	Add(NoDrive, K(EObjectKind::Hand), EAction::Come, true);

	// A hungry hatchling is born with its attention pulled toward food and fruit.
	Brain.AddAttentionInstinct(EDrive::Hunger, EObjectKind::Food, Brain.GetGenes().InstinctStrength);
	Brain.AddAttentionInstinct(EDrive::Hunger, EObjectKind::Fruit, Brain.GetGenes().InstinctStrength);
}
