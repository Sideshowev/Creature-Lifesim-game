#include "SimWatch.h"

#include "SimInspect.h"
#include "SimRunWriter.h"
#include "SimWatchPage.h"
#include "SimWorldKit.h"

#include <array>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>

namespace
{
	using SimRun::StepsPerHour;
	using SimRun::StepsPerSecond;
	using SimRun::Text;

	double HourOf(const FWorld& World)
	{
		return static_cast<double>(World.GetStepCount()) / static_cast<double>(StepsPerHour);
	}

	const char* DriveName(int Drive)
	{
		return Drive >= 0 ? SimTypes::NameOf(static_cast<EDrive>(Drive)) : "any";
	}

	const char* KindName(int Kind)
	{
		return Kind >= 0 ? SimTypes::NameOf(static_cast<EObjectKind>(Kind)) : "any";
	}

	void BuildNewWorld(FWorld& World)
	{
		const SimWorldKit::FTestValley Valley = SimWorldKit::BuildTestValley(World);
		for (int Founder = 0; Founder < 6; ++Founder)
		{
			World.AddCreature(SimGenome::MakeStarter(Founder % 5), Founder % 2 == 0 ? ESex::Female : ESex::Male,
				Valley.Cradle, FVec2{-2.5 + 1.0 * Founder, Founder % 2 == 0 ? -1.0 : 1.0});
		}
	}

	void WriteGenome(std::ofstream& Out, const FWorld& World, int CreatureId)
	{
		std::vector<FGeneLine> Lines(SimGenome::MaxGenes);
		const int Count = SimInspect::ReadGenome(World, CreatureId, Lines.data(), SimGenome::MaxGenes);
		for (int Place = 0; Place < Count; ++Place)
		{
			const FGeneLine& Line = Lines[static_cast<std::size_t>(Place)];
			std::string Name = Line.Name;
			if (Line.Gene.Type != EGeneType::Number)
			{
				Name = Text("%s: %s + %s", Line.Gene.Type == EGeneType::Instinct ? "instinct" : "eye", DriveName(Line.Gene.Drive), KindName(Line.Gene.Kind));
				Name += Line.Gene.Type == EGeneType::Instinct
					? Text(" > %s %s", SimTypes::NameOf(Line.Gene.Action), Line.Gene.bGood ? "good" : "bad") : std::string();
			}
			Out << CreatureId << ',' << Place << ',' << Name << ',' << Text("%.6g", Line.Gene.Value) << ','
				<< (Line.bHasMother ? Text("%.6g", Line.Mother) : std::string()) << ','
				<< (Line.bHasFather ? Text("%.6g", Line.Father) : std::string()) << ','
				<< Text("%.6g", Line.Low) << ',' << Text("%.6g", Line.High) << '\n';
		}
	}

	void WriteChemistry(std::ofstream& Out, const FWorld& World, int CreatureId)
	{
		Out << Text("%.5f", HourOf(World));
		for (int Chemical = 0; Chemical < static_cast<int>(EChemical::Count); ++Chemical)
		{
			Out << ',' << Text("%.4f", SimInspect::ReadChemical(World, CreatureId, static_cast<EChemical>(Chemical)));
		}
		Out << '\n';
	}

	void WriteWords(std::ofstream& Out, const FWorld& World, int CreatureId)
	{
		Out << "word,means,what,strength,firm,heard,said\n";
		std::array<FWordLine, SimWords::MaxWords> Lines;
		const int Count = SimInspect::ReadWords(World, CreatureId, Lines.data(), SimWords::MaxWords);
		for (int Index = 0; Index < Count; ++Index)
		{
			const FWordLine& Line = Lines[static_cast<std::size_t>(Index)];
			const char* What = "";
			switch (Line.Meaning)
			{
			case EWordMeaning::Kind:
				What = KindName(Line.Index);
				break;
			case EWordMeaning::Drive:
				What = DriveName(Line.Index);
				break;
			case EWordMeaning::Action:
				What = SimTypes::NameOf(static_cast<EAction>(Line.Index));
				break;
			default:
				break;
			}
			Out << Line.Text.data() << ',' << SimInspect::NameOf(Line.Meaning) << ',' << What << ',' << Text("%.3f", Line.Strength) << ','
				<< (Line.bFirm ? 1 : 0) << ',' << Line.TimesHeard << ',' << Line.TimesSaid << '\n';
		}
	}

