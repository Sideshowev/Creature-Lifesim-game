#include "SimWords.h"

#include "SimTypes.h"

#include <cmath>
#include <cstddef>

namespace
{
	std::size_t Idx(int Value)
	{
		return static_cast<std::size_t>(Value);
	}

	constexpr int ShortestWordThatMaySlip = 5;
	constexpr double SaidStep = 0.02;

	// How many small slips lie between two words, counted up to 2.
	int Slips(const FWordText& A, const FWordText& B)
	{
		const int LengthA = SimWords::Length(A);
		const int LengthB = SimWords::Length(B);
		if (LengthA - LengthB > 1 || LengthB - LengthA > 1)
		{
			return 2;
		}
		// Edit distance with swaps of neighbours, on words of at most 15 letters.
		std::array<std::array<int, SimWords::MaxWordLength + 1>, SimWords::MaxWordLength + 1> Cost{};
		for (int Row = 0; Row <= LengthA; ++Row)
		{
			Cost[Idx(Row)][0] = Row;
		}
		for (int Column = 0; Column <= LengthB; ++Column)
		{
			Cost[0][Idx(Column)] = Column;
		}
		for (int Row = 1; Row <= LengthA; ++Row)
		{
			for (int Column = 1; Column <= LengthB; ++Column)
			{
				const int Change = A[Idx(Row - 1)] == B[Idx(Column - 1)] ? 0 : 1;
				int Best = Cost[Idx(Row - 1)][Idx(Column - 1)] + Change;
				if (Cost[Idx(Row - 1)][Idx(Column)] + 1 < Best)
				{
					Best = Cost[Idx(Row - 1)][Idx(Column)] + 1;
				}
				if (Cost[Idx(Row)][Idx(Column - 1)] + 1 < Best)
				{
					Best = Cost[Idx(Row)][Idx(Column - 1)] + 1;
				}
				if (Row > 1 && Column > 1 && A[Idx(Row - 1)] == B[Idx(Column - 2)] && A[Idx(Row - 2)] == B[Idx(Column - 1)]
					&& Cost[Idx(Row - 2)][Idx(Column - 2)] + 1 < Best)
				{
					Best = Cost[Idx(Row - 2)][Idx(Column - 2)] + 1;
				}
				Cost[Idx(Row)][Idx(Column)] = Best;
			}
		}
		const int Total = Cost[Idx(LengthA)][Idx(LengthB)];
		return Total > 2 ? 2 : Total;
	}

	double Strongest(const FWord& Word, int* OutTie = nullptr)
	{
		double Best = 0.0;
		int BestTie = -1;
		for (int Tie = 0; Tie < SimWords::MaxTies; ++Tie)
		{
			const FWordTie& Entry = Word.Ties[Idx(Tie)];
			if (Entry.Type != EWordMeaning::None && Entry.Strength > Best)
			{
				Best = Entry.Strength;
				BestTie = Tie;
			}
		}
		if (OutTie != nullptr)
		{
			*OutTie = BestTie;
		}
		return Best;
	}

	// Strengthens the tie to one meaning, making room for it if need be.
	void Strengthen(FWord& Word, EWordMeaning Type, int Index, double Step)
	{
		int Free = -1;
		int Weakest = 0;
		for (int Tie = 0; Tie < SimWords::MaxTies; ++Tie)
		{
			FWordTie& Entry = Word.Ties[Idx(Tie)];
			if (Entry.Type == Type && Entry.Index == Index)
			{
				Entry.Strength += Step * (1.0 - Entry.Strength);
				return;
			}
			if (Entry.Type == EWordMeaning::None && Free < 0)
			{
				Free = Tie;
			}
			if (Entry.Strength < Word.Ties[Idx(Weakest)].Strength)
			{
				Weakest = Tie;
			}
		}
		FWordTie& Entry = Word.Ties[Idx(Free >= 0 ? Free : Weakest)];
		Entry.Type = Type;
		Entry.Index = static_cast<std::int8_t>(Index);
		Entry.Strength = Step;
	}

	bool Fits(const FWordTie& Tie, EWordMeaning Type, int Index)
	{
		return Tie.Type == Type && Tie.Index == Index;
	}
}

