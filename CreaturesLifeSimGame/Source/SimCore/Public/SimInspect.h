// Readings: what the inspection views and the caretaker's tools show
// (scope doc, Step 11 and Step 10).
//
// Each function reads the world and fills in a plain record. Nothing here
// changes the world. Which of these a player may see, and when, is the
// game's choice: the caretaker's tools are found one at a time, and the full
// views sit behind a developer mode.

#pragma once

#include "SimApi.h"
#include "SimWorld.h"

#include <array>

// The creature card: who it is and how it is doing.
// With a health scanner the caretaker sees Health and AgeHours, with a drive
// scanner the Drives, and with the family log the parents and children.
struct FCreatureCard
{
	int Id = SimWorld::NoCreature;
	std::array<char, 24> Name{};
	ESex Sex = ESex::Female;
	ELifeStage Stage = ELifeStage::Baby;
	bool bDead = false;
	double AgeHours = 0.0;
	double Health = 0.0;
	double Energy = 0.0;
	std::array<double, SimTypes::DriveCount> Drives{};
	bool bAsleep = false;
	bool bCarryingEgg = false;
	bool bReadyToMate = false;
	bool bInTrouble = false;
	int MotherId = SimWorld::NoCreature;
	int FatherId = SimWorld::NoCreature;
	int Children = 0;
	int WordsKnown = 0;              // Words it has pinned down.
	double Heeding = 0.0;            // How readily it follows requests, 0 to 1.
	double Weakness = 0.0;           // 0 while its health is good, rising to 1 as it runs out. It shows in how it moves.
	bool bCatchingBreath = false;    // A weak creature that has stopped to get its breath back.
	int Area = SimWorld::NoArea;
	FVec2 Position;
	EAction Action = EAction::Rest;
	int FocusKind = -1;              // An EObjectKind, or -1.
};

// What the caretaker sees of a creature (scope doc, Step 10). From the start:
// its name, life stage and sex, where it is, and how many words the
// caretaker has heard it say. Each tool found adds a part, and the part's
// flag says whether it is filled in.
struct FCaretakerCard
{
	int Id = SimWorld::NoCreature;
	std::array<char, 24> Name{};
	ESex Sex = ESex::Female;
	ELifeStage Stage = ELifeStage::Baby;
	bool bDead = false;
	int Area = SimWorld::NoArea;
	FVec2 Position;
	int WordsHeard = 0;

	bool bHasHealth = false;         // With the health scanner.
	double Health = 0.0;
	double AgeHours = 0.0;

	bool bHasDrives = false;         // With the drive scanner.
	std::array<double, SimTypes::DriveCount> Drives{};

	bool bHasFamily = false;         // With the family log.
	int MotherId = SimWorld::NoCreature;
	int FatherId = SimWorld::NoCreature;
	int Children = 0;

	bool bHasWords = false;          // With the word log.
	int WordsKnown = 0;
};

// One line of the word list: a word, what it is tied to, and how firmly.
struct FWordLine
{
	FWordText Text{};
	EWordMeaning Meaning = EWordMeaning::None;
	int Index = -1;                  // Which kind, action or drive.
	double Strength = 0.0;
	bool bFirm = false;
	int TimesHeard = 0;
	int TimesSaid = 0;
};

// One line of the decision log: what it attended to, what it felt, whether a
// word nudged it, and why that action won.
struct FDecisionLine
{
	EAction Action = EAction::Rest;
	int FocusKind = -1;
	int StrongestDrive = -1;         // An EDrive, or -1 if nothing pressed.
	double StrongestDriveLevel = 0.0;
	bool bRandomTry = false;         // It tried something to see what would happen.
	EAction Favourite = EAction::Rest;   // What its links favoured.
	double FavouriteScore = 0.0;
	EAction RunnerUp = EAction::Rest;
	double RunnerUpScore = 0.0;
	double WordNudge = 0.0;          // How much a word it had just heard added to the favourite.
};

// One line of the genome view: a gene beside the same gene in its parents.
struct FGeneLine
{
	FGene Gene;                      // Its own gene. Gene.Value is the number, or how strong the instinct is.
	const char* Name = "";           // What a number gene sets. Empty for an instinct or an attention gene.
	double Low = 0.0;                // The range the number may take.
	double High = 0.0;
	bool bHasMother = false;         // A parent's gene is known only while the parent's body is in the world.
	bool bHasFather = false;
	double Mother = 0.0;
	double Father = 0.0;
};

// The area view.
struct FAreaView
{
	double Light = 0.0;
	double Warmth = 0.0;
	std::array<double, SimWorld::SmellCount> Smell{};
	int Fruit = 0;
	int Food = 0;
	int Eggs = 0;
	int Creatures = 0;               // Living.
};

namespace SimInspect
{
	// Each returns false, and leaves Out alone, if there is no such creature or area.
	SIMCORE_API bool ReadCard(const FWorld& World, int CreatureId, FCreatureCard& Out);
	SIMCORE_API bool ReadDecision(const FWorld& World, int CreatureId, FDecisionLine& Out);
	SIMCORE_API bool ReadArea(const FWorld& World, int Area, FAreaView& Out);

	// Every gene it has, in order. Returns how many were written, at most Max. 0 for a creature made without a genome.
	SIMCORE_API int ReadGenome(const FWorld& World, int CreatureId, FGeneLine* Out, int Max);

	// Its brain's situation cells. Returns how many were written, at most Max.
	SIMCORE_API int ReadBrain(const FWorld& World, int CreatureId, FBrainCellView* Out, int Max);

	// A decision as one plain line, such as "Hunger 0.62, looking at Fruit:
	// Eat (1.24), over Wander (0.31)". Returns its length, cut to fit Size.
	SIMCORE_API int WriteDecision(const FDecisionLine& Line, char* Out, int Size);

	// Its words, the best known first. Returns how many were written, at most Max.
	SIMCORE_API int ReadWords(const FWorld& World, int CreatureId, FWordLine* Out, int Max);

	// One chemical of one creature, for the chemistry graph. -1 if there is no such creature.
	SIMCORE_API double ReadChemical(const FWorld& World, int CreatureId, EChemical Chemical);

	// The caretaker's view: what the kit found so far lets the caretaker see.
	SIMCORE_API bool ReadCaretakerCard(const FWorld& World, int CreatureId, FCaretakerCard& Out);

	// The words the caretaker has heard it say, in the order it learned
	// them. Needs no tool. Returns how many were written, at most Max.
	SIMCORE_API int ReadWordsHeard(const FWorld& World, int CreatureId, FWordText* Out, int Max);

	// The same readings as above, for the caretaker. Each needs its tool:
	// the word log, the brain scanner, the chem scanner. Without it they
	// return -1, false and -1.
	SIMCORE_API int ReadCaretakerWords(const FWorld& World, int CreatureId, FWordLine* Out, int Max);
	SIMCORE_API bool ReadCaretakerDecision(const FWorld& World, int CreatureId, FDecisionLine& Out);
	SIMCORE_API double ReadCaretakerChemical(const FWorld& World, int CreatureId, EChemical Chemical);

	SIMCORE_API const char* NameOf(ETool Tool);
	SIMCORE_API const char* NameOf(EWorldEvent Event);
	SIMCORE_API const char* NameOf(ECauseOfDeath Cause);
	SIMCORE_API const char* NameOf(ELifeStage Stage);
	SIMCORE_API const char* NameOf(EWordMeaning Meaning);
}