	void WriteBrain(std::ofstream& Out, const FWorld& World, int CreatureId)
	{
		Out << "feels,attends_to,lit,inborn";
		for (int Action = 0; Action < SimTypes::ActionCount; ++Action)
		{
			Out << ',' << SimTypes::NameOf(static_cast<EAction>(Action));
		}
		Out << '\n';
		std::vector<FBrainCellView> Cells(SimBrain::MaxSituationCells);
		const int Count = SimInspect::ReadBrain(World, CreatureId, Cells.data(), SimBrain::MaxSituationCells);
		for (int Index = 0; Index < Count; ++Index)
		{
			const FBrainCellView& Cell = Cells[static_cast<std::size_t>(Index)];
			Out << DriveName(Cell.Drive) << ',' << KindName(Cell.Kind) << ',' << (Cell.bLit ? 1 : 0) << ',' << (Cell.bInborn ? 1 : 0);
			for (const double Link : Cell.Links)
			{
				Out << ',' << Text("%.3f", Link);
			}
			Out << '\n';
		}
	}

	bool LoadWorld(const std::string& Path, FWorld& World)
	{
		std::ifstream File(Path, std::ios::binary);
		if (!File.is_open())
		{
			std::printf("Cannot open %s\n", Path.c_str());
			return false;
		}
		const std::vector<char> Read((std::istreambuf_iterator<char>(File)), std::istreambuf_iterator<char>());
		const std::vector<std::uint8_t> Bytes(Read.begin(), Read.end());
		if (World.Load(Bytes.data(), Bytes.size()) != ELoadResult::Ok)
		{
			std::printf("%s is not a world this build can read\n", Path.c_str());
			return false;
		}
		return true;
	}

	bool SaveWorld(const std::string& Path, const FWorld& World)
	{
		std::vector<std::uint8_t> Bytes;
		World.Save(Bytes);
		std::ofstream File(Path, std::ios::binary);
		for (const std::uint8_t Byte : Bytes)
		{
			File.put(static_cast<char>(Byte));
		}
		File.close();
		return File.good();
	}
}

