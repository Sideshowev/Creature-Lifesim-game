#include "SimCreature.h"

#include "SimClock.h"

#include <cmath>
#include <cstddef>

namespace
{
	// How much tiredness one that dropped off worn out sleeps off before pain can wake it.
	// About a minute.
	constexpr double WornOutSleepsOff = 0.05;
}

FCreature::FCreature(const FCreatureGenes& InGenes, std::uint64_t Seed, std::uint64_t Stream)
	: Genes(InGenes)
	, Chemistry(InGenes.Chemistry)
	, Brain(InGenes.Brain)
	, Random(Seed, Stream)
{
	// The lessons it is born knowing.
	WireInstincts(Genes.Instincts);
}

FCreature::FCreature(const FGenome& InGenome, ESex InSex, std::uint64_t Seed, std::uint64_t Stream)
	: Genes(SimGenome::Express(InGenome, InSex, ELifeStage::Baby))
	, Chemistry(Genes.Chemistry)
	, Brain(Genes.Brain)
	, Random(Seed, Stream)
	, Genome(InGenome)
	, bHasGenome(true)
	, Sex(InSex)
	, Stage(ELifeStage::Baby)
	, Maturity(0.0)
{
	WireInstincts(Genes.Instincts);
}

void FCreature::WireInstincts(const FInstinctSet& Lessons)
{
	for (int Index = 0; Index < Lessons.InstinctCount; ++Index)
	{
		Brain.AddInstinct(Lessons.Instincts[static_cast<std::size_t>(Index)]);
	}
	for (int Index = 0; Index < Lessons.AttentionPullCount; ++Index)
	{
		const FAttentionInstinct& Pull = Lessons.AttentionPulls[static_cast<std::size_t>(Index)];
		Brain.AddAttentionInstinct(Pull.Drive, Pull.Kind, Pull.Strength);
	}
}

void FCreature::UpdateStage()
{
	const double Age = Chemistry.Get(EChemical::Age);

	// A stage starts when the age chemical reaches the point set in the genome.
	// Age never falls, so a creature never goes back a stage.
	ELifeStage Now = ELifeStage::Baby;
	if (Age >= Genes.Stages.OldAtAge)
	{
		Now = ELifeStage::Old;
	}
	else if (Age >= Genes.Stages.AdultAtAge)
	{
		Now = ELifeStage::Adult;
	}
	else if (Age >= Genes.Stages.ChildAtAge)
	{
		Now = ELifeStage::Child;
	}

	if (static_cast<int>(Now) > static_cast<int>(Stage))
	{
		// The lessons that switch on at each stage it has now reached.
		for (int Next = static_cast<int>(Stage) + 1; Next <= static_cast<int>(Now); ++Next)
		{
			WireInstincts(SimGenome::InstinctsSwitchingOnAt(Genome, Sex, static_cast<ELifeStage>(Next)));
		}

		// A child that grows into an adult is not ready for young at once.
		// She comes into condition the way a mother recovers: only while
		// she is well fed. A creature that is put into the world full
		// grown has had that time already.
		const bool bComesOfAge = Stage == ELifeStage::Child && Now == ELifeStage::Adult && Sex == ESex::Female;

		// The numbers for the new stage. Nothing it has learned is touched.
		Stage = Now;
		Genes = SimGenome::Express(Genome, Sex, Stage);
		if (bComesOfAge)
		{
			RestSecondsLeft = Genes.Breeding.RestAfterLayingSeconds * Genes.Breeding.ComingOfAgeShare;
			RestLongestSecondsLeft = RestSecondsLeft * Genes.Breeding.RestAtMostTimes;
		}
		Chemistry.SetGenes(Genes.Chemistry);
		Brain.SetGenes(Genes.Brain);
	}

	const double AdultAt = Genes.Stages.AdultAtAge;
	Maturity = AdultAt > 0.0 ? Age / AdultAt : 1.0;
	if (Maturity > 1.0)
	{
		Maturity = 1.0;
	}

	const double OldAt = Genes.Stages.OldAtAge;
	OldAge = 0.0;
	if (Age >= OldAt)
	{
		OldAge = OldAt < 1.0 ? (Age - OldAt) / (1.0 - OldAt) : 1.0;
		if (OldAge > 1.0)
		{
			OldAge = 1.0;
		}
	}
}

