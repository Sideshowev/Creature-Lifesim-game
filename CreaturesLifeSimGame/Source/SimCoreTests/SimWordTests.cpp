// Words: hearing, tying, slips, fading, speaking, and learning from the hand
// and from each other (scope doc, Step 7: Language).

#include "SimTest.h"
#include "SimClock.h"
#include "SimInspect.h"
#include "SimWorldKit.h"

#include <cmath>
#include <cstddef>
#include <string>

namespace
{
	constexpr int StepsPerSecond = FSimClock::StepsPerSecond;
	constexpr double Pi = 3.14159265358979323846;

	int K(EObjectKind Kind)
	{
		return static_cast<int>(Kind);
	}

	int A(EAction Action)
	{
		return static_cast<int>(Action);
	}

	int D(EDrive Drive)
	{
		return static_cast<int>(Drive);
	}

	FWordText Word(const char* Text)
	{
		FWordText Out{};
		SimWords::MakeWord(Text, Out);
		return Out;
	}

	std::string Str(const FWordText& Text)
	{
		return std::string(Text.data());
	}

	FHearingContext Moment(int Kind, int Action, int Drive)
	{
		FHearingContext Context;
		Context.FocusKind = Kind;
		Context.Action = Action;
		Context.Drive = Drive;
		return Context;
	}

	// Hears a word many times, each time in a different moment made by Vary.
	template <typename FVary>
	FHeardResult HearMany(FWordMemory& Memory, const char* Text, int Times, FVary Vary)
	{
		const FWordRules Rules;
		FHeardResult Last;
		for (int Time = 0; Time < Times; ++Time)
		{
			Last = Memory.Hear(Text, Vary(Time), Rules);
		}
		return Last;
	}

	// The same thing looked at, while doing and feeling different things.
	FHearingContext LookingAt(EObjectKind Kind, int Time)
	{
		const int Actions[4] = {A(EAction::Rest), A(EAction::Come), A(EAction::Wander), A(EAction::Push)};
		const int Drives[3] = {-1, D(EDrive::Boredom), D(EDrive::Tiredness)};
		return Moment(K(Kind), Actions[Time % 4], Drives[Time % 3]);
	}

	FHearingContext Doing(EAction Action, int Time)
	{
		const int Kinds[3] = {K(EObjectKind::Toy), K(EObjectKind::Machine), K(EObjectKind::Bed)};
		const int Drives[3] = {-1, D(EDrive::Boredom), D(EDrive::Tiredness)};
		return Moment(Kinds[Time % 3], A(Action), Drives[(Time / 3) % 3]);
	}

	FHearingContext Feeling(EDrive Drive, int Time)
	{
		const int Kinds[3] = {K(EObjectKind::Toy), K(EObjectKind::Hand), K(EObjectKind::Bed)};
		const int Actions[4] = {A(EAction::Rest), A(EAction::Come), A(EAction::Wander), A(EAction::Speak)};
		return Moment(Kinds[Time % 3], Actions[Time % 4], D(Drive));
	}

	void Run(FWorld& World, double Seconds)
	{
		const int Steps = static_cast<int>(Seconds * StepsPerSecond);
		for (int Step = 0; Step < Steps; ++Step)
		{
			World.Step();
		}
	}

	int AddRoom(FWorld& World)
	{
		FAreaSetup Room;
		Room.HalfSize = FVec2{12.0, 12.0};
		return World.AddArea(Room);
	}

	// A creature that knows nothing and never tries anything, so it rests
	// unless something it knows or hears moves it.
	FCreatureGenes QuietGenes()
	{
		FCreatureGenes Genes;
		Genes.Brain.ExploreBase = 0.0;
		Genes.Brain.ExploreWhenBored = 0.0;
		Genes.Brain.ExploreWhenYoung = 0.0;
		Genes.Brain.ScoreNoise = 0.0;
		return Genes;
	}

	FCreatureGenes BornKnowing(EObjectKind Kind, EAction Action)
	{
		FCreatureGenes Genes = QuietGenes();
		FInstinct Instinct;
		Instinct.Drive = SimBrain::NoDrive;
		Instinct.Kind = static_cast<int>(Kind);
		Instinct.Action = Action;
		Instinct.Strength = 0.75;
		Genes.Instincts.Add(Instinct);
		return Genes;
	}

	int AddCreatureFacing(FWorld& World, const FCreatureGenes& Genes, int Room, FVec2 Where, double Facing, std::uint64_t Stream = 1)
	{
		const int Id = World.AddCreature(FCreature(Genes, 99, Stream), Room, Where);
		World.FindCreature(Id)->Facing = Facing;
		return Id;
	}

	// Keeps a creature awake and content, so a lesson is the only thing going on.
	void Settle(FWorld& World, int Id)
	{
		FChemistry& Chemistry = World.FindCreature(Id)->Creature.GetChemistry();
		Chemistry.Set(EChemical::Tiredness, 0.0);
		Chemistry.Set(EChemical::Boredom, 0.0);
		Chemistry.Set(EChemical::Energy, 1.0);
	}

	const FWordMemory& WordsOf(const FWorld& World, int Id)
	{
		return World.FindCreature(Id)->Creature.GetWords();
	}

	// What a word means to a creature, as "kind 7", "action 4", "praise", and how firmly.
	bool Means(const FWorld& World, int Id, const char* Text, EWordMeaning Type, int Index, double AtLeast)
	{
		const FWordMemory& Memory = WordsOf(World, Id);
		EWordMeaning GotType = EWordMeaning::None;
		int GotIndex = -1;
		double Strength = 0.0;
		return Memory.BestMeaning(Memory.FindWord(Text), GotType, GotIndex, Strength)
			&& GotType == Type && GotIndex == Index && Strength >= AtLeast;
	}

	// The newest thing a creature said, or nullptr.
	const FUtterance* LastSaidBy(const FWorld& World, int Id)
	{
		const FUtterance* Found = nullptr;
		for (int Index = 0; Index < World.GetUtteranceCount(); ++Index)
		{
			if (World.GetUtteranceAt(Index).SpeakerId == Id)
			{
				Found = &World.GetUtteranceAt(Index);
			}
		}
		return Found;
	}
}

