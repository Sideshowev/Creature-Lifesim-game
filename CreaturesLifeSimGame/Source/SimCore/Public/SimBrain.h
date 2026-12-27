// A creature's brain (scope doc, Step 5: Brain and learning).
//
// A small network that turns what a creature feels and notices into one
// action, and changes itself whenever reward or punishment arrives. Nothing in
// it is scripted: a creature does what its own links tell it to.
//
// Each decision:
//   1. Attention settles on one kind of object (the focus).
//   2. The situation cells that match this moment light up. A cell stands for
//      things that are true together, such as "hungry while looking at fruit".
//   3. Each action adds up its links from the lit cells. The strongest wins.
//      Sometimes the creature tries an action at random instead.
//   4. The links that led to the action are marked as just used.
// Reward strengthens marked links and punishment weakens them.
//
// Not here yet: words (Step 7) and touch. Words will reach the brain through
// AttentionNudge and ActionNudge, so they nudge and never command.
//
// The numbers in FBrainGenes are starting values for tuning.

#pragma once

#include "SimApi.h"
#include "SimRandom.h"
#include "SimTypes.h"

#include <array>
#include <cstdint>

namespace SimBrain
{
	constexpr int NoDrive = -1;   // "Whatever it feels"
	constexpr int AnyKind = -1;   // "Whatever it attends to"
	constexpr int NoFocus = -1;   // Nothing can be sensed
	constexpr int MaxSituationCells = 256;
	constexpr int MaxInstincts = 32;
}

// The sizes and speeds of one creature's brain. Filled from its genome.
struct FBrainGenes
{
	int SituationCellCount = 160;          // Room for this many situations. At most MaxSituationCells.
	int DecisionIntervalSteps = 5;         // Decides four times a second.

	double LearnRate = 0.5;                // How far one reward or punishment moves a marked link.
	double Competition = 0.1;              // How much a rewarded action pushes down its rivals in the same situation.
	double MarkHalfLifeSeconds = 3.0;      // How long links stay marked after an action.
	double MarkKeepOnNewAction = 0.3;      // Share of the older marks left when the creature switches to another action.

	double QuickHalfLifeHours = 1.0;       // The quick part of a link fades in hours.
	double SlowHalfLifeHours = 40.0;       // The slow part lasts for much of a life.
	double ConsolidatePerSecond = 1.0 / 600.0; // Share of the quick part that settles into the slow part each second of sleep.

	double InstinctStrength = 0.5;
	double InstinctReplayPerSecond = 0.5 / 28800.0; // Sleep slowly restores a faded instinct.

	double ExploreBase = 0.02;             // Chance that a decision is a random action.
	double ExploreWhenBored = 0.2;         // Added at full boredom.
	double ExploreWhenYoung = 0.1;         // Added for a hatchling, falling to nothing in an adult.
	double ExploreHoldSeconds = 1.5;       // It keeps a random try up this long, so the try can come to something.
	double ScoreNoise = 0.02;              // Breaks ties between equal actions.

	double StayPull = 0.05;                // Leans this much toward keeping on with what it has just chosen...
	double StayHalfLifeSeconds = 2.0;      // ...and half as much after each of these.

	double DriveThreshold = 0.2;           // A drive below this does not light any cell.
	double BaselineActivity = 0.5;         // Activity of the cell for the focus alone.

	double NearnessPull = 0.5;             // Attention pull of a thing right beside the creature.
	double AttentionHoldSeconds = 1.0;     // Attention holds this long, so it does not flicker.
	double UrgentMargin = 0.5;             // A pull this much stronger takes attention at once.
};

// A lesson the creature is born knowing.
struct FInstinct
{
	int Drive = SimBrain::NoDrive;         // An EDrive, or NoDrive.
	int Kind = SimBrain::AnyKind;          // An EObjectKind, or AnyKind.
	EAction Action = EAction::Rest;
	bool bGood = true;                     // Doing it is good, or bad.
	double Strength = -1.0;                // How strong the lesson is, 0 to 1. Below zero means FBrainGenes::InstinctStrength.
};