void FCreature::Step(const FCreatureSenses& Senses)
{
	bDecidedThisStep = false;
	if (Chemistry.IsDead())
	{
		return;
	}

	// Growing up and growing old.
	if (bHasGenome)
	{
		UpdateStage();
	}
	else
	{
		Maturity = Senses.Maturity;
	}

	// A mother's egg and her rest after laying, awake or asleep.
	if (bCarryingEgg && CarrySecondsLeft > 0.0)
	{
		CarrySecondsLeft -= FSimClock::StepSeconds;
	}
	if (RestSecondsLeft > 0.0)
	{
		const FBreedingGenes& Breeding = Genes.Breeding;
		const bool bWellFed = Chemistry.Get(EChemical::Energy) >= Breeding.RecoverNeedsEnergy;
		RestSecondsLeft += FSimClock::StepSeconds * (bWellFed ? -Breeding.RecoverWhenFed : Breeding.RecoverLostWhenNot);
		RestSecondsLeft = RestSecondsLeft > Breeding.RestAfterLayingSeconds ? Breeding.RestAfterLayingSeconds : RestSecondsLeft;
		RestLongestSecondsLeft -= FSimClock::StepSeconds;
		if (RestLongestSecondsLeft <= 0.0)
		{
			RestSecondsLeft = 0.0;
		}
	}

	const EAction Action = Brain.GetOutput().Action;
	const double Tiredness = Chemistry.GetDrive(EDrive::Tiredness);

	// Falling asleep and waking.
	// Pain that would wake it also keeps it from dozing off. Without that, one that
	// was hurt and tired fell asleep and woke at every other step. Only when it is
	// worn out does it sleep through the pain, and then for a short while at least.
	const bool bTooSore = Chemistry.Get(EChemical::Pain) > Genes.WakeWhenPainAbove;
	if (bSleeping)
	{
		const bool bWornOut = Tiredness > Genes.Chemistry.ForceSleepAt - WornOutSleepsOff;
		if (Tiredness <= Genes.WakeWhenTirednessBelow || (bTooSore && !bWornOut))
		{
			bSleeping = false;
		}
	}
	else
	{
		// A tired creature that keeps resting dozes off.
		const bool bTired = Tiredness >= Genes.SleepNeedsTiredness;
		TiredRestSteps = (bTired && Action == EAction::Rest) ? TiredRestSteps + 1 : 0;
		const bool bDozedOff = TiredRestSteps >= static_cast<int>(Genes.RestToSleepSeconds * FSimClock::StepsPerSecond);

		const bool bChoseSleep = bTired && Action == EAction::Sleep && (!Senses.bInWorld || Senses.bMaySleep);
		const bool bMayDoze = bDozedOff && (!Senses.bInWorld || Senses.bMaySleep);
		if (Chemistry.MustSleep() || (!bTooSore && (bMayDoze || bChoseSleep)))
		{
			bSleeping = true;
			TiredRestSteps = 0;
		}
	}

	// The body: what the creature is doing changes its chemistry.
	FBodyState Body;
	Body.bSleeping = bSleeping;
	Body.bResting = !bSleeping && Action == EAction::Rest;
	Body.bMoving = !bSleeping && (Senses.bInWorld
		? Senses.bWalked
		: (Action == EAction::Come || Action == EAction::Run || Action == EAction::Wander));
	Body.bOnBed = Senses.bOnBed;
	{
		const double Fruit = Senses.Nearness[static_cast<std::size_t>(EObjectKind::Fruit)];
		const double Food = Senses.Nearness[static_cast<std::size_t>(EObjectKind::Food)];
		const int Focus = Brain.GetOutput().FocusKind;
		const bool bFocusIsFood = (Focus == static_cast<int>(EObjectKind::Fruit) && Fruit > 0.0)
			|| (Focus == static_cast<int>(EObjectKind::Food) && Food > 0.0);
		const bool bNoFoodAbout = !(Fruit > 0.0) && !(Food > 0.0);
		Body.bAfterFood = !bSleeping && ((Action == EAction::Eat && bFocusIsFood) || (Action == EAction::Wander && bNoFoodAbout));
	}
	Body.bAdult = bHasGenome ? Stage == ELifeStage::Adult : Maturity >= 1.0;
	Body.OldAge = OldAge;
	Body.bCarryingEgg = bCarryingEgg;
	Body.bMotherResting = bCarryingEgg || RestSecondsLeft > 0.0;
	Body.HazardNearness = Senses.bInWorld ? Senses.Danger : Senses.Nearness[static_cast<std::size_t>(EObjectKind::Hazard)];
	Body.Darkness = Senses.bInWorld ? Senses.Darkness : 0.0;

	// Wariness fades slowly. What is left of it above what a creature
	// shrugs off, times how near the thing is, is how much it dreads it.
	const FReactionGenes& Reactions = Genes.Reactions;
	const double WarinessKeep = Reactions.WarinessHalfLifeHours > 0.0
		? std::pow(0.5, FSimClock::StepSeconds / (Reactions.WarinessHalfLifeHours * 3600.0))
		: 0.0;
	const double Room = 1.0 - Reactions.WarinessTolerated;
	std::array<double, SimTypes::ObjectKindCount> DreadOf{};
	Dread = 0.0;
	for (std::size_t Kind = 0; Kind < Wariness.size(); ++Kind)
	{
		if (Wariness[Kind] <= 0.0)
		{
			continue;
		}
		Wariness[Kind] *= WarinessKeep;
		if (!bSleeping && Room > 0.0 && Wariness[Kind] > Reactions.WarinessTolerated)
		{
			DreadOf[Kind] = (Wariness[Kind] - Reactions.WarinessTolerated) / Room * Senses.Nearness[Kind];
			Dread = DreadOf[Kind] > Dread ? DreadOf[Kind] : Dread;
		}
	}
	Body.Dread = Dread;
	Chemistry.Step(Body);

	if (Chemistry.IsDead())
	{
		return;
	}

	// The brain: what the creature feels and notices becomes one action.
	FBrainInputs Inputs;
	for (int Drive = 0; Drive < SimTypes::DriveCount; ++Drive)
	{
		Inputs.Drives[static_cast<std::size_t>(Drive)] = Chemistry.GetDrive(static_cast<EDrive>(Drive));
		Inputs.DriveRelief[static_cast<std::size_t>(Drive)] = Chemistry.GetRelief(static_cast<EDrive>(Drive));
	}
	Inputs.Nearness = Senses.Nearness;
	Inputs.ExtraPull = Senses.ExtraPull;
	for (std::size_t Kind = 0; Kind < DreadOf.size(); ++Kind)
	{
		Inputs.ExtraPull[Kind] += Reactions.WaryPull * DreadOf[Kind];
	}
	// A hazard frightens every creature. Anything else frightens it once it
	// has been hurt by that thing, and until it has all but forgotten.
	constexpr double Forgotten = 0.05;
	for (std::size_t Kind = 0; Kind < Wariness.size(); ++Kind)
	{
		Inputs.bFrightening[Kind] = Kind == static_cast<std::size_t>(EObjectKind::Hazard) || Wariness[Kind] > Forgotten;
	}
	Inputs.AttentionNudge = Senses.AttentionNudge;
	Inputs.ActionNudge = Senses.ActionNudge;

	// Words it has just heard go on nudging for a moment, and then let go.
	const double NudgeKeep = WordRules.NudgeHalfLifeSeconds > 0.0
		? std::pow(0.5, FSimClock::StepSeconds / WordRules.NudgeHalfLifeSeconds)
		: 0.0;
	for (std::size_t Kind = 0; Kind < HeardKindPull.size(); ++Kind)
	{
		Inputs.AttentionNudge[Kind] += HeardKindPull[Kind];
		HeardKindPull[Kind] = HeardKindPull[Kind] > 0.001 ? HeardKindPull[Kind] * NudgeKeep : 0.0;
		AskedKind[Kind] = AskedKind[Kind] > 0.001 ? AskedKind[Kind] * NudgeKeep : 0.0;
	}
	for (std::size_t Nudged = 0; Nudged < HeardActionNudge.size(); ++Nudged)
	{
		Inputs.ActionNudge[Nudged] += HeardActionNudge[Nudged];
		HeardActionNudge[Nudged] = HeardActionNudge[Nudged] > 0.001 ? HeardActionNudge[Nudged] * NudgeKeep : 0.0;
		AskedAction[Nudged] = AskedAction[Nudged] > 0.001 ? AskedAction[Nudged] * NudgeKeep : 0.0;
	}

	// Words it neither hears nor says fade, a minute at a time.
	if (++StepsSinceWordFade >= 60 * FSimClock::StepsPerSecond)
	{
		StepsSinceWordFade = 0;
		Words.Fade(1.0 / 60.0, WordRules);
	}
	Inputs.Reward = Chemistry.Get(EChemical::Reward);
	Inputs.Punishment = Chemistry.Get(EChemical::Punishment);
	Inputs.Maturity = Maturity;
	Inputs.bSleeping = bSleeping;

	// Following requests. A reward that comes while it does what a word
	// asked, or just after, makes it readier to follow words. A punishment
	// makes it less ready. Like the brain, it goes by rises, so a level
	// that only lingers teaches nothing.
	const double RewardRise = Inputs.Reward - RewardSeen;
	const double PunishmentRise = Inputs.Punishment - PunishmentSeen;
	RewardSeen = Inputs.Reward;
	PunishmentSeen = Inputs.Punishment;
	if (RequestMark > 0.0 && WordRules.StandardTouch > 0.0)
	{
		if (RewardRise > 0.0)
		{
			const double Share = WordRules.HeedPerReward * RewardRise / WordRules.StandardTouch * RequestMark;
			Heeding += (Share < 1.0 ? Share : 1.0) * (1.0 - Heeding);
		}
		if (PunishmentRise > 0.0)
		{
			const double Share = WordRules.HeedLostPerPunishment * PunishmentRise / WordRules.StandardTouch * RequestMark;
			Heeding -= (Share < 1.0 ? Share : 1.0) * Heeding;
		}
	}
	Heeding *= std::pow(WordRules.HeedKeepPerHour, FSimClock::StepSeconds / 3600.0);

	bDecidedThisStep = Brain.Step(Inputs, Random).bNewDecision;

	if (IsFollowingRequest())
	{
		RequestMark = 1.0;
	}
	else
	{
		RequestMark = WordRules.RequestMarkHalfLifeSeconds > 0.0 && RequestMark > 0.001
			? RequestMark * std::pow(0.5, FSimClock::StepSeconds / WordRules.RequestMarkHalfLifeSeconds)
			: 0.0;
	}
}