// ---------------------------------------------------------------- text

int SimWords::Length(const FWordText& Word)
{
	int Count = 0;
	while (Count < MaxWordLength && Word[Idx(Count)] != '\0')
	{
		++Count;
	}
	return Count;
}

bool SimWords::MakeWord(const char* Text, FWordText& Out)
{
	Out.fill('\0');
	if (Text == nullptr)
	{
		return false;
	}
	int Count = 0;
	for (int At = 0; Text[At] != '\0' && Count < MaxWordLength; ++At)
	{
		const char Letter = Text[At];
		if (Letter >= 'a' && Letter <= 'z')
		{
			Out[Idx(Count++)] = Letter;
		}
		else if (Letter >= 'A' && Letter <= 'Z')
		{
			Out[Idx(Count++)] = static_cast<char>(Letter - 'A' + 'a');
		}
	}
	return Count > 0;
}

int SimWords::SplitWords(const char* Text, FWordText* Out, int Max)
{
	if (Text == nullptr || Out == nullptr || Max <= 0)
	{
		return 0;
	}
	int Found = 0;
	int Letters = 0;
	FWordText Word{};
	for (int At = 0;; ++At)
	{
		char Letter = Text[At];
		if (Letter >= 'A' && Letter <= 'Z')
		{
			Letter = static_cast<char>(Letter - 'A' + 'a');
		}
		const bool bLetter = Letter >= 'a' && Letter <= 'z';
		if (bLetter)
		{
			if (Letters < MaxWordLength)
			{
				Word[Idx(Letters++)] = Letter;
			}
		}
		else
		{
			if (Letters > 0)
			{
				Out[Found++] = Word;
				Word.fill('\0');
				Letters = 0;
				if (Found >= Max)
				{
					break;
				}
			}
			if (Text[At] == '\0')
			{
				break;
			}
		}
	}
	return Found;
}

bool SimWords::SameExactly(const FWordText& A, const FWordText& B)
{
	for (int At = 0; At < MaxWordLength; ++At)
	{
		if (A[Idx(At)] != B[Idx(At)])
		{
			return false;
		}
		if (A[Idx(At)] == '\0')
		{
			break;
		}
	}
	return true;
}

bool SimWords::SameWord(const FWordText& A, const FWordText& B)
{
	if (SameExactly(A, B))
	{
		return true;
	}
	if (Length(A) < ShortestWordThatMaySlip || Length(B) < ShortestWordThatMaySlip)
	{
		return false;
	}
	return Slips(A, B) <= 1;
}

// ---------------------------------------------------------------- memory

int FWordMemory::GetWordCount() const
{
	return Count;
}

const FWord& FWordMemory::GetWord(int Index) const
{
	static const FWord None;
	return (Index >= 0 && Index < Count) ? Words[Idx(Index)] : None;
}

int FWordMemory::FindWord(const char* Text) const
{
	FWordText Word{};
	if (!SimWords::MakeWord(Text, Word))
	{
		return -1;
	}
	// The very word first. Then one that is a small slip away.
	for (int Index = 0; Index < Count; ++Index)
	{
		if (SimWords::SameExactly(Words[Idx(Index)].Text, Word))
		{
			return Index;
		}
	}
	for (int Index = 0; Index < Count; ++Index)
	{
		if (SimWords::SameWord(Words[Idx(Index)].Text, Word))
		{
			return Index;
		}
	}
	return -1;
}

bool FWordMemory::BestMeaning(int WordIndex, EWordMeaning& OutType, int& OutIndex, double& OutStrength) const
{
	OutType = EWordMeaning::None;
	OutIndex = -1;
	OutStrength = 0.0;
	if (WordIndex < 0 || WordIndex >= Count)
	{
		return false;
	}
	int Tie = -1;
	const double Strength = Strongest(Words[Idx(WordIndex)], &Tie);
	if (Tie < 0)
	{
		return false;
	}
	OutType = Words[Idx(WordIndex)].Ties[Idx(Tie)].Type;
	OutIndex = Words[Idx(WordIndex)].Ties[Idx(Tie)].Index;
	OutStrength = Strength;
	return true;
}