SIM_TEST(Words_TypedTextIsCleanedAndSplit)
{
	FWordText Out{};
	SIM_CHECK(SimWords::MakeWord("Fr-uit!", Out) && Str(Out) == "fruit");
	SIM_CHECK(SimWords::MakeWord("ABCDEFGHIJKLMNOPQRSTUVWXYZ", Out) && Str(Out) == "abcdefghijklmno");
	SIM_CHECK(SimWords::MakeWord("123 !?", Out) == false);
	SIM_CHECK(SimWords::MakeWord(nullptr, Out) == false);

	FWordText Words[3];
	SIM_CHECK(SimWords::SplitWords("  Come  toy, now please", Words, 3) == 3);
	SIM_CHECK(Str(Words[0]) == "come" && Str(Words[1]) == "toy" && Str(Words[2]) == "now");
	SIM_CHECK(SimWords::SplitWords("", Words, 3) == 0);
	SIM_CHECK(SimWords::SplitWords("...", Words, 3) == 0);
	SIM_CHECK(SimWords::SplitWords("pip", Words, 3) == 1);
}

SIM_TEST(Words_ASmallSlipIsStillTheWord)
{
	SIM_CHECK(SimWords::SameWord(Word("fruit"), Word("fruit")));
	SIM_CHECK(SimWords::SameWord(Word("fruit"), Word("friut")));    // Two letters swapped.
	SIM_CHECK(SimWords::SameWord(Word("fruit"), Word("fruits")));   // One extra.
	SIM_CHECK(SimWords::SameWord(Word("fruit"), Word("fuit")) == false);   // The slip is four letters long: too short to trust.
	SIM_CHECK(SimWords::SameWord(Word("machine"), Word("machne")));        // One missing.
	SIM_CHECK(SimWords::SameWord(Word("machine"), Word("mashine")));       // One wrong.
	SIM_CHECK(SimWords::SameWord(Word("fruit"), Word("froot")) == false);  // Two slips.
	// Short words must match exactly: one letter is too much of a short word.
	SIM_CHECK(SimWords::SameWord(Word("food"), Word("good")) == false);
	SIM_CHECK(SimWords::SameWord(Word("toy"), Word("boy")) == false);
	SIM_CHECK(SimWords::SameWord(Word("toy"), Word("toy")));
}

SIM_TEST(Words_OneHearingIsNeverEnoughAndNineAre)
{
	FWordMemory Memory;
	const FWordRules Rules;
	const auto Vary = [](int Time) { return LookingAt(EObjectKind::Fruit, Time); };

	const FHeardResult First = HearMany(Memory, "fruit", 1, Vary);
	SIM_CHECK(First.WordIndex == 0);
	SIM_CHECK(First.Strength < Rules.AnswerStrength);
	SIM_CHECK(First.bBecameFirm == false);
	SIM_CHECK(Memory.WordFor(EWordMeaning::Kind, K(EObjectKind::Fruit), Rules) == -1);

	// In one sitting, with nothing fading in between.
	const FHeardResult Eighth = HearMany(Memory, "fruit", 7, [](int Time) { return LookingAt(EObjectKind::Fruit, Time + 1); });
	SIM_CHECK(Eighth.Strength < Rules.FirmStrength);
	const FHeardResult Ninth = Memory.Hear("fruit", LookingAt(EObjectKind::Fruit, 8), Rules);
	SIM_CHECK(Ninth.bBecameFirm);
	SIM_CHECK(Ninth.Meaning == EWordMeaning::Kind && Ninth.Index == K(EObjectKind::Fruit));
	SIM_CHECK(Ninth.Strength >= Rules.FirmStrength);
	SIM_CHECK(Memory.WordFor(EWordMeaning::Kind, K(EObjectKind::Fruit), Rules) == 0);
	SIM_CHECK(Memory.GetWord(0).TimesHeard == 9);

	// It becomes firm once. Hearing it again does not make it say it back again.
	SIM_CHECK(Memory.Hear("fruit", LookingAt(EObjectKind::Fruit, 9), Rules).bBecameFirm == false);

	// What it was doing and feeling at the time came and went, so those ties stayed weak.
	for (const FWordTie& Tie : Memory.GetWord(0).Ties)
	{
		SIM_CHECK(Tie.Type == EWordMeaning::Kind || Tie.Strength < 0.2);
	}
}

SIM_TEST(Words_WhatKeepsTurningUpWins)
{
	FWordMemory Memory;
	const FWordRules Rules;
	const FHeardResult Push = HearMany(Memory, "push", 12, [](int Time) { return Doing(EAction::Push, Time); });
	SIM_CHECK(Push.Meaning == EWordMeaning::Action && Push.Index == A(EAction::Push) && Push.Strength >= Rules.FirmStrength);

	const FHeardResult Hungry = HearMany(Memory, "hungry", 12, [](int Time) { return Feeling(EDrive::Hunger, Time); });
	SIM_CHECK(Hungry.Meaning == EWordMeaning::Drive && Hungry.Index == D(EDrive::Hunger) && Hungry.Strength >= Rules.FirmStrength);

	SIM_CHECK(Memory.GetWordCount() == 2);
	SIM_CHECK(Memory.WordFor(EWordMeaning::Action, A(EAction::Push), Rules) == 0);
	SIM_CHECK(Memory.WordFor(EWordMeaning::Drive, D(EDrive::Hunger), Rules) == 1);
	SIM_CHECK(Memory.WordFor(EWordMeaning::Drive, D(EDrive::Fear), Rules) == -1);
}

SIM_TEST(Words_PraiseScoldingAndANameStandAlone)
{
	FWordMemory Memory;
	const FWordRules Rules;
	FHearingContext Scratched = Moment(K(EObjectKind::Hand), A(EAction::Rest), D(EDrive::Boredom));
	Scratched.bPraised = true;
	FHeardResult Good;
	for (int Time = 0; Time < 10; ++Time)
	{
		Good = Memory.Hear("good", Scratched, Rules);
	}
	// Tied to the scratch and to nothing else, though the hand was in view every time.
	SIM_CHECK(Good.Meaning == EWordMeaning::Praise && Good.Strength >= Rules.FirmStrength);
	int Ties = 0;
	for (const FWordTie& Tie : Memory.GetWord(Good.WordIndex).Ties)
	{
		Ties += Tie.Type != EWordMeaning::None ? 1 : 0;
	}
	SIM_CHECK(Ties == 1);

	FHearingContext Named = Moment(K(EObjectKind::Hand), A(EAction::Come), -1);
	Named.bOwnName = true;
	FHeardResult Name;
	for (int Time = 0; Time < 10; ++Time)
	{
		Name = Memory.Hear("pip", Named, Rules);
	}
	SIM_CHECK(Name.Meaning == EWordMeaning::OwnName && Name.Strength >= Rules.FirmStrength);
	SIM_CHECK(Memory.WordFor(EWordMeaning::OwnName, 0, Rules) == Name.WordIndex);
}

