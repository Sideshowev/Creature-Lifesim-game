#include "SimInspect.h"

#include <cstddef>
#include <cstdio>

namespace
{
	std::size_t Idx(int Value)
	{
		return static_cast<std::size_t>(Value);
	}
}

bool SimInspect::ReadCard(const FWorld& World, int CreatureId, FCreatureCard& Out)
{
	const FWorldCreature* Body = World.FindCreature(CreatureId);
	if (Body == nullptr)
	{
		return false;
	}
	const FCreature& Creature = Body->Creature;
	const FChemistry& Chemistry = Creature.GetChemistry();

	FCreatureCard Card;
	Card.Id = Body->Id;
	Card.Sex = Creature.GetSex();
	Card.Stage = Creature.GetStage();
	Card.bDead = Creature.IsDead();
	Card.AgeHours = Chemistry.Get(EChemical::Age) * Creature.GetGenes().Chemistry.LifespanHours;
	Card.Health = Chemistry.Get(EChemical::Health);
	Card.Energy = Chemistry.Get(EChemical::Energy);
	for (int Drive = 0; Drive < SimTypes::DriveCount; ++Drive)
	{
		Card.Drives[Idx(Drive)] = Chemistry.GetDrive(static_cast<EDrive>(Drive));
	}
	Card.bAsleep = Creature.IsSleeping();
	Card.bCarryingEgg = Creature.IsCarryingEgg();
	Card.bReadyToMate = Creature.IsReadyToMate();
	Card.bInTrouble = Body->bInTrouble;
	Card.bCatchingBreath = Body->BreathStepsLeft > 0;
	Card.Area = Body->Area;
	Card.Position = Body->Position;
	Card.Action = Creature.GetAction();
	Card.FocusKind = Creature.GetFocusKind();

	const FLifeRecord* Record = World.FindRecord(CreatureId);
	if (Record != nullptr)
	{
		Card.Name = Record->Name;
		Card.MotherId = Record->MotherId;
		Card.FatherId = Record->FatherId;
		Card.Children = Record->Children;
	}

	const FWordMemory& Words = Creature.GetWords();
	const double Firm = Creature.GetWordRules().FirmStrength;
	for (int Word = 0; Word < Words.GetWordCount(); ++Word)
	{
		EWordMeaning Type = EWordMeaning::None;
		int Index = -1;
		double Strength = 0.0;
		if (Words.BestMeaning(Word, Type, Index, Strength) && Strength >= Firm)
		{
			++Card.WordsKnown;
		}
	}
	Card.Heeding = Creature.GetHeeding();
	Card.Weakness = Creature.GetWeakness();

	Out = Card;
	return true;
}

bool SimInspect::ReadDecision(const FWorld& World, int CreatureId, FDecisionLine& Out)
{
	const FWorldCreature* Body = World.FindCreature(CreatureId);
	if (Body == nullptr)
	{
		return false;
	}
	const FBrainOutput& Made = Body->Creature.GetBrain().GetOutput();
	FDecisionLine Line;
	Line.Action = Made.Action;
	Line.FocusKind = Made.FocusKind;
	Line.StrongestDrive = Made.StrongestDrive;
	Line.StrongestDriveLevel = Made.StrongestDriveLevel;
	Line.bRandomTry = Made.bExplored;
	Line.Favourite = Made.Favourite;
	Line.FavouriteScore = Made.FavouriteScore;
	Line.RunnerUp = Made.RunnerUp;
	Line.RunnerUpScore = Made.RunnerUpScore;
	Line.WordNudge = Made.WordNudge;
	Out = Line;
	return true;
}