int WatchWorld(const FWatchOptions& Options)
{
	FWorldRules Rules;
	Rules.EventsKept = 20000;   // So an hour's events are never lost before they are written.
	FWorld World(Options.Seed, Rules);
	if (Options.WorldFile.empty())
	{
		BuildNewWorld(World);
	}
	else if (!LoadWorld(Options.WorldFile, World))
	{
		return 1;
	}

	int Id = Options.CreatureId;
	for (int Index = 0; Index < World.GetCreatureCount() && Id < 0; ++Index)
	{
		Id = World.GetCreatureAt(Index).Creature.IsDead() ? -1 : World.GetCreatureAt(Index).Id;
	}
	const FWorldCreature* Followed = World.FindCreature(Id);
	if (Followed == nullptr || Followed->Creature.IsDead())
	{
		std::printf("There is no living creature %d to follow\n", Id);
		return 1;
	}

	SimRun::FRunWriter Writer(true, Options.OutDir, "watch");
	const std::string Base = Options.OutDir + "/watch-";
	std::ofstream Chemistry(Base + "chemistry.csv");
	std::ofstream Decisions(Base + "decisions.txt");
	std::ofstream Genomes(Base + "genomes.csv");
	std::ofstream Words(Base + "words.csv");
	std::ofstream Brain(Base + "brain.csv");
	if (!Chemistry.is_open() || !Decisions.is_open() || !Genomes.is_open() || !Words.is_open() || !Brain.is_open())
	{
		std::printf("Cannot write to %s\n", Options.OutDir.c_str());
		return 1;
	}
	Chemistry << "hour";
	for (int Chemical = 0; Chemical < static_cast<int>(EChemical::Count); ++Chemical)
	{
		Chemistry << ',' << SimTypes::NameOf(static_cast<EChemical>(Chemical));
	}
	Chemistry << '\n';
	Genomes << "creature,place,gene,value,mother,father,low,high\n";
	WriteGenome(Genomes, World, Id);

	FWatchPage Page(World, Id, Options.Hours);
	const std::int64_t Start = World.GetStepCount();
	const std::int64_t Steps = static_cast<std::int64_t>(Options.Hours * static_cast<double>(StepsPerHour) + 0.5);
	std::int64_t LastSerial = World.GetLastEventSerial();
	EAction LastAction = EAction::Rest;
	int LastFocus = -2;
	int LinesWritten = 0;
	bool bFollowing = true;
	bool bWasAsleep = false;
	while (World.GetStepCount() - Start < Steps)
	{
		World.Step();
		Writer.Tick(World);
		Page.Tick(World);
		for (int Index = World.FirstEventAfter(LastSerial); Index < World.GetEventCount(); ++Index)
		{
			const FWorldEvent& Event = World.GetEventAt(Index);
			LastSerial = Event.Serial;
			if (Event.Type == EWorldEvent::Hatched)
			{
				WriteGenome(Genomes, World, Event.CreatureId);
			}
		}
		if (!bFollowing)
		{
			continue;
		}

		Followed = World.FindCreature(Id);
		if (Followed == nullptr || Followed->Creature.IsDead())
		{
			// Written now, while its body is still in the world.
			WriteWords(Words, World, Id);
			WriteBrain(Brain, World, Id);
			Page.ReadMind(World);
			Decisions << Text("%.5f h  It has died.\n", HourOf(World));
			bFollowing = false;
			continue;
		}
		if ((World.GetStepCount() - Start) % (10 * StepsPerSecond) == 0)
		{
			WriteChemistry(Chemistry, World, Id);
		}
		const bool bAsleep = Followed->Creature.IsSleeping();
		if (bAsleep != bWasAsleep)
		{
			Decisions << Text("%.5f h  %s\n", HourOf(World), bAsleep ? "It falls asleep." : "It wakes.");
			bWasAsleep = bAsleep;
			LastFocus = -2;
		}
		FDecisionLine Line;
		if (!bAsleep && Followed->Creature.DecidedThisStep() && SimInspect::ReadDecision(World, Id, Line)
			&& (Line.Action != LastAction || Line.FocusKind != LastFocus))
		{
			char Plain[256];
			SimInspect::WriteDecision(Line, Plain, static_cast<int>(sizeof(Plain)));
			Decisions << Text("%.5f h  ", HourOf(World)) << Plain << '\n';
			LastAction = Line.Action;
			LastFocus = Line.FocusKind;
			++LinesWritten;
		}
	}
	Writer.Finish(World);
	if (bFollowing)
	{
		WriteWords(Words, World, Id);
		WriteBrain(Brain, World, Id);
	}

	if (!Page.Finish(World, Base + "page.html"))
	{
		std::printf("Cannot write %spage.html\n", Base.c_str());
		return 1;
	}

	std::printf("Watched creature %d for %.2f hours of play: %d decisions written, %s at the end. %d creatures living.\n", Id,
		static_cast<double>(World.GetStepCount() - Start) / static_cast<double>(StepsPerHour), LinesWritten,
		bFollowing ? "alive" : "dead", World.GetLivingCreatureCount());
	std::printf("Written to %s\n", Options.OutDir.c_str());
	if (!Options.SaveFile.empty())
	{
		if (!SaveWorld(Options.SaveFile, World))
		{
			std::printf("Cannot write %s\nResult: Failed\n", Options.SaveFile.c_str());
			return 1;
		}
		std::printf("World saved to %s\n", Options.SaveFile.c_str());
	}
	std::printf("Result: Succeeded\n");
	return 0;
}