double FCreature::GetHeeding() const
{
	return Heeding;
}

double FCreature::GetWeakness() const
{
	const double Below = Genes.Reactions.WeakBelowHealth;
	const double Health = Chemistry.Get(EChemical::Health);
	if (Chemistry.IsDead() || Below <= 0.0 || Health >= Below)
	{
		return 0.0;
	}
	return (Below - Health) / Below;
}

double FCreature::GetJoy() const
{
	const double From = Genes.Reactions.JoyFadesFromHunger;
	const double Hunger = Chemistry.GetDrive(EDrive::Hunger);
	return Hunger <= From || From >= 1.0 ? 1.0 : (1.0 - Hunger) / (1.0 - From);
}

bool FCreature::IsFollowingRequest() const
{
	if (bSleeping || Chemistry.IsDead())
	{
		return false;
	}
	const FBrainOutput& Now = Brain.GetOutput();
	const std::size_t Act = static_cast<std::size_t>(Now.Action);
	if (Act < AskedAction.size() && AskedAction[Act] >= WordRules.RequestNeedsNudge)
	{
		return true;
	}
	return Now.FocusKind >= 0 && static_cast<std::size_t>(Now.FocusKind) < AskedKind.size()
		&& AskedKind[static_cast<std::size_t>(Now.FocusKind)] >= WordRules.RequestNeedsNudge;
}