int SimInspect::ReadGenome(const FWorld& World, int CreatureId, FGeneLine* Out, int Max)
{
	const FWorldCreature* Body = World.FindCreature(CreatureId);
	if (Body == nullptr || Out == nullptr || !Body->Creature.HasGenome())
	{
		return 0;
	}
	const FLifeRecord* Record = World.FindRecord(CreatureId);
	const FWorldCreature* Mother = Record != nullptr ? World.FindCreature(Record->MotherId) : nullptr;
	const FWorldCreature* Father = Record != nullptr ? World.FindCreature(Record->FatherId) : nullptr;
	const auto Beside = [](const FWorldCreature* Parent, int Place, bool& bOutHas, double& OutValue)
	{
		// A child's genes keep their places, so the same place is the same gene.
		bOutHas = Parent != nullptr && Parent->Creature.HasGenome() && Place < Parent->Creature.GetGenome().Count;
		OutValue = bOutHas ? Parent->Creature.GetGenome().Genes[Idx(Place)].Value : 0.0;
	};
	const FGenome& Genome = Body->Creature.GetGenome();
	int Written = 0;
	for (int Place = 0; Place < Genome.Count && Written < Max; ++Place)
	{
		FGeneLine Line;
		Line.Gene = Genome.Genes[Idx(Place)];
		if (Line.Gene.Type == EGeneType::Number)
		{
			const FNumberGeneInfo& Info = SimGenome::InfoOf(static_cast<ENumberGene>(Line.Gene.Id));
			Line.Name = Info.Name;
			Line.Low = Info.Min;
			Line.High = Info.Max;
		}
		else
		{
			Line.Low = SimGenome::MinInstinctStrength;
			Line.High = SimGenome::MaxInstinctStrength;
		}
		Beside(Mother, Place, Line.bHasMother, Line.Mother);
		Beside(Father, Place, Line.bHasFather, Line.Father);
		Out[Written++] = Line;
	}
	return Written;
}

int SimInspect::ReadBrain(const FWorld& World, int CreatureId, FBrainCellView* Out, int Max)
{
	const FWorldCreature* Body = World.FindCreature(CreatureId);
	return Body != nullptr ? Body->Creature.GetBrain().ReadCells(Out, Max) : 0;
}

int SimInspect::WriteDecision(const FDecisionLine& Line, char* Out, int Size)
{
	if (Out == nullptr || Size <= 0)
	{
		return 0;
	}
	Out[0] = '\0';
	int Length = 0;
	const auto Add = [Out, Size, &Length](const char* Format, auto... Values)
	{
		const int Room = Size - Length;
		const int Wrote = std::snprintf(Out + Length, static_cast<std::size_t>(Room), Format, Values...);
		Length += Wrote < 0 ? 0 : (Wrote < Room ? Wrote : Room - 1);
	};
	if (Line.StrongestDrive >= 0)
	{
		Add("%s %.2f, ", SimTypes::NameOf(static_cast<EDrive>(Line.StrongestDrive)), Line.StrongestDriveLevel);
	}
	Add("looking at %s: ", Line.FocusKind >= 0 ? SimTypes::NameOf(static_cast<EObjectKind>(Line.FocusKind)) : "nothing");
	if (Line.bRandomTry)
	{
		Add("%s, to see what happens. It favoured %s (%.2f)", SimTypes::NameOf(Line.Action), SimTypes::NameOf(Line.Favourite), Line.FavouriteScore);
	}
	else
	{
		Add("%s (%.2f), over %s (%.2f)", SimTypes::NameOf(Line.Action), Line.FavouriteScore, SimTypes::NameOf(Line.RunnerUp), Line.RunnerUpScore);
	}
	if (Line.WordNudge > 0.0)
	{
		Add(". A word pushed it %.2f", Line.WordNudge);
	}
	return Length;
}

bool SimInspect::ReadArea(const FWorld& World, int Area, FAreaView& Out)
{
	if (Area < 0 || Area >= World.GetAreaCount())
	{
		return false;
	}
	const FArea& Here = World.GetArea(Area);
	FAreaView View;
	View.Light = Here.Light;
	View.Warmth = Here.Setup.Warmth;
	View.Smell = Here.Smell;
	for (int Index = 0; Index < World.GetObjectCount(); ++Index)
	{
		const FWorldObject& Object = World.GetObjectAt(Index);
		if (Object.Area != Area || Object.bRemoved)
		{
			continue;
		}
		switch (World.GetObjectType(Object.Type).Kind)
		{
		case EObjectKind::Fruit:
			++View.Fruit;
			break;
		case EObjectKind::Food:
			++View.Food;
			break;
		case EObjectKind::Egg:
			++View.Eggs;
			break;
		default:
			break;
		}
	}
	for (int Index = 0; Index < World.GetCreatureCount(); ++Index)
	{
		const FWorldCreature& Body = World.GetCreatureAt(Index);
		if (Body.Area == Area && !Body.Creature.IsDead())
		{
			++View.Creatures;
		}
	}
	Out = View;
	return true;
}

