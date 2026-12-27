#include "SimWatchPage.h"

#include "SimInspect.h"
#include "SimRunWriter.h"
#include "SimWatchPageHtml.h"

#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <vector>

namespace
{
	using SimRun::StepsPerHour;
	using SimRun::StepsPerSecond;
	using SimRun::Text;

	constexpr int MostFrames = 2400;

	// Text for JSON inside a page. Names and words are plain letters already.
	// This keeps the page safe if that ever changes.
	std::string Quote(const char* From)
	{
		std::string Out = "\"";
		for (; *From != '\0'; ++From)
		{
			const unsigned char Letter = static_cast<unsigned char>(*From);
			if (Letter < 0x20 || Letter == '"' || Letter == '\\' || Letter == '<' || Letter == '>' || Letter == '&')
			{
				Out += Text("\\u%04x", static_cast<unsigned>(Letter));
			}
			else
			{
				Out += static_cast<char>(Letter);
			}
		}
		return Out + "\"";
	}

	void Next(std::string& List)
	{
		if (!List.empty())
		{
			List += ",\n";
		}
	}

	// Metres to whole decimetres, to keep the page small.
	int Tenths(double Metres)
	{
		return static_cast<int>(std::lround(Metres * 10.0));
	}

	const char* DriveName(int Drive)
	{
		return Drive >= 0 ? SimTypes::NameOf(static_cast<EDrive>(Drive)) : "anything";
	}

	const char* KindName(int Kind)
	{
		return Kind >= 0 ? SimTypes::NameOf(static_cast<EObjectKind>(Kind)) : "anything";
	}

	bool Moves(const FWorld& World, const FWorldObject& Object)
	{
		return World.GetObjectType(Object.Type).bLoose;
	}
}

FWatchPage::FWatchPage(const FWorld& World, int InCreatureId, double Hours)
	: CreatureId(InCreatureId)
	, StartStep(World.GetStepCount())
	, LastSerial(World.GetLastEventSerial())
{
	const double Seconds = Hours * 3600.0;
	const int EverySeconds = static_cast<int>(std::ceil(Seconds / MostFrames));
	SampleEverySteps = (EverySeconds < 1 ? 1 : EverySeconds) * StepsPerSecond;

	for (int Index = 0; Index < World.GetAreaCount(); ++Index)
	{
		const FAreaSetup& Setup = World.GetArea(Index).Setup;
		Next(Areas);
		Areas += Text("[%.2f,%.2f,%.2f,%.2f]", Setup.Centre.X, Setup.Centre.Y, Setup.HalfSize.X, Setup.HalfSize.Y);
	}
	for (int Index = 0; Index < World.GetLinkCount(); ++Index)
	{
		const FAreaLink& Link = World.GetLink(Index);
		Next(Links);
		Links += Text("[%.2f,%.2f,%.2f,%d]", Link.Point.X, Link.Point.Y, Link.HalfWidth, Link.bAlongY ? 1 : 0);
	}
	for (int Index = 0; Index < World.GetObjectCount(); ++Index)
	{
		const FWorldObject& Object = World.GetObjectAt(Index);
		if (!Moves(World, Object))
		{
			Next(Fixed);
			Fixed += Text("[%d,%d,%d]", static_cast<int>(World.GetObjectType(Object.Type).Kind), Tenths(Object.Position.X), Tenths(Object.Position.Y));
		}
	}
	Sample(World);
}