// What the brain is given each step. Everything is 0 to 1 unless noted.
struct FBrainInputs
{
	std::array<double, SimTypes::DriveCount> Drives{};

	// For each kind of object: 0 if it cannot be sensed, up to 1 when it is right beside the creature.
	std::array<double, SimTypes::ObjectKindCount> Nearness{};

	// Extra pull on attention from the senses: moving, new, making a sound,
	// pointed at by the hand, or having just hurt the creature. Can be above 1.
	std::array<double, SimTypes::ObjectKindCount> ExtraPull{};

	// Nudges from words the creature knows.
	std::array<double, SimTypes::ObjectKindCount> AttentionNudge{};
	std::array<double, SimTypes::ActionCount> ActionNudge{};

	// The reward and punishment chemicals.
	double Reward = 0.0;
	double Punishment = 0.0;

	// How much of this step's new reward came from each drive falling. Relief
	// from a drive teaches only the situations that drive is part of, and the
	// ones no drive is part of (for fear and pain, see bFrightening). Reward
	// from anywhere else (a scratch, a word of praise) and all punishment
	// teach every link that was just used.
	// Left at zero, all reward counts as coming from somewhere else.
	std::array<double, SimTypes::DriveCount> DriveRelief{};

	// The kinds of thing that frighten this creature. Getting over a fright
	// teaches it about these, and not about whatever else it was looking at.
	std::array<bool, SimTypes::ObjectKindCount> bFrightening{};

	// 0 for a hatchling, 1 for an adult.
	double Maturity = 1.0;

	// A sleeping brain makes no decisions. It settles the day's lessons instead.
	bool bSleeping = false;
};

struct FBrainOutput
{
	EAction Action = EAction::Rest;
	int FocusKind = SimBrain::NoFocus;     // An EObjectKind, or NoFocus.
	bool bNewDecision = false;             // True on the steps where the brain decided.
	bool bExplored = false;                // The last decision was a random try.

	// Why the last decision came out as it did, for the decision log
	// (scope doc, Step 11). None of this feeds back into the brain.
	EAction Favourite = EAction::Rest;     // What its links favoured most. The same as Action unless it tried something at random.
	double FavouriteScore = 0.0;
	EAction RunnerUp = EAction::Rest;      // What came second.
	double RunnerUpScore = 0.0;
	double WordNudge = 0.0;                // How much of the favourite's score came from a word it had just heard.
	int StrongestDrive = -1;               // The drive it felt most, if any was strong enough to matter. An EDrive, or -1.
	double StrongestDriveLevel = 0.0;
};

// One situation cell, for the brain view (scope doc, Step 11).
struct FBrainCellView
{
	int Drive = SimBrain::NoDrive;         // The situation it stands for: feeling this...
	int Kind = SimBrain::AnyKind;          // ...and attending to that.
	bool bLit = false;                     // It took part in the last decision.
	bool bInborn = false;                  // It holds a lesson the creature was born with.
	std::array<double, SimTypes::ActionCount> Links{};   // How strongly it speaks for or against each action.
};

struct FSaveFields;

class SIMCORE_API FBrain
{
public:
	FBrain();
	explicit FBrain(const FBrainGenes& InGenes);

	const FBrainGenes& GetGenes() const;

	// Changes the brain's speeds when the creature grows into a new stage of
	// life. The number of situation cells is fixed at birth and stays as it is.
	void SetGenes(const FBrainGenes& InGenes);

	// Wires in a lesson before birth. Returns false if there is no room left.
	bool AddInstinct(const FInstinct& Instinct);

	// Wires in a pull of attention, such as toward food when hungry.
	void AddAttentionInstinct(EDrive Drive, EObjectKind Kind, double Strength);