int SimInspect::ReadWords(const FWorld& World, int CreatureId, FWordLine* Out, int Max)
{
	const FWorldCreature* Body = World.FindCreature(CreatureId);
	if (Body == nullptr || Out == nullptr || Max <= 0)
	{
		return 0;
	}
	const FWordMemory& Words = Body->Creature.GetWords();
	const double Firm = Body->Creature.GetWordRules().FirmStrength;
	int Written = 0;
	for (int Word = 0; Word < Words.GetWordCount(); ++Word)
	{
		FWordLine Line;
		Line.Text = Words.GetWord(Word).Text;
		Line.TimesHeard = Words.GetWord(Word).TimesHeard;
		Line.TimesSaid = Words.GetWord(Word).TimesSaid;
		Words.BestMeaning(Word, Line.Meaning, Line.Index, Line.Strength);
		Line.bFirm = Line.Strength >= Firm;

		// Keep the list in order, the best known first.
		int Place = Written < Max ? Written : Max - 1;
		if (Written >= Max && Out[Idx(Place)].Strength >= Line.Strength)
		{
			continue;
		}
		while (Place > 0 && Out[Idx(Place - 1)].Strength < Line.Strength)
		{
			Out[Idx(Place)] = Out[Idx(Place - 1)];
			--Place;
		}
		Out[Idx(Place)] = Line;
		if (Written < Max)
		{
			++Written;
		}
	}
	return Written;
}

double SimInspect::ReadChemical(const FWorld& World, int CreatureId, EChemical Chemical)
{
	const FWorldCreature* Body = World.FindCreature(CreatureId);
	return Body != nullptr ? Body->Creature.GetChemistry().Get(Chemical) : -1.0;
}

bool SimInspect::ReadCaretakerCard(const FWorld& World, int CreatureId, FCaretakerCard& Out)
{
	FCreatureCard Full;
	const FWorldCreature* Body = World.FindCreature(CreatureId);
	if (Body == nullptr || !ReadCard(World, CreatureId, Full))
	{
		return false;
	}
	FCaretakerCard Card;
	Card.Id = Full.Id;
	Card.Name = Full.Name;
	Card.Sex = Full.Sex;
	Card.Stage = Full.Stage;
	Card.bDead = Full.bDead;
	Card.Area = Full.Area;
	Card.Position = Full.Position;
	const FWordMemory& Words = Body->Creature.GetWords();
	for (int Word = 0; Word < Words.GetWordCount(); ++Word)
	{
		Card.WordsHeard += Words.GetWord(Word).bCaretakerHeard ? 1 : 0;
	}
	if (World.HasTool(ETool::HealthScanner))
	{
		Card.bHasHealth = true;
		Card.Health = Full.Health;
		Card.AgeHours = Full.AgeHours;
	}
	if (World.HasTool(ETool::DriveScanner))
	{
		Card.bHasDrives = true;
		Card.Drives = Full.Drives;
	}
	if (World.HasTool(ETool::FamilyLog))
	{
		Card.bHasFamily = true;
		Card.MotherId = Full.MotherId;
		Card.FatherId = Full.FatherId;
		Card.Children = Full.Children;
	}
	if (World.HasTool(ETool::WordLog))
	{
		Card.bHasWords = true;
		Card.WordsKnown = Full.WordsKnown;
	}
	Out = Card;
	return true;
}

int SimInspect::ReadWordsHeard(const FWorld& World, int CreatureId, FWordText* Out, int Max)
{
	const FWorldCreature* Body = World.FindCreature(CreatureId);
	if (Body == nullptr || Out == nullptr || Max <= 0)
	{
		return 0;
	}
	const FWordMemory& Words = Body->Creature.GetWords();
	int Written = 0;
	for (int Word = 0; Word < Words.GetWordCount() && Written < Max; ++Word)
	{
		if (Words.GetWord(Word).bCaretakerHeard)
		{
			Out[Written++] = Words.GetWord(Word).Text;
		}
	}
	return Written;
}