SIM_TEST(Words_ASlipIsHeardAsTheSameWordAndBabiesLearnFaster)
{
	FWordMemory Memory;
	const FWordRules Rules;
	for (int Time = 0; Time < 10; ++Time)
	{
		Memory.Hear(Time % 2 == 0 ? "fruit" : "friut", LookingAt(EObjectKind::Fruit, Time), Rules);
	}
	SIM_CHECK(Memory.GetWordCount() == 1);
	SIM_CHECK(Str(Memory.GetWord(0).Text) == "fruit");   // The word as it first heard it.
	SIM_CHECK(Memory.FindWord("Fruits") == 0);
	SIM_CHECK(Memory.FindWord("toy") == -1);
	SIM_CHECK(Memory.WordFor(EWordMeaning::Kind, K(EObjectKind::Fruit), Rules) == 0);

	// A baby, whose every lesson goes in faster, needs fewer repeats.
	FWordMemory Baby;
	int Needed = 0;
	bool bFirm = false;
	while (!bFirm && Needed < 20)
	{
		FHearingContext Context = LookingAt(EObjectKind::Toy, Needed);
		Context.LearnScale = 1.6;
		bFirm = Baby.Hear("toy", Context, Rules).bBecameFirm;
		++Needed;
	}
	SIM_CHECK(Needed >= 5 && Needed <= 7);
}

SIM_TEST(Words_OfTwoWordsForOneThingItSaysTheOneHeardMost)
{
	FWordMemory Memory;
	const FWordRules Rules;
	HearMany(Memory, "fruit", 12, [](int Time) { return LookingAt(EObjectKind::Fruit, Time); });
	HearMany(Memory, "apple", 20, [](int Time) { return LookingAt(EObjectKind::Fruit, Time); });
	SIM_CHECK(Memory.GetWordCount() == 2);
	SIM_CHECK(Str(Memory.GetWord(Memory.WordFor(EWordMeaning::Kind, K(EObjectKind::Fruit), Rules)).Text) == "apple");
}

SIM_TEST(Words_UnusedWordsFadeAndFirmOnesLast)
{
	FWordMemory Memory;
	const FWordRules Rules;
	HearMany(Memory, "fruit", 12, [](int Time) { return LookingAt(EObjectKind::Fruit, Time); });
	HearMany(Memory, "toy", 5, [](int Time) { return LookingAt(EObjectKind::Toy, Time); });
	SIM_CHECK(Memory.GetWordCount() == 2);

	// A word heard a few times and never again is still half remembered
	// after two hours of play, and gone after thirty.
	Memory.Fade(2.0, Rules);
	SIM_CHECK(Memory.FindWord("toy") >= 0);
	Memory.Fade(28.0, Rules);
	SIM_CHECK(Memory.GetWordCount() == 1);
	SIM_CHECK(Memory.FindWord("toy") == -1);

	// A word that was pinned down is still understood forty hours later,
	// though it has to be heard or said again before the creature will say it.
	Memory.Fade(10.0, Rules);
	EWordMeaning Type = EWordMeaning::None;
	int Index = -1;
	double Strength = 0.0;
	SIM_CHECK(Memory.BestMeaning(Memory.FindWord("fruit"), Type, Index, Strength));
	SIM_CHECK(Type == EWordMeaning::Kind && Strength >= Rules.AnswerStrength);

	// Saying a word is using it: it grows a little firmer each time.
	const double Before = Strength;
	Memory.NoteSaid(Memory.FindWord("fruit"));
	Memory.BestMeaning(Memory.FindWord("fruit"), Type, Index, Strength);
	SIM_CHECK(Strength > Before);
	SIM_CHECK(Memory.GetWord(Memory.FindWord("fruit")).TimesSaid == 1);
}

SIM_TEST(Words_TenLessonsSpreadOverTwoHoursPinAWordDown)
{
	// One lesson every twelve minutes. The tie fades a little in between.
	FWordMemory Memory;
	const FWordRules Rules;
	int FirmAt = -1;
	for (int Lesson = 0; Lesson < 10; ++Lesson)
	{
		if (Memory.Hear("fruit", LookingAt(EObjectKind::Fruit, Lesson), Rules).bBecameFirm)
		{
			FirmAt = Lesson + 1;
		}
		Memory.Fade(0.2, Rules);
	}
	SIM_CHECK(FirmAt == 10);
}

SIM_TEST(Words_UsingAKnownWordDoesNotUnlearnIt)
{
	FWordMemory Memory;
	const FWordRules Rules;
	HearMany(Memory, "fruit", 12, [](int Time) { return LookingAt(EObjectKind::Fruit, Time); });
	EWordMeaning Type = EWordMeaning::None;
	int Index = -1;
	double Before = 0.0;
	Memory.BestMeaning(0, Type, Index, Before);
	SIM_CHECK(Before >= Rules.FirmStrength);

	// The caretaker now uses the word: thirty times, each while the creature
	// is looking at its bed, which is when the word is of any use. A request
	// is not a lesson: nothing changes.
	for (int Time = 0; Time < 30; ++Time)
	{
		Memory.Hear("fruit", LookingAt(EObjectKind::Bed, Time), Rules);
	}
	double After = 0.0;
	SIM_CHECK(Memory.BestMeaning(0, Type, Index, After));
	SIM_CHECK(Type == EWordMeaning::Kind && Index == K(EObjectKind::Fruit));
	SIM_CHECK(After == Before);
	SIM_CHECK(Memory.GetWord(0).TimesHeard == 42);

	// A word still being learned is another matter: what does not keep turning up drops away.
	FWordMemory Learner;
	HearMany(Learner, "toy", 4, [](int Time) { return LookingAt(EObjectKind::Toy, Time); });
	for (int Time = 0; Time < 5; ++Time)
	{
		Learner.Hear("toy", LookingAt(EObjectKind::Bed, Time), Rules);
	}
	SIM_CHECK(Learner.BestMeaning(0, Type, Index, After));
	SIM_CHECK(Type == EWordMeaning::Kind && Index == K(EObjectKind::Bed));   // It means the bed now.

	// A known word is given a new meaning by showing: the hand points at the bed and says "fruit".
	int Lessons = 0;
	while (Lessons < 30)
	{
		++Lessons;
		FHearingContext Shown = LookingAt(EObjectKind::Bed, Lessons);
		Shown.bShown = true;
		Memory.Hear("fruit", Shown, Rules);
		Memory.BestMeaning(0, Type, Index, After);
		if (Type == EWordMeaning::Kind && Index == K(EObjectKind::Bed))
		{
			break;
		}
	}
	SIM_CHECK(Lessons >= 3 && Lessons <= 10);
}

