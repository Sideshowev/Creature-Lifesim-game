// Words (scope doc, Step 7: Language).
//
// A creature comes with no dictionary. When it hears a word, the word is tied
// a little to three things at once: the kind of object it is attending to,
// the action it is doing, and its strongest drive. Whichever of the three
// keeps turning up with the word wins, and the other ties fade. So a word
// takes several repeats in different moments to pin down.
//
// A word heard while the hand scratches becomes a word of praise, and one
// heard while it slaps a word of scolding. The creature's own name is a word
// too.
//
// No word is a command. A word the creature knows nudges it: toward looking
// at a kind of thing, or toward an action.
//
// The numbers are starting values for tuning.

#pragma once

#include "SimApi.h"

#include <array>
#include <cstdint>

namespace SimWords
{
	constexpr int MaxWordLength = 15;      // Letters. Longer words are cut.
	constexpr int MaxWords = 48;           // A creature's whole vocabulary.
	constexpr int MaxTies = 6;             // Meanings one word can be trying out at once.
	constexpr int MaxWordsSaidAtOnce = 3;
}

// One word: lower-case letters, ending in a zero.
using FWordText = std::array<char, SimWords::MaxWordLength + 1>;

enum class EWordMeaning : std::uint8_t
{
	None,
	Kind,      // A kind of object. Index is an EObjectKind.
	Action,    // An action. Index is an EAction.
	Drive,     // A feeling. Index is an EDrive.
	Praise,
	Scold,
	OwnName
};

struct FWordTie
{
	EWordMeaning Type = EWordMeaning::None;
	std::int8_t Index = -1;
	double Strength = 0.0;                 // 0 to 1.
};

struct FWord
{
	FWordText Text{};
	std::array<FWordTie, SimWords::MaxTies> Ties{};
	std::int32_t TimesHeard = 0;
	std::int32_t TimesSaid = 0;
	bool bWasFirm = false;                 // It has tied firmly at some time, so the creature has said it back.
	bool bCaretakerHeard = false;          // The caretaker has heard the creature say it.
};

struct FWordRules
{
	// Each hearing moves a tie that fits the moment this share of the way to
	// full strength. Nine clear repeats in one sitting make a word firm, or
	// ten spread over two hours, since a tie fades a little between lessons.
	double TieStep = 0.08;

	// Resting is the least of the things a creature does, and it is what a
	// creature is usually doing while it is shown something. So a word is
	// tied to resting only this share as fast as to anything else. Otherwise
	// every word taught to a creature standing still would half mean "rest".
	double RestTieShare = 0.5;

	// Each hearing leaves this share of every tie that does not fit the moment.
	//
	// A word that has been pinned down is the exception. Heard when the
	// moment does not fit its meaning, it is a request and not a lesson,
	// and it teaches nothing: a known word is mostly said when the creature
	// is not looking at the thing or doing the act, because that is when a
	// caretaker has a use for it. Such a word is given a new meaning only
	// by showing: the hand points at something else while the word is said.
	double OtherTiesKeep = 0.8;

	// A word is firm, and its meaning settled, at this strength.
	double FirmStrength = 0.5;

	// A creature answers to a word, a little, from this strength up.
	double AnswerStrength = 0.25;

	// Ties fade when a word is neither heard nor said. A firm word lasts far longer.
	double LooseKeepPerHour = 0.9;
	double FirmKeepPerHour = 0.995;

	// A tie weaker than this is dropped, and a word with no ties is forgotten.
	double ForgetBelow = 0.02;

	// A thing, an act or a feeling that it already has a firm word for takes
	// a new word only this share as fast: it has a name already. So "pull",
	// said while a creature that knows "toy" pulls a toy, comes to mean
	// pulling and not the toy. A second word for one thing can still be
	// learned. It takes about twice the lessons.
	double NamedAlreadyShare = 0.5;

	// How hard a known word pulls, at full strength.
	double KindPull = 1.0;                 // Added to the pull of that kind of thing, like nearness.
	double ActionNudge = 0.4;              // Added to that action's score.
	double NudgeHalfLifeSeconds = 2.0;     // How long a heard word goes on nudging.