void FWatchPage::Sample(const FWorld& World)
{
	Next(Frames);
	Frames += Text("[%.5f,[", static_cast<double>(World.GetStepCount()) / static_cast<double>(StepsPerHour));
	bool bFirst = true;
	for (int Index = 0; Index < World.GetCreatureCount(); ++Index)
	{
		const FWorldCreature& Body_ = World.GetCreatureAt(Index);
		const int State = Body_.Creature.IsDead() ? -1 : static_cast<int>(Body_.Creature.GetAction());
		Frames += Text("%s[%d,%d,%d,%d,%d,%d]", bFirst ? "" : ",", Body_.Id, Tenths(Body_.Position.X), Tenths(Body_.Position.Y),
			static_cast<int>(std::lround(Body_.Facing * 100.0)), State, static_cast<int>(Body_.Creature.GetStage()));
		bFirst = false;
	}
	Frames += "],[";
	bFirst = true;
	for (int Index = 0; Index < World.GetObjectCount(); ++Index)
	{
		const FWorldObject& Object = World.GetObjectAt(Index);
		if (Moves(World, Object))
		{
			Frames += Text("%s[%d,%d,%d]", bFirst ? "" : ",", static_cast<int>(World.GetObjectType(Object.Type).Kind),
				Tenths(Object.Position.X), Tenths(Object.Position.Y));
			bFirst = false;
		}
	}
	Frames += "],[";
	for (int Index = 0; Index < World.GetAreaCount(); ++Index)
	{
		FAreaView View;
		SimInspect::ReadArea(World, Index, View);
		Frames += Text("%s[%.0f,%.0f,%.0f,%.0f,%.0f]", Index == 0 ? "" : ",", 100.0 * View.Light, 100.0 * View.Smell[0], 100.0 * View.Smell[1],
			100.0 * View.Smell[2], 100.0 * View.Smell[3]);
	}
	Frames += "]]";

	Next(Body);
	const FWorldCreature* Followed = World.FindCreature(CreatureId);
	if (Followed == nullptr || Followed->Creature.IsDead())
	{
		Body += "null";
		return;
	}
	Body += "[";
	for (int Chemical = 0; Chemical < static_cast<int>(EChemical::Count); ++Chemical)
	{
		Body += Text("%s%.0f", Chemical == 0 ? "" : ",", 1000.0 * SimInspect::ReadChemical(World, CreatureId, static_cast<EChemical>(Chemical)));
	}
	Body += "]";
}

void FWatchPage::Tick(const FWorld& World)
{
	const double Hour = static_cast<double>(World.GetStepCount()) / static_cast<double>(StepsPerHour);
	if ((World.GetStepCount() - StartStep) % SampleEverySteps == 0)
	{
		Sample(World);
	}
	for (int Index = World.FirstEventAfter(LastSerial); Index < World.GetEventCount(); ++Index)
	{
		const FWorldEvent& Event = World.GetEventAt(Index);
		LastSerial = Event.Serial;
		Next(Events);
		Events += Text("[%.5f,%d,%d,%d,", Hour, Event.bNotice ? 1 : 0, Event.CreatureId, Event.OtherId) + Quote(SimInspect::NameOf(Event.Type)) + ","
			+ Quote(Event.Word.data()) + Text(",%.3f]", Event.Value);
	}

	const FWorldCreature* Followed = World.FindCreature(CreatureId);
	if (Followed == nullptr || Followed->Creature.IsDead())
	{
		return;
	}
	const bool bAsleep = Followed->Creature.IsSleeping();
	if (bAsleep != bWasAsleep)
	{
		Next(Decisions);
		Decisions += Text("[%.5f,\"%s\"]", Hour, bAsleep ? "It falls asleep." : "It wakes.");
		bWasAsleep = bAsleep;
		LastFocus = -2;
	}
	FDecisionLine Line;
	if (!bAsleep && Followed->Creature.DecidedThisStep() && SimInspect::ReadDecision(World, CreatureId, Line)
		&& (static_cast<int>(Line.Action) != LastAction || Line.FocusKind != LastFocus))
	{
		char Plain[256];
		SimInspect::WriteDecision(Line, Plain, static_cast<int>(sizeof(Plain)));
		Next(Decisions);
		Decisions += Text("[%.5f,", Hour) + Quote(Plain) + "]";
		LastAction = static_cast<int>(Line.Action);
		LastFocus = Line.FocusKind;
	}
}