EAction FCreature::GetAction() const
{
	return Brain.GetOutput().Action;
}

int FCreature::GetFocusKind() const
{
	return Brain.GetOutput().FocusKind;
}

bool FCreature::DecidedThisStep() const
{
	return bDecidedThisStep;
}

bool FCreature::IsSleeping() const
{
	return bSleeping;
}

bool FCreature::IsDead() const
{
	return Chemistry.IsDead();
}

const FCreatureGenes& FCreature::GetGenes() const
{
	return Genes;
}

bool FCreature::HasGenome() const
{
	return bHasGenome;
}

const FGenome& FCreature::GetGenome() const
{
	return Genome;
}

ESex FCreature::GetSex() const
{
	return Sex;
}

ELifeStage FCreature::GetStage() const
{
	return Stage;
}

double FCreature::GetMaturity() const
{
	return Maturity;
}

double FCreature::GetOldAge() const
{
	return OldAge;
}

bool FCreature::IsBreedingAge() const
{
	return bHasGenome ? Stage == ELifeStage::Adult : Maturity >= 1.0;
}

bool FCreature::IsReadyToMate() const
{
	if (Chemistry.IsDead() || bSleeping || !IsBreedingAge())
	{
		return false;
	}
	if (Sex == ESex::Female && (bCarryingEgg || RestSecondsLeft > 0.0))
	{
		return false;
	}
	return Chemistry.GetDrive(EDrive::UrgeToMate) >= Genes.Breeding.MateUrgeNeeded
		&& Chemistry.Get(EChemical::Health) >= Genes.Chemistry.UrgeMinHealth
		&& Chemistry.Get(EChemical::Energy) >= Genes.Chemistry.UrgeMinEnergy;
}

