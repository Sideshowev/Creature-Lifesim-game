// Readings: what the inspection views and the caretaker's tools show
// (scope doc, Step 11 and Step 10).
//
// Each function reads the world and fills in a plain record. Nothing here
// changes the world. Which of these a player may see, and when, is the
// game's choice: the caretaker's tools are found one at a time, and the full
// views sit behind a developer mode.

#pragma once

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
	bool ReadCard(const FWorld& World, int CreatureId, FCreatureCard& Out);
	bool ReadDecision(const FWorld& World, int CreatureId, FDecisionLine& Out);
	bool ReadArea(const FWorld& World, int Area, FAreaView& Out);

	// Its words, the best known first. Returns how many were written, at most Max.
	int ReadWords(const FWorld& World, int CreatureId, FWordLine* Out, int Max);

	// One chemical of one creature, for the chemistry graph. -1 if there is no such creature.
	double ReadChemical(const FWorld& World, int CreatureId, EChemical Chemical);

	// The caretaker's view: what the kit found so far lets the caretaker see.
	bool ReadCaretakerCard(const FWorld& World, int CreatureId, FCaretakerCard& Out);

	// The words the caretaker has heard it say, in the order it learned
	// them. Needs no tool. Returns how many were written, at most Max.
	int ReadWordsHeard(const FWorld& World, int CreatureId, FWordText* Out, int Max);

	// The same readings as above, for the caretaker. Each needs its tool:
	// the word log, the brain scanner, the chem scanner. Without it they
	// return -1, false and -1.
	int ReadCaretakerWords(const FWorld& World, int CreatureId, FWordLine* Out, int Max);
	bool ReadCaretakerDecision(const FWorld& World, int CreatureId, FDecisionLine& Out);
	double ReadCaretakerChemical(const FWorld& World, int CreatureId, EChemical Chemical);

	const char* NameOf(ETool Tool);
	const char* NameOf(EWorldEvent Event);
	const char* NameOf(ECauseOfDeath Cause);
	const char* NameOf(ELifeStage Stage);
	const char* NameOf(EWordMeaning Meaning);
}