int SimInspect::ReadCaretakerWords(const FWorld& World, int CreatureId, FWordLine* Out, int Max)
{
	return World.HasTool(ETool::WordLog) ? ReadWords(World, CreatureId, Out, Max) : -1;
}

bool SimInspect::ReadCaretakerDecision(const FWorld& World, int CreatureId, FDecisionLine& Out)
{
	return World.HasTool(ETool::BrainScanner) && ReadDecision(World, CreatureId, Out);
}

double SimInspect::ReadCaretakerChemical(const FWorld& World, int CreatureId, EChemical Chemical)
{
	return World.HasTool(ETool::ChemScanner) ? ReadChemical(World, CreatureId, Chemical) : -1.0;
}

const char* SimInspect::NameOf(ETool Tool)
{
	switch (Tool)
	{
	case ETool::None:
		return "None";
	case ETool::HealthScanner:
		return "Health scanner";
	case ETool::DriveScanner:
		return "Drive scanner";
	case ETool::WordLog:
		return "Word log";
	case ETool::FamilyLog:
		return "Family log";
	case ETool::Beacon:
		return "Beacon";
	case ETool::ChemScanner:
		return "Chem scanner";
	case ETool::BrainScanner:
		return "Brain scanner";
	}
	return "Unknown";
}

const char* SimInspect::NameOf(EWorldEvent Event)
{
	switch (Event)
	{
	case EWorldEvent::Hatched:
		return "Hatched";
	case EWorldEvent::EggLaid:
		return "EggLaid";
	case EWorldEvent::Mated:
		return "Mated";
	case EWorldEvent::Died:
		return "Died";
	case EWorldEvent::InTrouble:
		return "InTrouble";
	case EWorldEvent::Recovered:
		return "Recovered";
	case EWorldEvent::Scratched:
		return "Scratched";
	case EWorldEvent::Slapped:
		return "Slapped";
	case EWorldEvent::HandSpoke:
		return "HandSpoke";
	case EWorldEvent::Spoke:
		return "Spoke";
	case EWorldEvent::WordLearned:
		return "WordLearned";
	case EWorldEvent::ToolFound:
		return "ToolFound";
	case EWorldEvent::BeaconSounded:
		return "BeaconSounded";
	case EWorldEvent::GateOpened:
		return "GateOpened";
	case EWorldEvent::SnaggleStruck:
		return "SnaggleStruck";
	case EWorldEvent::SnaggleStole:
		return "SnaggleStole";
	case EWorldEvent::SnaggleTookEgg:
		return "SnaggleTookEgg";
	}
	return "Unknown";
}

const char* SimInspect::NameOf(ECauseOfDeath Cause)
{
	switch (Cause)
	{
	case ECauseOfDeath::None:
		return "None";
	case ECauseOfDeath::Starved:
		return "Starved";
	case ECauseOfDeath::Hurt:
		return "Hurt";
	case ECauseOfDeath::OldAge:
		return "OldAge";
	case ECauseOfDeath::Snaggle:
		return "Snaggle";
	}
	return "Unknown";
}

const char* SimInspect::NameOf(ELifeStage Stage)
{
	switch (Stage)
	{
	case ELifeStage::Baby:
		return "Baby";
	case ELifeStage::Child:
		return "Child";
	case ELifeStage::Adult:
		return "Adult";
	case ELifeStage::Old:
		return "Old";
	case ELifeStage::Count:
		break;
	}
	return "Unknown";
}

const char* SimInspect::NameOf(EWordMeaning Meaning)
{
	switch (Meaning)
	{
	case EWordMeaning::None:
		return "None";
	case EWordMeaning::Kind:
		return "Kind";
	case EWordMeaning::Action:
		return "Action";
	case EWordMeaning::Drive:
		return "Drive";
	case EWordMeaning::Praise:
		return "Praise";
	case EWordMeaning::Scold:
		return "Scold";
	case EWordMeaning::OwnName:
		return "OwnName";
	}
	return "Unknown";
}