void FCreature::Mated()
{
	Chemistry.Set(EChemical::UrgeToMate, 0.0);
}

bool FCreature::Conceive(const FGenome& Father, double FemaleChance)
{
	if (!bHasGenome || Sex != ESex::Female || bCarryingEgg || RestSecondsLeft > 0.0 || Chemistry.IsDead())
	{
		return false;
	}
	EggGenome = SimGenome::MakeChild(Genome, Father, Random);
	EggSex = Random.NextChance(FemaleChance) ? ESex::Female : ESex::Male;
	bCarryingEgg = true;
	CarrySecondsLeft = Genes.Breeding.CarryEggSeconds;
	return true;
}

bool FCreature::IsCarryingEgg() const
{
	return bCarryingEgg;
}

double FCreature::GetCarrySecondsLeft() const
{
	return bCarryingEgg && CarrySecondsLeft > 0.0 ? CarrySecondsLeft : 0.0;
}

double FCreature::GetRestSecondsLeft() const
{
	return RestSecondsLeft > 0.0 ? RestSecondsLeft : 0.0;
}

bool FCreature::HasEggToLay() const
{
	return bCarryingEgg && CarrySecondsLeft <= 0.0 && !Chemistry.IsDead();
}

bool FCreature::LayEgg(FGenome& OutChild, ESex& OutSex)
{
	if (!HasEggToLay())
	{
		return false;
	}
	OutChild = EggGenome;
	OutSex = EggSex;
	bCarryingEgg = false;
	CarrySecondsLeft = 0.0;
	RestSecondsLeft = Genes.Breeding.RestAfterLayingSeconds;
	RestLongestSecondsLeft = Genes.Breeding.RestAfterLayingSeconds * Genes.Breeding.RestAtMostTimes;
	return true;
}

bool FCreature::IsLaying() const
{
	if (Sex != ESex::Female || Chemistry.IsDead())
	{
		return false;
	}
	// Her rest may stand still, but the longest it can take always runs down.
	const FBreedingGenes& Breeding = Genes.Breeding;
	return bCarryingEgg ? CarrySecondsLeft < SettleToLaySeconds
		: RestSecondsLeft > 0.0 && RestLongestSecondsLeft > Breeding.RestAfterLayingSeconds * Breeding.RestAtMostTimes - StaysByEggSeconds;
}

void FCreature::HurtBy(EObjectKind Kind, double Pain)
{
	const std::size_t At = static_cast<std::size_t>(Kind);
	if (At >= Wariness.size() || Pain <= 0.0 || Chemistry.IsDead())
	{
		return;
	}
	const double Raised = Wariness[At] + Genes.Reactions.WarinessPerPain * Pain;
	Wariness[At] = Raised > 1.0 ? 1.0 : Raised;
}