SIM_TEST(Words_WhenThereIsNoRoomTheLeastKnownMakesWay)
{
	FWordMemory Memory;
	const FWordRules Rules;
	const char Letters[] = "abcdefghijklmnopqrstuvwxyz";
	for (int Index = 0; Index < SimWords::MaxWords; ++Index)
	{
		const char Text[4] = {Letters[Index % 26], Letters[(Index / 26) % 26], 'x', '\0'};
		// The first word is heard twice, the rest once.
		Memory.Hear(Text, LookingAt(EObjectKind::Toy, Index), Rules);
		if (Index == 0)
		{
			Memory.Hear(Text, LookingAt(EObjectKind::Toy, Index), Rules);
		}
	}
	SIM_CHECK(Memory.GetWordCount() == SimWords::MaxWords);
	SIM_CHECK(Memory.Hear("newword", LookingAt(EObjectKind::Bed, 0), Rules).WordIndex >= 0);
	SIM_CHECK(Memory.GetWordCount() == SimWords::MaxWords);
	SIM_CHECK(Memory.FindWord("newword") >= 0);
	SIM_CHECK(Memory.FindWord("aax") == 0);   // The better known word stayed.
}

SIM_TEST(Words_OnlyCreaturesNearTheHandHear)
{
	FWorld World(61);
	const int Room = AddRoom(World);
	const int Near = AddCreatureFacing(World, QuietGenes(), Room, FVec2{0.0, 0.0}, 0.0, 1);
	const int Far = AddCreatureFacing(World, QuietGenes(), Room, FVec2{11.0, 0.0}, 0.0, 2);
	Run(World, 1.0);

	SIM_CHECK(World.Say("fruit") == -1);            // No hand in the world.
	World.MoveHand(Room, FVec2{-1.0, 0.0});
	SIM_CHECK(World.Say("123") == -1);              // Nothing typed was a word.
	SIM_CHECK(World.Say("fruit") == 1);
	SIM_CHECK(WordsOf(World, Near).GetWordCount() == 1);
	SIM_CHECK(WordsOf(World, Far).GetWordCount() == 0);

	// The world remembers what was said for a few seconds, for the game to show.
	SIM_CHECK(World.GetUtteranceCount() == 1);
	SIM_CHECK(World.GetUtteranceAt(0).SpeakerId == SimWorld::NoCreature);
	SIM_CHECK(Str(World.GetUtteranceAt(0).Words[0]) == "fruit");
	SIM_CHECK(World.GetUtteranceAt(0).Heard == 1);
	Run(World, 6.0);
	SIM_CHECK(World.GetUtteranceCount() == 0);
}

SIM_TEST(Words_PointingAndNamingTeachesAWordThatThenPullsTheEye)
{
	FWorld World(62);
	const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
	const int Room = AddRoom(World);
	World.AddObject(Types.Bed, Room, FVec2{3.0, 1.5});
	const int Toy = World.AddObject(Types.Toy, Room, FVec2{4.5, -1.5});
	const int Id = AddCreatureFacing(World, QuietGenes(), Room, FVec2{0.0, 0.0}, 0.0);
	Run(World, 1.0);
	SIM_CHECK(World.FindCreature(Id)->Creature.GetFocusKind() == K(EObjectKind::Bed));

	// Ten times: point at the toy so that it looks, and say the word.
	World.MoveHand(Room, FVec2{4.5, -1.0});
	SIM_CHECK(World.PointAtObject(Toy));
	int SaidBack = 0;
	for (int Lesson = 0; Lesson < 10; ++Lesson)
	{
		Run(World, 3.0);
		Settle(World, Id);
		SIM_CHECK(World.FindCreature(Id)->Creature.GetFocusKind() == K(EObjectKind::Toy));
		SIM_CHECK(World.Say("toy") == 1);
		World.Step();
		const FUtterance* Said = LastSaidBy(World, Id);
		if (Said != nullptr && Said->bSaidBack && Said->Step >= World.GetStepCount() - 1)
		{
			++SaidBack;
			SIM_CHECK(Str(Said->Words[0]) == "toy");
			SIM_CHECK(Lesson == 8);   // On the ninth, and not before.
		}
	}
	// It says the word back the first time it ties firmly, so the caretaker knows it landed.
	SIM_CHECK(SaidBack == 1);
	SIM_CHECK(Means(World, Id, "toy", EWordMeaning::Kind, K(EObjectKind::Toy), 0.5));

	// With the hand gone it looks at the bed again, which is nearer.
	World.HideHand();
	Run(World, 15.0);
	SIM_CHECK(World.FindCreature(Id)->Creature.GetFocusKind() == K(EObjectKind::Bed));

	// The word alone, from a hand that points at nothing, turns its eye to the toy for a moment.
	World.MoveHand(Room, FVec2{-2.0, 3.0});
	SIM_CHECK(World.Say("toy") == 1);
	Run(World, 1.0);
	SIM_CHECK(World.FindCreature(Id)->Creature.GetFocusKind() == K(EObjectKind::Toy));
	Run(World, 20.0);
	SIM_CHECK(World.FindCreature(Id)->Creature.GetFocusKind() == K(EObjectKind::Bed));

	// A word it does not know does nothing, except start a new tie.
	SIM_CHECK(World.Say("zebra") == 1);
	Run(World, 1.0);
	SIM_CHECK(World.FindCreature(Id)->Creature.GetFocusKind() == K(EObjectKind::Bed));
	SIM_CHECK(WordsOf(World, Id).GetWordCount() == 2);
}

SIM_TEST(Words_AnActionWordNudgesAndNeverForces)
{
	FWorld World(63);
	const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
	const int Room = AddRoom(World);
	const int Toy = World.AddObject(Types.Toy, Room, FVec2{0.7, 0.0});
	const int Id = AddCreatureFacing(World, QuietGenes(), Room, FVec2{0.0, 0.0}, 0.0);
	// It already knows the word "push".
	HearMany(World.FindCreature(Id)->Creature.GetWords(), "push", 14, [](int Time) { return Doing(EAction::Push, Time); });
	World.MoveHand(Room, FVec2{0.0, 3.0});

	// Left alone it rests beside the toy.
	Run(World, 5.0);
	SIM_CHECK(World.FindObject(Toy)->Position.X == 0.7);

	// Asked, it pushes: nothing else it could do pulls harder.
	SIM_CHECK(World.Say("push") == 1);
	Run(World, 2.0);
	SIM_CHECK(World.FindObject(Toy)->Position.X > 0.9);

	// A creature with something it would much rather do carries on with that.
	FWorld Second(64);
	const SimWorldKit::FStandardTypes Things = SimWorldKit::AddStandardTypes(Second);
	const int Yard = AddRoom(Second);
	const int Ball = Second.AddObject(Things.Toy, Yard, FVec2{0.7, 0.0});
	const int Stubborn = AddCreatureFacing(Second, BornKnowing(EObjectKind::Toy, EAction::Rest), Yard, FVec2{0.0, 0.0}, 0.0);
	HearMany(Second.FindCreature(Stubborn)->Creature.GetWords(), "push", 14, [](int Time) { return Doing(EAction::Push, Time); });
	Second.MoveHand(Yard, FVec2{0.0, 3.0});
	Run(Second, 2.0);
	SIM_CHECK(Second.Say("push") == 1);
	Run(Second, 2.0);
	SIM_CHECK(Second.FindObject(Ball)->Position.X == 0.7);
}