int FWordMemory::WordFor(EWordMeaning Type, int Index, const FWordRules& Rules) const
{
	int Best = -1;
	for (int Word = 0; Word < Count; ++Word)
	{
		int Tie = -1;
		const double Strength = Strongest(Words[Idx(Word)], &Tie);
		if (Tie < 0 || Strength < Rules.FirmStrength || !Fits(Words[Idx(Word)].Ties[Idx(Tie)], Type, Index))
		{
			continue;
		}
		// Of two words for one thing it says the one it has heard most.
		if (Best < 0 || Words[Idx(Word)].TimesHeard > Words[Idx(Best)].TimesHeard)
		{
			Best = Word;
		}
	}
	return Best;
}

void FWordMemory::NoteCaretakerHeard(int WordIndex)
{
	if (WordIndex >= 0 && WordIndex < Count)
	{
		Words[Idx(WordIndex)].bCaretakerHeard = true;
	}
}

void FWordMemory::NoteSaid(int WordIndex)
{
	if (WordIndex >= 0 && WordIndex < Count)
	{
		// Saying a word is using it, and a word in use does not fade.
		FWord& Word = Words[Idx(WordIndex)];
		++Word.TimesSaid;
		int Tie = -1;
		Strongest(Word, &Tie);
		if (Tie >= 0)
		{
			Word.Ties[Idx(Tie)].Strength += SaidStep * (1.0 - Word.Ties[Idx(Tie)].Strength);
		}
	}
}

FHeardResult FWordMemory::Hear(const char* Text, const FHearingContext& Context, const FWordRules& Rules)
{
	FHeardResult Result;
	FWordText Heard{};
	if (!SimWords::MakeWord(Text, Heard))
	{
		return Result;
	}

	int Index = FindWord(Heard.data());
	if (Index < 0)
	{
		if (Count < SimWords::MaxWords)
		{
			Index = Count++;
		}
		else
		{
			// No room: the word it knows least well makes way, unless every word is firm.
			double Least = Rules.FirmStrength;
			for (int Word = 0; Word < Count; ++Word)
			{
				const double Strength = Strongest(Words[Idx(Word)]);
				if (Strength < Least)
				{
					Least = Strength;
					Index = Word;
				}
			}
			if (Index < 0)
			{
				return Result;
			}
		}
		Words[Idx(Index)] = FWord();
		Words[Idx(Index)].Text = Heard;
	}

	FWord& Word = Words[Idx(Index)];
	++Word.TimesHeard;

	// What this moment offers. Praise, scolding and its own name are plain
	// enough to stand alone. Otherwise the word is tied to three things at once.
	std::array<EWordMeaning, 3> Types{EWordMeaning::None, EWordMeaning::None, EWordMeaning::None};
	std::array<int, 3> Indexes{-1, -1, -1};
	int Offered = 0;
	if (Context.bOwnName)
	{
		Types[Idx(Offered)] = EWordMeaning::OwnName;
		Indexes[Idx(Offered++)] = 0;
	}
	else if (Context.bPraised || Context.bScolded)
	{
		Types[Idx(Offered)] = Context.bPraised ? EWordMeaning::Praise : EWordMeaning::Scold;
		Indexes[Idx(Offered++)] = 0;
	}
	else
	{
		if (Context.FocusKind >= 0)
		{
			Types[Idx(Offered)] = EWordMeaning::Kind;
			Indexes[Idx(Offered++)] = Context.FocusKind;
		}
		if (Context.Action >= 0)
		{
			Types[Idx(Offered)] = EWordMeaning::Action;
			Indexes[Idx(Offered++)] = Context.Action;
		}
		if (Context.Drive >= 0)
		{
			Types[Idx(Offered)] = EWordMeaning::Drive;
			Indexes[Idx(Offered++)] = Context.Drive;
		}
	}

	// A word it knows, heard when the moment does not fit what the word
	// means and nobody is showing it anything, is a request and not a lesson.
	// It teaches nothing. Without this, using a word unlearned it: each use
	// while the creature looked elsewhere loosened the meaning and tied the
	// word a little more to whatever it was looking at instead.
	if (Word.bWasFirm && !Context.bShown)
	{
		int MeaningTie = -1;
		if (Strongest(Word, &MeaningTie) >= Rules.AnswerStrength && MeaningTie >= 0)
		{
			bool bFitsMeaning = false;
			for (int Offer = 0; Offer < Offered; ++Offer)
			{
				bFitsMeaning = bFitsMeaning || Fits(Word.Ties[Idx(MeaningTie)], Types[Idx(Offer)], Indexes[Idx(Offer)]);
			}
			if (!bFitsMeaning)
			{
				Result.WordIndex = Index;
				BestMeaning(Index, Result.Meaning, Result.Index, Result.Strength);
				return Result;
			}
		}
	}

	// The ties that do not fit this moment fade.
	for (FWordTie& Tie : Word.Ties)
	{
		bool bFits = false;
		for (int Offer = 0; Offer < Offered; ++Offer)
		{
			bFits = bFits || Fits(Tie, Types[Idx(Offer)], Indexes[Idx(Offer)]);
		}
		if (!bFits)
		{
			Tie.Strength *= Rules.OtherTiesKeep;
		}
	}
	// The ones that fit grow.
	double Step = Rules.TieStep * Context.LearnScale;
	Step = Step > 1.0 ? 1.0 : (Step < 0.0 ? 0.0 : Step);
	for (int Offer = 0; Offer < Offered; ++Offer)
	{
		const bool bResting = Types[Idx(Offer)] == EWordMeaning::Action && Indexes[Idx(Offer)] == static_cast<int>(EAction::Rest);
		double Share = bResting ? Rules.RestTieShare : 1.0;
		// What already has a firm name of its own takes a new one slowly.
		const EWordMeaning Type = Types[Idx(Offer)];
		if (Type == EWordMeaning::Kind || Type == EWordMeaning::Action || Type == EWordMeaning::Drive)
		{
			for (int Other = 0; Other < Count; ++Other)
			{
				int OtherTie = -1;
				if (Other != Index && Strongest(Words[Idx(Other)], &OtherTie) >= Rules.FirmStrength && OtherTie >= 0
					&& Fits(Words[Idx(Other)].Ties[Idx(OtherTie)], Type, Indexes[Idx(Offer)]))
				{
					Share *= Rules.NamedAlreadyShare;
					break;
				}
			}
		}
		Strengthen(Word, Type, Indexes[Idx(Offer)], Step * Share);
	}

	Result.WordIndex = Index;
	BestMeaning(Index, Result.Meaning, Result.Index, Result.Strength);
	if (Result.Strength >= Rules.FirmStrength && !Word.bWasFirm)
	{
		Word.bWasFirm = true;
		Result.bBecameFirm = true;
	}
	return Result;
}