void FCreature::SoothedBy(EObjectKind Kind)
{
	const std::size_t At = static_cast<std::size_t>(Kind);
	if (At >= Wariness.size() || Chemistry.IsDead())
	{
		return;
	}
	const double Eased = Wariness[At] - Genes.Reactions.WarinessEasedPerScratch;
	Wariness[At] = Eased < 0.0 ? 0.0 : Eased;
}

double FCreature::GetWariness(EObjectKind Kind) const
{
	const std::size_t At = static_cast<std::size_t>(Kind);
	return At < Wariness.size() ? Wariness[At] : 0.0;
}

double FCreature::GetDread() const
{
	return Dread;
}

FHeardResult FCreature::HearWord(const char* Text, bool bPraised, bool bScolded, bool bOwnName, bool bShown)
{
	if (Chemistry.IsDead() || bSleeping)
	{
		return FHeardResult();
	}

	FHearingContext Context;
	Context.FocusKind = Brain.GetOutput().FocusKind >= 0 ? Brain.GetOutput().FocusKind : -1;
	Context.Action = static_cast<int>(Brain.GetOutput().Action);
	double Strongest = WordRules.DriveNeeded;
	for (int Drive = 0; Drive < SimTypes::DriveCount; ++Drive)
	{
		const double Level = Chemistry.GetDrive(static_cast<EDrive>(Drive));
		if (Level >= Strongest)
		{
			Strongest = Level;
			Context.Drive = Drive;
		}
	}
	Context.bPraised = bPraised;
	Context.bScolded = bScolded;
	Context.bOwnName = bOwnName;
	Context.bShown = bShown;
	// Babies learn fastest: the same number that speeds every other lesson.
	const double StandardLearnRate = FBrainGenes().LearnRate;
	Context.LearnScale = StandardLearnRate > 0.0 ? Genes.Brain.LearnRate / StandardLearnRate : 1.0;

	// What the word meant to it before this hearing is what it answers to.
	const int Known = Words.FindWord(Text);
	EWordMeaning Meaning = EWordMeaning::None;
	int Index = -1;
	double Strength = 0.0;
	if (Words.BestMeaning(Known, Meaning, Index, Strength) && Strength >= WordRules.AnswerStrength)
	{
		if (Meaning == EWordMeaning::Kind && Index >= 0 && Index < SimTypes::ObjectKindCount)
		{
			double& Pull = HeardKindPull[static_cast<std::size_t>(Index)];
			const double New = WordRules.KindPull * Strength * (1.0 + WordRules.KindHeedGain * Heeding);
			Pull = New > Pull ? New : Pull;
			if (Context.FocusKind != Index)
			{
				// It was looking elsewhere, so this asks something of it.
				double& Asked = AskedKind[static_cast<std::size_t>(Index)];
				Asked = New > Asked ? New : Asked;
			}
		}
		else if (Meaning == EWordMeaning::Action && Index >= 0 && Index < SimTypes::ActionCount)
		{
			double& Nudge = HeardActionNudge[static_cast<std::size_t>(Index)];
			const double New = WordRules.ActionNudge * Strength * (1.0 + WordRules.ActionHeedGain * Heeding);
			Nudge = New > Nudge ? New : Nudge;
			if (Context.Action != Index)
			{
				double& Asked = AskedAction[static_cast<std::size_t>(Index)];
				Asked = New > Asked ? New : Asked;
			}
		}
		else if (Meaning == EWordMeaning::Praise && !bPraised)
		{
			// Like a trainer's clicker: the word alone is a mild reward.
			Chemistry.Add(EChemical::Reward, Genes.Reactions.PraiseReward * Strength * GetJoy());
		}
		else if (Meaning == EWordMeaning::Scold && !bScolded)
		{
			Chemistry.Add(EChemical::Punishment, Genes.Reactions.ScoldPunishment * Strength);
		}
	}

	return Words.Hear(Text, Context, WordRules);
}