	// Following requests (see FCreature::GetHeeding). A creature that has
	// been rewarded after doing what a word asked follows words more
	// readily. Its readiness runs from 0 to 1 and multiplies the nudges
	// above by up to these amounts more.
	//
	// A word is a request only if the creature was not already doing the
	// act, or looking at the thing, when it heard it. A word said over what
	// it is doing anyway is naming, as in a lesson, and asks nothing. About
	// ten rewarded requests bring a creature halfway to full readiness.
	double ActionHeedGain = 2.0;           // At full readiness an action word nudges three times as hard.
	double KindHeedGain = 0.5;
	double RequestMarkHalfLifeSeconds = 3.0;   // How long after following a request a reward still counts for it.
	double HeedPerReward = 0.08;           // Of the way to full readiness, for a reward as big as one scratch.
	double HeedLostPerPunishment = 0.25;   // Of its readiness, for a punishment as big as one slap.
	double StandardTouch = 0.6;            // The size of one scratch or one slap.
	double HeedKeepPerHour = 0.998;        // It fades very slowly when nothing is asked of it.
	double RequestNeedsNudge = 0.05;       // A nudge weaker than this is no longer a request.

	// A feeling is tied to a word only when it is at least this strong.
	double DriveNeeded = 0.4;

	// A creature says its word for a need, or babbles, when the need is this strong.
	double SpeakDriveNeeded = 0.5;
};

// What the creature was attending to, doing and feeling when it heard a word.
struct FHearingContext
{
	int FocusKind = -1;                    // An EObjectKind, or -1.
	int Action = -1;                       // An EAction, or -1.
	int Drive = -1;                        // Its strongest drive, if strong enough, or -1.
	bool bPraised = false;                 // The hand has just scratched it.
	bool bScolded = false;                 // The hand has just slapped it.
	bool bOwnName = false;                 // The word is the name it was given.
	bool bShown = false;                   // The hand is pointing at the thing it is looking at: this is a lesson.
	double LearnScale = 1.0;               // Babies learn fastest.
};

struct FHeardResult
{
	int WordIndex = -1;                    // -1 if it was not a word, or there was no room.
	bool bBecameFirm = false;              // It tied firmly for the first time: the creature says it back.
	EWordMeaning Meaning = EWordMeaning::None;   // What the word means to it now, if anything yet.
	int Index = -1;
	double Strength = 0.0;
};

struct FSaveFields;

class SIMCORE_API FWordMemory
{
public:
	// Hears one word in one moment.
	FHeardResult Hear(const char* Text, const FHearingContext& Context, const FWordRules& Rules);

	// The fading of an hour, or part of one.
	void Fade(double Hours, const FWordRules& Rules);

	int GetWordCount() const;
	const FWord& GetWord(int Index) const;

	// The word it knows that this is, allowing one small slip. -1 if none.
	int FindWord(const char* Text) const;

	// What a word means to it: its strongest tie. False if it has none.
	bool BestMeaning(int WordIndex, EWordMeaning& OutType, int& OutIndex, double& OutStrength) const;

	// Its firm word for a meaning: the one it has heard most. -1 if it has none.
	int WordFor(EWordMeaning Type, int Index, const FWordRules& Rules) const;

	void NoteSaid(int WordIndex);
	void NoteCaretakerHeard(int WordIndex);

private:
	friend struct FSaveFields;             // Lists every field for the save file.

	std::array<FWord, SimWords::MaxWords> Words{};
	int Count = 0;
};

namespace SimWords
{
	// Turns typed text into a word: letters only, lower case, cut to length.
	// False if nothing is left.
	SIMCORE_API bool MakeWord(const char* Text, FWordText& Out);

	// Splits typed text into words at spaces and anything else that is not a
	// letter. Returns how many words it found, at most Max.
	SIMCORE_API int SplitWords(const char* Text, FWordText* Out, int Max);

	// The same word, or one small typing slip apart: one letter wrong,
	// missing or extra, or two neighbours swapped. Short words must match
	// exactly, because one letter is too much of a short word.
	SIMCORE_API bool SameWord(const FWordText& A, const FWordText& B);
	SIMCORE_API bool SameExactly(const FWordText& A, const FWordText& B);

	SIMCORE_API int Length(const FWordText& Word);
}