SIM_TEST(Words_AWordOfPraiseBecomesAMildReward)
{
	FWorld World(65);
	const int Room = AddRoom(World);
	const int Id = AddCreatureFacing(World, QuietGenes(), Room, FVec2{0.0, 0.0}, 0.0);
	World.MoveHand(Room, FVec2{0.5, 0.5});
	Run(World, 1.0);

	// The word alone means nothing yet.
	World.Say("good");
	World.Step();
	SIM_CHECK(World.FindCreature(Id)->Creature.GetChemistry().Get(EChemical::Reward) == 0.0);

	// Said ten times with a scratch.
	for (int Lesson = 0; Lesson < 10; ++Lesson)
	{
		Run(World, 2.5);
		Settle(World, Id);
		SIM_CHECK(World.Scratch(Id));
		World.Say("good");
	}
	SIM_CHECK(Means(World, Id, "good", EWordMeaning::Praise, 0, 0.5));

	// Now the word works like a trainer's clicker.
	Run(World, 20.0);
	SIM_CHECK(World.FindCreature(Id)->Creature.GetChemistry().Get(EChemical::Reward) < 0.01);
	World.Say("good");
	World.Step();
	const double Reward = World.FindCreature(Id)->Creature.GetChemistry().Get(EChemical::Reward);
	SIM_CHECK(Reward > 0.08);
	SIM_CHECK(Reward < 0.25);   // Mild: a scratch gives 0.6.
	SIM_CHECK(World.FindCreature(Id)->TimesScratched == 10);

	// The same with a slap and a word of scolding.
	const int Other = AddCreatureFacing(World, QuietGenes(), Room, FVec2{0.0, 1.0}, 0.0, 2);
	World.FindCreature(Id)->Creature.GetChemistry().Set(EChemical::Health, 0.0);   // Out of earshot for good.
	for (int Lesson = 0; Lesson < 10; ++Lesson)
	{
		Run(World, 2.5);
		Settle(World, Other);
		// A slapped creature does not stay put, so the hand goes to it.
		const FVec2 Where = World.FindCreature(Other)->Position;
		World.MoveHand(Room, FVec2{Where.X + 0.5, Where.Y});
		SIM_CHECK(World.Slap(Other));
		World.Say("no");
	}
	SIM_CHECK(Means(World, Other, "no", EWordMeaning::Scold, 0, 0.5));
	Run(World, 30.0);
	const double Before = World.FindCreature(Other)->Creature.GetChemistry().Get(EChemical::Punishment);
	World.Say("no");
	World.Step();
	SIM_CHECK(World.FindCreature(Other)->Creature.GetChemistry().Get(EChemical::Punishment) > Before + 0.08);
	SIM_CHECK(World.FindCreature(Other)->TimesSlapped == 10);
}

SIM_TEST(Words_ACreatureLearnsItsNameAndTurnsToIt)
{
	FWorld World(66);
	const int Room = AddRoom(World);
	const int Pip = AddCreatureFacing(World, QuietGenes(), Room, FVec2{0.0, 0.0}, Pi, 1);
	const int Bo = AddCreatureFacing(World, QuietGenes(), Room, FVec2{0.0, 2.0}, Pi, 2);
	World.SetName(Pip, "Pip");
	World.SetName(Bo, "Bo");
	// The hand is behind them both.
	World.MoveHand(Room, FVec2{4.0, 1.0});
	Run(World, 1.0);
	const std::size_t Hand = static_cast<std::size_t>(EObjectKind::Hand);

	// Before it knows its name, the name does nothing.
	World.Say("pip");
	Run(World, 0.5);
	SIM_CHECK(World.FindCreature(Pip)->Sensed[Hand].Nearness == 0.0);

	for (int Lesson = 0; Lesson < 10; ++Lesson)
	{
		Run(World, 6.0);
		Settle(World, Pip);
		Settle(World, Bo);
		World.Say("pip");
	}
	SIM_CHECK(Means(World, Pip, "pip", EWordMeaning::OwnName, 0, 0.5));
	// To the other one it is just a word, heard while resting.
	SIM_CHECK(Means(World, Bo, "pip", EWordMeaning::OwnName, 0, 0.0) == false);

	// Now its name tells it where the hand is, though the hand is behind it.
	Run(World, 10.0);
	SIM_CHECK(World.FindCreature(Pip)->Sensed[Hand].Nearness == 0.0);
	World.Say("pip");
	Run(World, 0.5);
	SIM_CHECK(World.FindCreature(Pip)->Sensed[Hand].Nearness > 0.0);
	SIM_CHECK(World.FindCreature(Pip)->Creature.GetFocusKind() == K(EObjectKind::Hand));
	SIM_CHECK(World.FindCreature(Bo)->Sensed[Hand].Nearness == 0.0);
}

SIM_TEST(Words_ANeedWithNoWordIsBabbledAndWithAWordIsSpoken)
{
	// Born knowing one thing: speak to the hand.
	FWorld World(67);
	const int Room = AddRoom(World);
	const int Id = AddCreatureFacing(World, BornKnowing(EObjectKind::Hand, EAction::Speak), Room, FVec2{0.0, 0.0}, 0.0);
	World.SetName(Id, "Pip");
	World.MoveHand(Room, FVec2{2.0, 0.0});

	// Content and wordless, it has nothing to say.
	Run(World, 5.0);
	SIM_CHECK(LastSaidBy(World, Id) == nullptr);
	SIM_CHECK(World.FindCreature(Id)->TimesSpoken == 0);

	// Hungry and wordless, it babbles.
	FChemistry& Chemistry = World.FindCreature(Id)->Creature.GetChemistry();
	Chemistry.Set(EChemical::Energy, 0.1);
	Chemistry.Set(EChemical::StoredFood, 0.0);
	Chemistry.Set(EChemical::Hunger, 0.9);
	Run(World, 4.0);
	const FUtterance* Babble = LastSaidBy(World, Id);
	SIM_CHECK(Babble != nullptr && Babble->bBabble && Babble->WordCount == 1);
	SIM_CHECK(Babble != nullptr && SimWords::Length(Babble->Words[0]) == 4);
	// A babble is not a word: it learns nothing from itself.
	SIM_CHECK(WordsOf(World, Id).GetWordCount() == 0);

	// Once it has a word for hunger it says that.
	HearMany(World.FindCreature(Id)->Creature.GetWords(), "hungry", 14, [](int Time) { return Feeling(EDrive::Hunger, Time); });
	Run(World, 6.0);
	const FUtterance* Plain = LastSaidBy(World, Id);
	SIM_CHECK(Plain != nullptr && !Plain->bBabble && Plain->WordCount == 1 && Str(Plain->Words[0]) == "hungry");

	// And once it knows its name it says its name first.
	FHearingContext Named;
	Named.bOwnName = true;
	for (int Time = 0; Time < 12; ++Time)
	{
		World.FindCreature(Id)->Creature.GetWords().Hear("pip", Named, FWordRules());
	}
	Run(World, 6.0);
	const FUtterance* Full = LastSaidBy(World, Id);
	SIM_CHECK(Full != nullptr && Full->WordCount == 2 && Str(Full->Words[0]) == "pip" && Str(Full->Words[1]) == "hungry");
	// It speaks no faster than once every three seconds.
	SIM_CHECK(World.FindCreature(Id)->TimesSpoken >= 4 && World.FindCreature(Id)->TimesSpoken <= 6);
}