int FCreature::SayNeed(int Need, FWordText* Out, int Max, bool& bOutBabble)
{
	int Said = 0;
	const int NeedWord = Words.WordFor(EWordMeaning::Drive, Need, WordRules);
	if (NeedWord >= 0)
	{
		for (const int WordIndex : {Words.WordFor(EWordMeaning::OwnName, 0, WordRules), NeedWord})
		{
			if (WordIndex >= 0 && Said < Max)
			{
				Out[Said++] = Words.GetWord(WordIndex).Text;
				Words.NoteSaid(WordIndex);
			}
		}
		return Said;
	}
	// A strong need and no word for it: it babbles, so the caretaker
	// can see that it wants to say something.
	static const char* const Sounds[6] = {"ba", "da", "ma", "gu", "na", "bo"};
	FWordText Babble{};
	const char* First = Sounds[Random.NextInt(6)];
	const char* Second = Sounds[Random.NextInt(6)];
	Babble[0] = First[0];
	Babble[1] = First[1];
	Babble[2] = Second[0];
	Babble[3] = Second[1];
	Out[Said++] = Babble;
	bOutBabble = true;
	return Said;
}

int FCreature::ComposeCall(FWordText* Out, int Max, bool& bOutBabble)
{
	bOutBabble = false;
	if (Out == nullptr || Max <= 0 || Chemistry.IsDead() || IsSleeping())
	{
		return 0;
	}
	const double Hunger = Chemistry.GetDrive(EDrive::Hunger);
	const double Pain = Chemistry.GetDrive(EDrive::Pain);
	const EDrive Worse = Pain > Hunger ? EDrive::Pain : EDrive::Hunger;
	if (Chemistry.GetDrive(Worse) < WordRules.SpeakDriveNeeded)
	{
		return 0;
	}
	return SayNeed(static_cast<int>(Worse), Out, Max, bOutBabble);
}

int FCreature::ComposeSpeech(FWordText* Out, int Max, bool& bOutBabble)
{
	bOutBabble = false;
	if (Out == nullptr || Max <= 0 || Chemistry.IsDead() || bSleeping)
	{
		return 0;
	}
	int Said = 0;
	const auto Say = [this, Out, Max, &Said](int WordIndex)
	{
		if (WordIndex >= 0 && Said < Max)
		{
			Out[Said++] = Words.GetWord(WordIndex).Text;
			Words.NoteSaid(WordIndex);
		}
	};

	// Its strongest need, if it is strong enough to speak of.
	int Need = -1;
	double Strongest = WordRules.SpeakDriveNeeded;
	for (int Drive = 0; Drive < SimTypes::DriveCount; ++Drive)
	{
		const double Level = Chemistry.GetDrive(static_cast<EDrive>(Drive));
		if (Level >= Strongest)
		{
			Strongest = Level;
			Need = Drive;
		}
	}

	// What it is about to do: what it would be doing if it were not speaking.
	// Saying so tells the caretaker what there is to reward or punish.
	const FBrainOutput& Now = Brain.GetOutput();
	const EAction Intended = Now.Favourite != EAction::Speak ? Now.Favourite : Now.RunnerUp;
	const int ActWord = Intended != EAction::Speak
		? Words.WordFor(EWordMeaning::Action, static_cast<int>(Intended), WordRules) : -1;
	// Only an act done to a thing is said with the thing.
	const bool bActsOnThing = Intended == EAction::Come || Intended == EAction::Run || Intended == EAction::Push
		|| Intended == EAction::Pull || Intended == EAction::Eat || Intended == EAction::Get || Intended == EAction::Hit;
	const int ThingWord = Now.FocusKind >= 0 && (bActsOnThing || ActWord < 0)
		? Words.WordFor(EWordMeaning::Kind, Now.FocusKind, WordRules) : -1;
	const bool bHasPlan = ActWord >= 0 || ThingWord >= 0;

	if (Need >= 0 && !(bSpokeOfNeedLast && bHasPlan))
	{
		bSpokeOfNeedLast = true;
		return SayNeed(Need, Out, Max, bOutBabble);
	}

	bSpokeOfNeedLast = false;
	Say(ActWord);
	Say(ThingWord);
	return Said;
}

FWordMemory& FCreature::GetWords()
{
	return Words;
}

const FWordMemory& FCreature::GetWords() const
{
	return Words;
}

const FWordRules& FCreature::GetWordRules() const
{
	return WordRules;
}

FChemistry& FCreature::GetChemistry()
{
	return Chemistry;
}

const FChemistry& FCreature::GetChemistry() const
{
	return Chemistry;
}

FBrain& FCreature::GetBrain()
{
	return Brain;
}

const FBrain& FCreature::GetBrain() const
{
	return Brain;
}