void FWatchPage::ReadMind(const FWorld& World)
{
	FCreatureCard Card;
	if (bMindRead || !SimInspect::ReadCard(World, CreatureId, Card))
	{
		return;
	}
	bMindRead = true;
	About = Text("\"id\":%d,\"name\":", Card.Id) + Quote(Card.Name.data()) + Text(",\"female\":%s,\"stage\":", Card.Sex == ESex::Female ? "true" : "false")
		+ Quote(SimInspect::NameOf(Card.Stage)) + Text(",\"age\":%.2f,\"dead\":%s,\"mother\":%d,\"father\":%d,\"children\":%d", Card.AgeHours,
			Card.bDead ? "true" : "false", Card.MotherId, Card.FatherId, Card.Children);

	std::vector<FBrainCellView> Cells(SimBrain::MaxSituationCells);
	const int CellCount = SimInspect::ReadBrain(World, CreatureId, Cells.data(), SimBrain::MaxSituationCells);
	for (int Index = 0; Index < CellCount; ++Index)
	{
		const FBrainCellView& Cell = Cells[static_cast<std::size_t>(Index)];
		Next(Brain);
		Brain += "[" + Quote(DriveName(Cell.Drive)) + "," + Quote(KindName(Cell.Kind)) + Text(",%d,%d", Cell.bLit ? 1 : 0, Cell.bInborn ? 1 : 0);
		for (const double Link : Cell.Links)
		{
			Brain += Text(",%.0f", 100.0 * Link);
		}
		Brain += "]";
	}

	std::array<FWordLine, SimWords::MaxWords> Lines;
	const int WordCount = SimInspect::ReadWords(World, CreatureId, Lines.data(), SimWords::MaxWords);
	for (int Index = 0; Index < WordCount; ++Index)
	{
		const FWordLine& Line = Lines[static_cast<std::size_t>(Index)];
		std::string Means = SimInspect::NameOf(Line.Meaning);
		if (Line.Meaning == EWordMeaning::Kind)
		{
			Means = KindName(Line.Index);
		}
		else if (Line.Meaning == EWordMeaning::Drive)
		{
			Means = DriveName(Line.Index);
		}
		else if (Line.Meaning == EWordMeaning::Action)
		{
			Means = SimTypes::NameOf(static_cast<EAction>(Line.Index));
		}
		Next(Words);
		Words += "[" + Quote(Line.Text.data()) + "," + Quote(Means.c_str()) + Text(",%.2f,%d,%d,%d]", Line.Strength, Line.bFirm ? 1 : 0, Line.TimesHeard, Line.TimesSaid);
	}

	std::vector<FGeneLine> GeneLines(SimGenome::MaxGenes);
	const int GeneCount = SimInspect::ReadGenome(World, CreatureId, GeneLines.data(), SimGenome::MaxGenes);
	for (int Place = 0; Place < GeneCount; ++Place)
	{
		const FGeneLine& Line = GeneLines[static_cast<std::size_t>(Place)];
		std::string Name = Line.Name;
		if (Line.Gene.Type == EGeneType::Instinct)
		{
			Name = Text("Born lesson: %s, %s, %s is %s", DriveName(Line.Gene.Drive), KindName(Line.Gene.Kind), SimTypes::NameOf(Line.Gene.Action),
				Line.Gene.bGood ? "good" : "bad");
		}
		else if (Line.Gene.Type == EGeneType::Attention)
		{
			Name = Text("Born eye: %s draws it to %s", DriveName(Line.Gene.Drive), KindName(Line.Gene.Kind));
		}
		Next(Genes);
		Genes += "[" + Quote(Name.c_str()) + Text(",%.6g,", Line.Gene.Value) + (Line.bHasMother ? Text("%.6g", Line.Mother) : std::string("null")) + ","
			+ (Line.bHasFather ? Text("%.6g", Line.Father) : std::string("null")) + Text(",%.6g,%.6g]", Line.Low, Line.High);
	}
}

bool FWatchPage::Finish(const FWorld& World, const std::string& Path)
{
	ReadMind(World);
	std::ofstream Page(Path);
	if (!Page.is_open())
	{
		return false;
	}

	const auto Names = [&Page](const char* Key, int Count, auto NameOf)
	{
		Page << "\"" << Key << "\":[";
		for (int Index = 0; Index < Count; ++Index)
		{
			Page << (Index == 0 ? "" : ",") << Quote(NameOf(Index));
		}
		Page << "],\n";
	};

	Page << WatchPageHead;
	Page << "{\"about\":{" << About << "},\n";
	Names("kinds", SimTypes::ObjectKindCount, [](int Index) { return SimTypes::NameOf(static_cast<EObjectKind>(Index)); });
	Names("actions", SimTypes::ActionCount, [](int Index) { return SimTypes::NameOf(static_cast<EAction>(Index)); });
	Names("chemicals", SimTypes::ChemicalCount, [](int Index) { return SimTypes::NameOf(static_cast<EChemical>(Index)); });
	Page << "\"areas\":[" << Areas << "],\n\"links\":[" << Links << "],\n\"fixed\":[" << Fixed << "],\n\"frames\":[" << Frames << "],\n\"body\":["
		<< Body << "],\n\"decisions\":[" << Decisions << "],\n\"events\":[" << Events << "],\n\"brain\":[" << Brain << "],\n\"words\":[" << Words
		<< "],\n\"genes\":[" << Genes << "],\n\"hours\":[";
	for (int Index = 0; Index < World.GetHourSampleCount(); ++Index)
	{
		const FWorldHourSample& Hour = World.GetHourSampleAt(Index);
		Page << (Index == 0 ? "" : ",") << Text("[%d,%d,%d,%d,%d,%.3f]", Hour.Hour, Hour.Living, Hour.Eggs, Hour.Food, Hour.Hatched, Hour.MeanEnergy);
	}
	Page << "]}\n" << WatchPageStyle << WatchPageBody << WatchPageScript << WatchPageScriptTwo;
	Page.close();
	return Page.good();
}