SIM_TEST(Words_CreaturesPickUpWordsFromEachOther)
{
	// One knows the word for fruit and says it whenever it looks at fruit.
	// The other knows nothing, and is looking at fruit too.
	FWorld World(68);
	const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
	const int Room = AddRoom(World);
	World.AddObject(Types.Fruit, Room, FVec2{1.0, 0.0});
	World.AddObject(Types.Fruit, Room, FVec2{1.0, 6.0});
	const int Teacher = AddCreatureFacing(World, BornKnowing(EObjectKind::Fruit, EAction::Speak), Room, FVec2{0.0, 0.0}, 0.0, 1);
	const int Pupil = AddCreatureFacing(World, QuietGenes(), Room, FVec2{0.0, 6.0}, 0.0, 2);
	// The teacher learned the word with a slip in it.
	HearMany(World.FindCreature(Teacher)->Creature.GetWords(), "froot", 14, [](int Time) { return LookingAt(EObjectKind::Fruit, Time); });

	bool bPupilSaidItBack = false;
	for (int Second = 0; Second < 60; ++Second)
	{
		Run(World, 1.0);
		Settle(World, Teacher);
		Settle(World, Pupil);
		const FUtterance* Said = LastSaidBy(World, Pupil);
		bPupilSaidItBack = bPupilSaidItBack || (Said != nullptr && Said->bSaidBack && Str(Said->Words[0]) == "froot");
	}
	SIM_CHECK(World.FindCreature(Teacher)->TimesSpoken >= 15);
	// The pupil has the word, mistake included, for the same thing.
	SIM_CHECK(Means(World, Pupil, "froot", EWordMeaning::Kind, K(EObjectKind::Fruit), 0.5));
	SIM_CHECK(bPupilSaidItBack);
	SIM_CHECK(World.FindCreature(Pupil)->Creature.GetWords().GetWord(0).TimesHeard >= 10);
}

SIM_TEST(Words_AWordCanStillComeToMeanRest)
{
	// A creature shown a toy while it stands still learns "toy", not "rest".
	FWordMemory Memory;
	const FWordRules Rules;
	FHeardResult Toy;
	for (int Time = 0; Time < 10; ++Time)
	{
		Toy = Memory.Hear("toy", Moment(K(EObjectKind::Toy), A(EAction::Rest), -1), Rules);
	}
	SIM_CHECK(Toy.Meaning == EWordMeaning::Kind && Toy.Index == K(EObjectKind::Toy) && Toy.Strength >= Rules.FirmStrength);

	// A word said whenever it rests, whatever it is looking at, comes to mean rest. It takes longer.
	int Needed = 0;
	FHeardResult Rest;
	while (Needed < 60 && !(Rest.Meaning == EWordMeaning::Action && Rest.Strength >= Rules.FirmStrength))
	{
		Rest = Memory.Hear("still", Doing(EAction::Rest, Needed), Rules);
		++Needed;
	}
	SIM_CHECK(Rest.Meaning == EWordMeaning::Action && Rest.Index == A(EAction::Rest));
	SIM_CHECK(Needed > 15 && Needed < 30);
}

SIM_TEST(Words_WhatAlreadyHasANameTakesANewWordSlowly)
{
	const FWordRules Rules;
	const auto TieOf = [](const FWordMemory& Memory, const char* Text, EWordMeaning Type, int Index)
	{
		const FWord& Found = Memory.GetWord(Memory.FindWord(Text));
		for (const FWordTie& Tie : Found.Ties)
		{
			if (Tie.Type == Type && Tie.Index == Index)
			{
				return Tie.Strength;
			}
		}
		return 0.0;
	};
	const FHearingContext PullingAToy = Moment(K(EObjectKind::Toy), A(EAction::Pull), -1);

	// With no word for the toy, "pull" said while it pulls a toy could mean either.
	FWordMemory Plain;
	HearMany(Plain, "pull", 10, [PullingAToy](int) { return PullingAToy; });
	SIM_CHECK(TieOf(Plain, "pull", EWordMeaning::Kind, K(EObjectKind::Toy)) == TieOf(Plain, "pull", EWordMeaning::Action, A(EAction::Pull)));

	// A creature that knows "toy" takes the same ten hearings to mean pulling.
	FWordMemory Knowing;
	HearMany(Knowing, "toy", 12, [](int Time) { return LookingAt(EObjectKind::Toy, Time); });
	const FHeardResult Pull = HearMany(Knowing, "pull", 10, [PullingAToy](int) { return PullingAToy; });
	SIM_CHECK(Pull.Meaning == EWordMeaning::Action && Pull.Index == A(EAction::Pull) && Pull.Strength >= Rules.FirmStrength);
	SIM_CHECK(TieOf(Knowing, "pull", EWordMeaning::Kind, K(EObjectKind::Toy)) < 0.4);

	// It works the other way round too: knowing "pull", a new word said
	// while it pulls a toy comes to mean the toy.
	FWordMemory Doer;
	HearMany(Doer, "pull", 12, [](int Time) { return Doing(EAction::Pull, Time); });
	const FHeardResult Ball = HearMany(Doer, "ball", 10, [PullingAToy](int) { return PullingAToy; });
	SIM_CHECK(Ball.Meaning == EWordMeaning::Kind && Ball.Index == K(EObjectKind::Toy) && Ball.Strength >= Rules.FirmStrength);

	// A second word for the toy can still be learned. It takes about twice as long.
	FWordMemory Twice;
	HearMany(Twice, "toy", 12, [](int Time) { return LookingAt(EObjectKind::Toy, Time); });
	int Lessons = 0;
	FHeardResult Second;
	while (Lessons < 40 && Second.Strength < Rules.FirmStrength)
	{
		Second = Twice.Hear("ball", LookingAt(EObjectKind::Toy, Lessons), Rules);
		++Lessons;
	}
	SIM_CHECK(Second.Meaning == EWordMeaning::Kind && Second.Index == K(EObjectKind::Toy));
	SIM_CHECK(Lessons >= 14 && Lessons <= 20);
}