	// Runs one simulation step. Random numbers come only from Random.
	const FBrainOutput& Step(const FBrainInputs& Inputs, FSimRandom& Random);

	const FBrainOutput& GetOutput() const;

	// For tests and the inspection tools.
	// The strength of one link: quick part plus slow part. 0 if the situation has no cell.
	double GetLink(int Drive, int Kind, EAction Action) const;
	double GetAttentionLink(EDrive Drive, EObjectKind Kind) const;
	int GetUsedCellCount() const;

	// The cells in use, in the order they were made. Returns how many were written, at most Max.
	int ReadCells(FBrainCellView* Out, int Max) const;

private:
	friend struct FSaveFields;             // Lists every field for the save file.

	static constexpr int ActionCount = SimTypes::ActionCount;
	static constexpr int KindCount = SimTypes::ObjectKindCount;
	static constexpr int DriveCount = SimTypes::DriveCount;
	static constexpr int MaxCells = SimBrain::MaxSituationCells;
	static constexpr int MaxLit = DriveCount * 2 + 1;
	static constexpr int KeyCount = (DriveCount + 1) * (KindCount + 1);

	struct FCell
	{
		int Key = -1;                      // Which situation this cell stands for. -1 when unused.
		std::int64_t LastUsedStep = -1;
		bool bPinned = false;              // Holds an instinct, so it is never freed.
		bool bMarked = false;              // Some of its links are marked as just used.
	};

	struct FStoredInstinct
	{
		int Key = -1;
		int Action = 0;
		double Value = 0.0;
	};

	static int MakeKey(int Drive, int Kind);
	int FindCell(int Key) const;
	int FindOrMakeCell(int Key);
	void FreeCell(int Cell);

	void Learn(double Signal, const std::array<double, SimTypes::DriveCount>& Relief,
		const std::array<bool, SimTypes::ObjectKindCount>& bFrightening);
	void FadeMarks();
	void FadeLinksOneSecond(bool bSleeping);
	void ChooseFocus(const FBrainInputs& Inputs);
	void Decide(const FBrainInputs& Inputs, FSimRandom& Random);

	FBrainGenes Genes;
	int CellCount = 0;
	int UsedLimit = 0;                     // Every cell in use sits below this place.
	bool bAttentionMarked = false;         // Some attention links are marked as just used.

	std::array<FCell, MaxCells> Cells{};
	std::array<std::int16_t, KeyCount> CellOfKey{};   // Which cell stands for each situation. -1 when none does.
	std::array<double, MaxCells * ActionCount> Quick{};
	std::array<double, MaxCells * ActionCount> Slow{};
	std::array<double, MaxCells * ActionCount> Mark{};

	// Learned pulls of attention: from each drive to each kind of object.
	std::array<double, DriveCount * KindCount> AttentionQuick{};
	std::array<double, DriveCount * KindCount> AttentionSlow{};
	std::array<double, DriveCount * KindCount> AttentionMark{};

	std::array<FStoredInstinct, SimBrain::MaxInstincts> Instincts{};
	int InstinctCount = 0;

	FBrainOutput Output;
	std::int64_t StepNow = 0;
	int LastActionIndex = -1;
	int DecisionsAtIt = 0;                 // Decisions in a row that came out as that action.
	int StepsUntilDecision = 0;
	int ExploreDecisionsLeft = 0;          // Decisions for which it still keeps up its random try.
	int ExploreAction = 0;
	int StepsUntilFade = 0;
	int AttentionHoldSteps = 0;
	double LastReward = 0.0;
	double LastPunishment = 0.0;

	double MarkKeepPerStep = 1.0;
	double QuickKeepPerSecond = 1.0;
	double SlowKeepPerSecond = 1.0;
};

namespace SimBrain
{
	// The nine instincts of a starter hatchling (scope doc, Step 6), and its
	// born pull of attention toward food and fruit when hungry.
	SIMCORE_API void AddStarterInstincts(FBrain& Brain);
}