void FWordMemory::Fade(double Hours, const FWordRules& Rules)
{
	if (Hours <= 0.0)
	{
		return;
	}
	const double LooseKeep = std::pow(Rules.LooseKeepPerHour, Hours);
	const double FirmKeep = std::pow(Rules.FirmKeepPerHour, Hours);
	int Kept = 0;
	for (int Index = 0; Index < Count; ++Index)
	{
		FWord& Word = Words[Idx(Index)];
		int MeaningTie = -1;
		Strongest(Word, &MeaningTie);
		bool bAnyLeft = false;
		for (int At = 0; At < SimWords::MaxTies; ++At)
		{
			FWordTie& Tie = Word.Ties[Idx(At)];
			if (Tie.Type == EWordMeaning::None)
			{
				continue;
			}
			// A word that has once tied firmly keeps its meaning for a long
			// time. Its other ties, and the ties of a word never pinned down, fade fast.
			const bool bItsMeaning = Word.bWasFirm && At == MeaningTie;
			Tie.Strength *= bItsMeaning ? FirmKeep : LooseKeep;
			if (Tie.Strength < Rules.ForgetBelow)
			{
				Tie = FWordTie();
			}
			else
			{
				bAnyLeft = true;
			}
		}
		if (bAnyLeft)
		{
			if (Kept != Index)
			{
				Words[Idx(Kept)] = Word;
			}
			++Kept;
		}
	}
	for (int Index = Kept; Index < Count; ++Index)
	{
		Words[Idx(Index)] = FWord();
	}
	Count = Kept;
}