SIM_TEST(Words_ItSaysWhatItIsAboutToDo)
{
	// Born knowing two things about a toy: speak, and failing that, push it.
	FCreatureGenes Genes = BornKnowing(EObjectKind::Toy, EAction::Speak);
	FInstinct Push;
	Push.Drive = SimBrain::NoDrive;
	Push.Kind = K(EObjectKind::Toy);
	Push.Action = EAction::Push;
	Push.Strength = 0.5;
	Genes.Instincts.Add(Push);

	FWorld World(81);
	const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
	const int Room = AddRoom(World);
	World.AddObject(Types.Toy, Room, FVec2{0.7, 0.0});
	const int Id = AddCreatureFacing(World, Genes, Room, FVec2{0.0, 0.0}, 0.0);

	// With no words it has nothing to say.
	Run(World, 5.0);
	Settle(World, Id);
	SIM_CHECK(LastSaidBy(World, Id) == nullptr);

	// Knowing the word for the thing, it names the thing.
	FWordMemory& Memory = World.FindCreature(Id)->Creature.GetWords();
	HearMany(Memory, "toy", 14, [](int Time) { return LookingAt(EObjectKind::Toy, Time); });
	Run(World, 4.0);
	Settle(World, Id);
	const FUtterance* Thing = LastSaidBy(World, Id);
	SIM_CHECK(Thing != nullptr && Thing->WordCount == 1 && Str(Thing->Words[0]) == "toy");

	// Knowing the word for the act as well, it says what it is about to do to what.
	HearMany(Memory, "push", 14, [](int Time) { return Doing(EAction::Push, Time); });
	Run(World, 4.0);
	Settle(World, Id);
	const FUtterance* Plan = LastSaidBy(World, Id);
	SIM_CHECK(Plan != nullptr && Plan->WordCount == 2 && Str(Plan->Words[0]) == "push" && Str(Plan->Words[1]) == "toy");

	// With a need as well, it takes turns: the need, then the plan.
	HearMany(Memory, "bored", 14, [](int Time) { return Feeling(EDrive::Boredom, Time); });
	int Needs = 0;
	int Plans = 0;
	for (int Turn = 0; Turn < 6; ++Turn)
	{
		World.FindCreature(Id)->Creature.GetChemistry().Set(EChemical::Boredom, 0.9);
		const int Before = World.FindCreature(Id)->TimesSpoken;
		for (int Step = 0; Step < 8 * StepsPerSecond && World.FindCreature(Id)->TimesSpoken == Before; ++Step)
		{
			World.Step();
			World.FindCreature(Id)->Creature.GetChemistry().Set(EChemical::Boredom, 0.9);
		}
		const FUtterance* Said = LastSaidBy(World, Id);
		if (Said != nullptr && Said->WordCount >= 1)
		{
			Needs += Str(Said->Words[static_cast<std::size_t>(Said->WordCount - 1)]) == "bored" ? 1 : 0;
			Plans += Str(Said->Words[0]) == "push" ? 1 : 0;
		}
	}
	SIM_CHECK(Needs == 3 && Plans == 3);
}

SIM_TEST(Words_ARewardAfterFollowingARequestMakesItReadierToFollow)
{
	// A quiet creature with a toy at its feet and a bed further off. It
	// knows the words for both, and the word for pushing.
	const auto Build = [](FWorld& World)
	{
		const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
		const int Room = AddRoom(World);
		World.AddObject(Types.Toy, Room, FVec2{0.7, 0.0});
		World.AddObject(Types.Bed, Room, FVec2{4.0, 0.0});
		const int Id = AddCreatureFacing(World, QuietGenes(), Room, FVec2{0.0, 0.0}, 0.0);
		FWordMemory& Memory = World.FindCreature(Id)->Creature.GetWords();
		HearMany(Memory, "toy", 14, [](int Time) { return LookingAt(EObjectKind::Toy, Time); });
		HearMany(Memory, "bed", 14, [](int Time) { return LookingAt(EObjectKind::Bed, Time); });
		HearMany(Memory, "push", 14, [](int Time) { return Doing(EAction::Push, Time); });
		World.MoveHand(Room, FVec2{0.0, 1.0});
		return Id;
	};
	// How hard "push" nudges: the most its favourite act owes to the word in the next second.
	const auto PushNudge = [](FWorld& World, int Id)
	{
		World.Say("push");
		double Most = 0.0;
		for (int Step = 0; Step < StepsPerSecond; ++Step)
		{
			World.Step();
			const double Nudge = World.FindCreature(Id)->Creature.GetBrain().GetOutput().WordNudge;
			Most = Nudge > Most ? Nudge : Most;
		}
		return Most;
	};

	// One that has never been rewarded for doing as asked.
	FWorld Fresh(82);
	const int FreshId = Build(Fresh);
	Run(Fresh, 8.0);
	const double Plain = PushNudge(Fresh, FreshId);
	SIM_CHECK(Plain > 0.2 && Plain < 0.4);
	SIM_CHECK(Fresh.FindCreature(FreshId)->Creature.GetHeeding() == 0.0);

	FWorld World(82);
	const int Id = Build(World);
	const FCreature& Creature = World.FindCreature(Id)->Creature;
	// Runs until the last word has let go of it and it is looking at the toy again.
	const auto BackToTheToy = [&World, &Creature]()
	{
		for (int Step = 0; Step < 30 * StepsPerSecond && (Step < 8 * StepsPerSecond || Creature.GetFocusKind() != K(EObjectKind::Toy)); ++Step)
		{
			World.Step();
		}
		return Creature.GetFocusKind() == K(EObjectKind::Toy) && !Creature.IsFollowingRequest();
	};
	SIM_CHECK(BackToTheToy());
	SIM_CHECK(Creature.GetHeeding() == 0.0);

	// A scratch with nothing asked teaches it nothing about requests.
	SIM_CHECK(World.Scratch(Id));
	SIM_CHECK(BackToTheToy());
	SIM_CHECK(Creature.GetHeeding() == 0.0);

	// A word said over what it is looking at anyway is naming, and asks nothing.
	World.Say("toy");
	Run(World, 0.5);
	SIM_CHECK(!Creature.IsFollowingRequest());
	SIM_CHECK(World.Scratch(Id));
	SIM_CHECK(BackToTheToy());
	SIM_CHECK(Creature.GetHeeding() == 0.0);

	// Asked to look at the bed, it does. That alone changes nothing either.
	World.Say("bed");
	Run(World, 0.5);
	SIM_CHECK(Creature.GetFocusKind() == K(EObjectKind::Bed) && Creature.IsFollowingRequest());
	SIM_CHECK(BackToTheToy());
	SIM_CHECK(Creature.GetHeeding() == 0.0);

	// Scratched for doing as asked, it is a little readier each time.
	World.Say("bed");
	Run(World, 0.5);
	SIM_CHECK(World.Scratch(Id));
	SIM_CHECK(BackToTheToy());
	const double Once = Creature.GetHeeding();
	SIM_CHECK(Once > 0.06 && Once < 0.1);

	// About ten rewarded requests bring it halfway, and thirty nearly all the way.
	int Scratches = 1;
	double AfterTen = 0.0;
	for (int Time = 1; Time < 30; ++Time)
	{
		World.Say("bed");
		Run(World, 0.5);
		Scratches += Creature.IsFollowingRequest() && World.Scratch(Id) ? 1 : 0;
		BackToTheToy();
		AfterTen = Time == 9 ? Creature.GetHeeding() : AfterTen;
	}
	SIM_CHECK(Scratches == 30);
	SIM_CHECK(AfterTen > 0.45 && AfterTen < 0.65);
	SIM_CHECK(Creature.GetHeeding() > 0.85 && Creature.GetHeeding() <= 1.0);

	// A slap for doing as asked takes some of that away.
	const double Ready = Creature.GetHeeding();
	World.Say("bed");
	Run(World, 0.5);
	SIM_CHECK(Creature.IsFollowingRequest() && World.Slap(Id));
	Run(World, 10.0);
	const double Slapped = Creature.GetHeeding();
	SIM_CHECK(Slapped < Ready * 0.85 && Slapped > Ready * 0.6);

	// It shows on the creature's card.
	FCreatureCard Card;
	SIM_CHECK(SimInspect::ReadCard(World, Id, Card) && Card.Heeding == Slapped);

	// Every word it knows now nudges harder: up to three times as hard for
	// an act. Still no word is a command.
	const double Readier = PushNudge(World, Id);
	SIM_CHECK(Readier > Plain * (1.0 + 2.0 * Slapped) * 0.95 && Readier < Plain * 3.01);
}

SIM_TEST(Words_AWeakCreatureCallsOutItsHungerOrItsPain)
{
	// What one creature says over two minutes, with its health and its needs held where the test wants them.
	struct FHeard
	{
		int Calls = 0;
		int Babbles = 0;
		int Spoken = 0;
		int StepsSpeaking = 0;
		std::string LastWord;
		int OtherLearned = 0;
	};
	const auto Listen = [](double Health, double Hunger, double Pain, bool bKnowsTheWord)
	{
		FWorld World(93);
		SimWorldKit::AddStandardTypes(World);
		const int Room = AddRoom(World);
		const int Id = AddCreatureFacing(World, QuietGenes(), Room, FVec2{0.0, 0.0}, 0.0);
		const int Other = AddCreatureFacing(World, QuietGenes(), Room, FVec2{2.0, 0.0}, 0.0, 2);
		if (bKnowsTheWord)
		{
			HearMany(World.FindCreature(Id)->Creature.GetWords(), "hungry", 14, [](int Time) { return Feeling(EDrive::Hunger, Time); });
		}
		FHeard Heard;
		std::int64_t LastStep = -1;
		for (int Step = 0; Step < 120 * StepsPerSecond; ++Step)
		{
			FChemistry& Chemistry = World.FindCreature(Id)->Creature.GetChemistry();
			Chemistry.Set(EChemical::Health, Health);
			Chemistry.Set(EChemical::Hunger, Hunger);
			Chemistry.Set(EChemical::Pain, Pain);
			Chemistry.Set(EChemical::Tiredness, 0.0);
			Chemistry.Set(EChemical::Boredom, 0.0);
			World.Step();
			Heard.StepsSpeaking += World.FindCreature(Id)->Creature.GetAction() == EAction::Speak ? 1 : 0;
			for (int Index = 0; Index < World.GetUtteranceCount(); ++Index)
			{
				const FUtterance& Said = World.GetUtteranceAt(Index);
				if (Said.SpeakerId == Id && Said.Step > LastStep)
				{
					LastStep = Said.Step;
					Heard.Calls += Said.bCall ? 1 : 0;
					Heard.Babbles += Said.bBabble ? 1 : 0;
					Heard.LastWord = Str(Said.Words[static_cast<std::size_t>(Said.WordCount - 1)]);
				}
			}
		}
		Heard.Spoken = World.FindCreature(Id)->TimesSpoken;
		Heard.OtherLearned = World.FindCreature(Other)->Creature.GetWords().GetWordCount();
		return Heard;
	};

	// In good health it says nothing of its hunger unless it chooses to speak, and this one never does.
	const FHeard Well = Listen(1.0, 0.9, 0.0, true);
	SIM_CHECK(Well.Calls == 0 && Well.Spoken == 0);

	// Close to death it calls out every fifteen seconds: its word for hunger. It does not stop what it is doing to call.
	const FHeard Dying = Listen(0.01, 0.9, 0.0, true);
	SIM_CHECK(Dying.Calls >= 7 && Dying.Calls <= 8);
	SIM_CHECK(Dying.Spoken == Dying.Calls && Dying.Babbles == 0);
	SIM_CHECK(Dying.LastWord == "hungry");
	SIM_CHECK(Dying.StepsSpeaking == 0);
	// The creature beside it hears the word, as it hears any other.
	SIM_CHECK(Dying.OtherLearned == 1);

	// Half as weak, it calls half as often.
	const FHeard Weak = Listen(0.25, 0.9, 0.0, true);
	SIM_CHECK(Weak.Calls >= 3 && Weak.Calls <= 4);

	// With no word for what it feels, it babbles.
	const FHeard Wordless = Listen(0.01, 0.2, 0.9, false);
	SIM_CHECK(Wordless.Calls >= 7 && Wordless.Babbles == Wordless.Calls);

	// Weak and wanting nothing, it is quiet.
	const FHeard Quiet = Listen(0.01, 0.0, 0.0, true);
	SIM_CHECK(Quiet.Calls == 0 && Quiet.Spoken == 0);
}
