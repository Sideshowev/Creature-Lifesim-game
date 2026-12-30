// SimCheck: runs the simulation with nothing on screen, far faster than play,
// and checks that creatures live and learn well (scope doc, Step 11).
//
// It runs the design's thirteen checks, one more on requests, one on gates
// and one on a new game. Where a check needs teaching, a test caretaker stands in for the
// hand and follows a fixed routine. The same seed gives the same run, so a
// change can be compared fairly. Every world run writes out its world graphs
// and its event log.
//
// This is a tool for tuning. It is never part of the game: the player has no
// way to speed time up.
//
//   SimCheck [--full] [--out FOLDER] [--only NAME] [--seed N] [--no-files]
//
//   --full      Longer runs and more seeds. Takes a good while.
//   --out       Where the graphs and logs go. Default: check-output
//   --only      Run one check: alone, reward, punishment, word, request,
//               forgetting, sleep, breeding, gate, newgame, population,
//               variety, individuals or speed.
//               "alone" also gives "learning alone" and "a lifetime".
//   --seed      The starting chance. Default: 1
//   --no-files  Write nothing to disk.
//
// It can also watch instead of check. See SimWatch.h.
//
//   SimCheck --watch HOURS [--world FILE] [--creature ID] [--save FILE]
//
// The exit code is 0 when every check that ran passed.

#include "SimClock.h"
#include "SimInspect.h"
#include "SimPlay.h"
#include "SimRunWriter.h"
#include "SimWatch.h"
#include "SimWorldKit.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include <vector>

namespace
{
	using SimRun::StepsPerHour;
	using SimRun::StepsPerSecond;
	using SimRun::Text;

	struct FOptions
	{
		bool bFull = false;
		bool bFiles = true;
		std::string OutDir = "check-output";
		std::string Only;
		std::uint64_t Seed = 1;
	};

	struct FCheckResult
	{
		std::string Name;
		std::string PassesWhen;
		bool bPass = false;
		std::vector<std::string> Lines;
	};

	std::size_t Idx(int Value)
	{
		return static_cast<std::size_t>(Value);
	}

	int K(EObjectKind Kind)
	{
		return static_cast<int>(Kind);
	}

	double Hours(const FWorld& World)
	{
		return World.GetSeconds() / 3600.0;
	}

	FWorldRules CheckRules()
	{
		FWorldRules Rules;
		Rules.EventsKept = 20000;   // So an hour's events are never lost before they are written.
		return Rules;
	}

	// The checks' writer: writes nothing when the options say so.
	class FRunWriter : public SimRun::FRunWriter
	{
	public:
		FRunWriter(const FOptions& Options, const std::string& Name)
			: SimRun::FRunWriter(Options.bFiles, Options.OutDir, Name)
		{
		}
	};

	// ---- Small helpers -------------------------------------------------------

	struct FShare
	{
		std::int64_t Of = 0;
		std::int64_t Hits = 0;

		void Add(bool bHit)
		{
			++Of;
			Hits += bHit ? 1 : 0;
		}

		double Get() const
		{
			return Of > 0 ? static_cast<double>(Hits) / static_cast<double>(Of) : 0.0;
		}
	};

	bool Chose(const FWorldCreature& Body, EAction Action, EObjectKind Kind)
	{
		return Body.Creature.GetAction() == Action && Body.Creature.GetFocusKind() == K(Kind);
	}

	double Distance(FVec2 A, FVec2 B)
	{
		return std::sqrt((A.X - B.X) * (A.X - B.X) + (A.Y - B.Y) * (A.Y - B.Y));
	}

	// How far the creature is from the nearest thing of a kind in its area. Very far if there is none.
	double DistanceToNearest(const FWorld& World, const FWorldCreature& Body, EObjectKind Kind)
	{
		double Best = 1.0e9;
		for (int Index = 0; Index < World.GetObjectCount(); ++Index)
		{
			const FWorldObject& Object = World.GetObjectAt(Index);
			if (Object.bRemoved || Object.Area != Body.Area || World.GetObjectType(Object.Type).Kind != Kind)
			{
				continue;
			}
			Best = std::min(Best, Distance(Object.Position, Body.Position));
		}
		return Best;
	}

	int FindObjectOfKind(const FWorld& World, EObjectKind Kind, int Area)
	{
		for (int Index = 0; Index < World.GetObjectCount(); ++Index)
		{
			const FWorldObject& Object = World.GetObjectAt(Index);
			if (!Object.bRemoved && Object.Area == Area && World.GetObjectType(Object.Type).Kind == Kind)
			{
				return Object.Id;
			}
		}
		return SimWorld::NoObject;
	}

	// How strongly its brain ties an action to a kind of thing, over every feeling.
	double LinkTo(const FWorldCreature& Body, EObjectKind Kind, EAction Action)
	{
		double Sum = 0.0;
		for (int Drive = SimBrain::NoDrive; Drive < SimTypes::DriveCount; ++Drive)
		{
			Sum += std::max(0.0, Body.Creature.GetBrain().GetLink(Drive, K(Kind), Action));
		}
		return Sum;
	}

	FCreature MakeAdult(int Starter, ESex Sex, std::uint64_t Seed, std::uint64_t Stream, double Age = 0.3)
	{
		FCreature Creature(SimGenome::MakeStarter(Starter), Sex, Seed, Stream);
		Creature.GetChemistry().Set(EChemical::Age, Age);
		Creature.GetChemistry().Set(EChemical::Energy, 1.0);
		Creature.Step(FCreatureSenses());
		return Creature;
	}

	// ---- The test caretaker ----------------------------------------------------
	//
	// It stands in for the hand and follows fixed routines. It does only what
	// the hand can do: appear, scratch, slap, carry a loose thing, point, speak.

	namespace Caretaker
	{
		// Appears beside the creature, scratches or slaps it, and goes.
		bool Touch(FWorld& World, int Id, bool bSlap)
		{
			const FWorldCreature* Body = World.FindCreature(Id);
			if (Body == nullptr || Body->Creature.IsDead())
			{
				return false;
			}
			World.MoveHand(Body->Area, FVec2{Body->Position.X + 0.5, Body->Position.Y + 0.5});
			const bool bDone = bSlap ? World.Slap(Id) : World.Scratch(Id);
			World.HideHand();
			return bDone;
		}

		// True while the creature is doing this to that, close enough for a watching caretaker to see it.
		bool SeesItDoing(const FWorld& World, int Id, EAction Action, EObjectKind Kind)
		{
			const FWorldCreature* Body = World.FindCreature(Id);
			return Body != nullptr && !Body->Creature.IsDead() && !Body->Creature.IsSleeping() && Chose(*Body, Action, Kind)
				&& DistanceToNearest(World, *Body, Kind) <= 1.5;
		}

		// Scratches (or slaps) the creature each time it is seen doing this to
		// that, until it has been touched Count times or the time runs out.
		// Returns how many touches it gave. OutSteps is how long it took.
		int Teach(FWorld& World, int Id, EAction Action, EObjectKind Kind, bool bSlap, int Count, double MaxSeconds,
			std::int64_t& OutSteps, FRunWriter* Writer = nullptr)
		{
			int Given = 0;
			const std::int64_t MaxSteps = static_cast<std::int64_t>(MaxSeconds * StepsPerSecond);
			OutSteps = 0;
			while (OutSteps < MaxSteps && Given < Count)
			{
				World.Step();
				++OutSteps;
				if (Writer != nullptr)
				{
					Writer->Tick(World);
				}
				if (SeesItDoing(World, Id, Action, Kind) && Touch(World, Id, bSlap))
				{
					++Given;
				}
			}
			return Given;
		}

		// One word lesson: get attention, say the word, reward.
		// It brings the thing to the creature, points at it, waits for the
		// creature to look, says the word and scratches. Returns false if the
		// creature never looked.
		bool WordLesson(FWorld& World, int Id, int ObjectId, const char* Word, FRunWriter* Writer = nullptr)
		{
			const FWorldCreature* Body = World.FindCreature(Id);
			const FWorldObject* Object = World.FindObject(ObjectId);
			if (Body == nullptr || Object == nullptr || Body->Creature.IsDead())
			{
				return false;
			}
			const EObjectKind Kind = World.GetObjectType(Object->Type).Kind;

			// A sleeping creature is left to sleep: the caretaker waits, up to ten minutes.
			for (int Step = 0; Step < 600 * StepsPerSecond && Body->Creature.IsSleeping(); ++Step)
			{
				World.Step();
				if (Writer != nullptr)
				{
					Writer->Tick(World);
				}
				Body = World.FindCreature(Id);
			}
			Object = World.FindObject(ObjectId);
			if (Body->Creature.IsSleeping() || Body->Creature.IsDead() || Object == nullptr
				|| (Object->CarriedById != SimWorld::NoCreature && Object->CarriedById != Id))
			{
				return false;
			}

			// Carry the thing over and set it down in front of the creature.
			// If the creature is holding it already, the hand only comes over to point.
			// A thing that cannot be carried is pointed at where it stands, from the creature's side of it.
			const FVec2 InFront{Body->Position.X + std::cos(Body->Facing) * 1.0, Body->Position.Y + std::sin(Body->Facing) * 1.0};
			if (!World.GetObjectType(Object->Type).bLoose)
			{
				if (Object->Area != Body->Area)
				{
					return false;
				}
				const double Away = std::max(0.001, Distance(Object->Position, Body->Position));
				const double Reach = std::min(1.0, Away * 0.5);
				World.MoveHand(Object->Area, FVec2{Object->Position.X + (Body->Position.X - Object->Position.X) / Away * Reach,
					Object->Position.Y + (Body->Position.Y - Object->Position.Y) / Away * Reach});
			}
			else if (Object->CarriedById == SimWorld::NoCreature)
			{
				World.MoveHand(Object->Area, Object->Position);
				if (!World.PickUp(ObjectId))
				{
					World.HideHand();
					return false;
				}
				World.MoveHand(Body->Area, InFront);
				World.PutDown();
			}
			else
			{
				World.MoveHand(Body->Area, InFront);
			}
			World.PointAtObject(ObjectId);

			// Wait for it to look.
			bool bLooked = false;
			for (int Step = 0; Step < 20 * StepsPerSecond && !bLooked; ++Step)
			{
				World.Step();
				if (Writer != nullptr)
				{
					Writer->Tick(World);
				}
				Body = World.FindCreature(Id);
				bLooked = !Body->Creature.IsSleeping() && Body->Creature.GetFocusKind() == K(Kind);
			}
			if (bLooked)
			{
				// A typed word carries only so far. If the pupil was out of earshot the lesson did not happen.
				if (World.Say(Word) < 1)
				{
					World.HideHand();
					return false;
				}
				World.Step();
				if (Writer != nullptr)
				{
					Writer->Tick(World);
				}
				Body = World.FindCreature(Id);
				World.MoveHand(Body->Area, FVec2{Body->Position.X + 0.5, Body->Position.Y + 0.5});
				World.Scratch(Id);
			}
			World.HideHand();
			return bLooked;
		}

		// Carries every toy in the world to a place no creature can reach.
		// A toy a creature is holding cannot be taken from it, so the
		// caretaker waits and takes it as soon as it has been put down.
		// Returns false if a creature still held one after an hour.
		bool TakeToysAway(FWorld& World, int StoreArea)
		{
			for (int Second = 0; Second <= 3600; ++Second)
			{
				bool bAnyLeft = false;
				for (int Index = 0; Index < World.GetObjectCount(); ++Index)
				{
					const FWorldObject Object = World.GetObjectAt(Index);
					if (Object.bRemoved || Object.Area == StoreArea || World.GetObjectType(Object.Type).Kind != EObjectKind::Toy)
					{
						continue;
					}
					World.MoveHand(Object.Area, Object.Position);
					if (World.PickUp(Object.Id))
					{
						World.MoveHand(StoreArea, FVec2{100.0, 100.0});
						World.PutDown();
					}
					else
					{
						bAnyLeft = true;
					}
				}
				World.HideHand();
				if (!bAnyLeft)
				{
					return true;
				}
				for (int Step = 0; Step < StepsPerSecond; ++Step)
				{
					World.Step();
				}
			}
			return false;
		}
	}

	// A plain room with a toy, a bed and a fruit plant, and one adult in it.
	struct FLessonRoom
	{
		int Room = SimWorld::NoArea;
		int Toy = SimWorld::NoObject;
		int Bed = SimWorld::NoObject;
		int Id = SimWorld::NoCreature;
	};

	FLessonRoom BuildLessonRoom(FWorld& World, std::uint64_t Seed, bool bWithToy = true)
	{
		const double HalfSize = 6.0;
		FLessonRoom Made;
		const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
		FAreaSetup Room;
		Room.HalfSize = FVec2{HalfSize, HalfSize};
		Room.Lamp = 0.6;
		Made.Room = World.AddArea(Room);
		if (bWithToy)
		{
			Made.Toy = World.AddObject(Types.Toy, Made.Room, FVec2{2.0, 0.0});
		}
		Made.Bed = World.AddObject(Types.Bed, Made.Room, FVec2{-HalfSize + 1.5, -HalfSize + 1.5});
		World.AddObject(Types.FruitPlant, Made.Room, FVec2{-HalfSize + 1.5, HalfSize - 1.5});
		Made.Id = World.AddCreature(MakeAdult(static_cast<int>(Seed % 5), ESex::Female, Seed, 1), Made.Room, FVec2{0.0, 0.0});
		return Made;
	}

	template <typename TEach>
	void Run(FWorld& World, double Seconds, TEach Each)
	{
		const std::int64_t Steps = static_cast<std::int64_t>(Seconds * StepsPerSecond + 0.5);
		for (std::int64_t Step = 0; Step < Steps; ++Step)
		{
			World.Step();
			Each();
		}
	}

	void Run(FWorld& World, double Seconds)
	{
		Run(World, Seconds, []() {});
	}

	// The share of its decisions, over the next while, that were this action on that kind.
	double MeasureShare(FWorld& World, int Id, EAction Action, EObjectKind Kind, double Seconds)
	{
		FShare Share;
		Run(World, Seconds, [&]()
		{
			const FWorldCreature* Body = World.FindCreature(Id);
			if (Body != nullptr && Body->Creature.DecidedThisStep())
			{
				Share.Add(Chose(*Body, Action, Kind));
			}
		});
		return Share.Get();
	}

	// ---- Alone, Learning alone, A lifetime -----------------------------------

	constexpr double ShortSight = 12.0;   // Metres.

	// What a hatchling with no caretaker decides while it is hungry, in its first
	// 3 days and in days 7 to 12.
	struct FHungryChoices
	{
		FShare EatEarly;      // While it is hungry: how often it decides to eat.
		FShare EatLate;
		FShare HungryEarly;   // How much of its waking time it is hungry.
		FShare HungryLate;
		double LinkAtHatching = 0.0;
		double LinkLater = 0.0;
	};

	FHungryChoices ReadHungryChoices(std::uint64_t Seed, int Starter)
	{
		FGenome Genome = SimGenome::MakeStarter(Starter);
		for (int Index = 0; Index < Genome.Count; ++Index)
		{
			FGene& Gene = Genome.Genes[static_cast<std::size_t>(Index)];
			if (Gene.Type == EGeneType::Number && Gene.Id == static_cast<std::uint16_t>(ENumberGene::SightRange))
			{
				Gene.Value = ShortSight;
			}
		}
		FWorld World(Seed, CheckRules());
		const SimWorldKit::FTestValley Valley = SimWorldKit::BuildTestValley(World);
		const int Id = World.AddCreature(Genome, Starter % 2 == 0 ? ESex::Female : ESex::Male, Valley.Cradle, FVec2{0.0, 0.0});

		FHungryChoices Out;
		while (World.GetStepCount() < 12 * StepsPerHour)
		{
			World.Step();
			const FWorldCreature* Body = World.FindCreature(Id);
			if (Body == nullptr || Body->Creature.IsDead())
			{
				break;
			}
			if (World.GetStepCount() == 1)
			{
				Out.LinkAtHatching = LinkTo(*Body, EObjectKind::Fruit, EAction::Eat) + LinkTo(*Body, EObjectKind::Food, EAction::Eat);
			}
			Out.LinkLater = LinkTo(*Body, EObjectKind::Fruit, EAction::Eat) + LinkTo(*Body, EObjectKind::Food, EAction::Eat);
			const double Hour = Hours(World);
			const bool bEarly = Hour < 3.0;
			if (Body->Creature.IsSleeping() || (!bEarly && Hour < 6.0))
			{
				continue;
			}
			const bool bHungry = Body->Creature.GetChemistry().GetDrive(EDrive::Hunger) >= 0.4;
			(bEarly ? Out.HungryEarly : Out.HungryLate).Add(bHungry);
			if (bHungry && Body->Creature.DecidedThisStep())
			{
				(bEarly ? Out.EatEarly : Out.EatLate).Add(Chose(*Body, EAction::Eat, EObjectKind::Fruit) || Chose(*Body, EAction::Eat, EObjectKind::Food));
			}
		}
		return Out;
	}

	void CheckAlone(const FOptions& Options, std::vector<FCheckResult>& Results)
	{
		FCheckResult Alone;
		Alone.Name = "Alone";
		Alone.PassesWhen = "A hatchling with no caretaker finds food, sleeps and reaches adulthood in a world with enough food.";
		FCheckResult Learning;
		Learning.Name = "Learning alone";
		Learning.PassesWhen = "After a few days it eats when hungry far more often than it did at hatching.";
		Learning.Lines.push_back("Hungry here means its hunger is 0.4 or more. A day is an hour of play.");
		Learning.Lines.push_back(Text("These hatchlings see %.0f metres. With the sight of the starters they find food before they are ever hungry in this small valley, and there is nothing to read.", ShortSight));
		FCheckResult Lifetime;
		Lifetime.Name = "A lifetime";
		Lifetime.PassesWhen = "An undisturbed, well-fed life lasts about 80 hours.";

		const int Starters = Options.bFull ? SimGenome::StarterCount() : 2;
		Alone.bPass = true;
		Learning.bPass = true;
		Lifetime.bPass = true;
		int LearningRead = 0;
		for (int Starter = 0; Starter < Starters; ++Starter)
		{
			FWorld World(Options.Seed + static_cast<std::uint64_t>(Starter), CheckRules());
			const SimWorldKit::FTestValley Valley = SimWorldKit::BuildTestValley(World);
			const int Id = World.AddCreature(SimGenome::MakeStarter(Starter), Starter % 2 == 0 ? ESex::Female : ESex::Male,
				Valley.Cradle, FVec2{0.0, 0.0});
			FRunWriter Writer(Options, Text("alone-%s", SimGenome::StarterName(Starter)));

			std::int64_t AsleepStepsBeforeAdult = 0;
			std::int64_t NoEnergySteps = 0;
			std::int64_t LivedSteps = 0;
			int BitesBeforeAdult = 0;
			double AdultAtHour = -1.0;
			const std::int64_t MaxSteps = 100 * StepsPerHour;
			while (World.GetStepCount() < MaxSteps)
			{
				World.Step();
				Writer.Tick(World);
				const FWorldCreature* Body = World.FindCreature(Id);
				if (Body == nullptr || Body->Creature.IsDead())
				{
					break;
				}
				++LivedSteps;
				const double Hour = Hours(World);
				const FChemistry& Chemistry = Body->Creature.GetChemistry();
				NoEnergySteps += Chemistry.Get(EChemical::Energy) <= 0.0 ? 1 : 0;
				if (AdultAtHour < 0.0)
				{
					AsleepStepsBeforeAdult += Body->Creature.IsSleeping() ? 1 : 0;
					BitesBeforeAdult = Body->BitesEaten;
					if (Body->Creature.GetStage() == ELifeStage::Adult)
					{
						AdultAtHour = Hour;
					}
				}
			}
			Run(World, 2.0);   // So the world has noted the death.
			Writer.Finish(World);

			const FLifeRecord* Record = World.FindRecord(Id);
			const bool bDied = Record != nullptr && Record->bDead;
			const double SleptHours = static_cast<double>(AsleepStepsBeforeAdult) / static_cast<double>(StepsPerHour);
			const bool bAloneOk = AdultAtHour > 0.0 && BitesBeforeAdult > 0 && AsleepStepsBeforeAdult > 0;
			Alone.bPass = Alone.bPass && bAloneOk;
			Alone.Lines.push_back(Text("%-8s %s: adult at hour %.1f, after %d bites and %.1f hours asleep",
				SimGenome::StarterName(Starter), bAloneOk ? "ok " : "NOT", AdultAtHour, BitesBeforeAdult, SleptHours));

			const FHungryChoices Read = ReadHungryChoices(Options.Seed + static_cast<std::uint64_t>(Starter), Starter);
			const double HungryEarly = Read.HungryEarly.Get();
			const double HungryLate = Read.HungryLate.Get();
			// Either it chooses eating much more often when hungry, or it has
			// learned to eat before hunger builds and is hungry half as often.
			// One that was never hungry in its first days gives no reading.
			const bool bLearningRead = HungryEarly >= 0.01 && Read.EatEarly.Of > 0;
			const bool bLearningOk = bLearningRead
				&& ((Read.EatLate.Of > 0 && Read.EatLate.Get() >= 1.5 * Read.EatEarly.Get()) || HungryLate <= 0.5 * HungryEarly);
			LearningRead += bLearningRead ? 1 : 0;
			Learning.bPass = Learning.bPass && (bLearningOk || !bLearningRead);
			Learning.Lines.push_back(Text(
				"%-8s %s: when hungry it chose to eat in %.0f%% of its decisions in its first 3 days and %.0f%% in days 7 to 12. It was hungry %.1f%% and then %.1f%% of its waking time. Its ties from food to eating grew from %.2f at hatching to %.2f at day 12",
				SimGenome::StarterName(Starter), bLearningOk ? "ok " : (bLearningRead ? "NOT" : "-- "), 100.0 * Read.EatEarly.Get(), 100.0 * Read.EatLate.Get(),
				100.0 * HungryEarly, 100.0 * HungryLate, Read.LinkAtHatching, Read.LinkLater));

			const double NoEnergyShare = LivedSteps > 0 ? static_cast<double>(NoEnergySteps) / static_cast<double>(LivedSteps) : 0.0;
			const bool bLifeOk = bDied && Record->Cause == ECauseOfDeath::OldAge && Record->AgeHours >= 72.0 && Record->AgeHours <= 88.0;
			Lifetime.bPass = Lifetime.bPass && bLifeOk;
			Lifetime.Lines.push_back(Text("%-8s %s: %s at %.1f hours, out of energy %.1f%% of its life",
				SimGenome::StarterName(Starter), bLifeOk ? "ok " : "NOT",
				bDied ? SimInspect::NameOf(Record->Cause) : "still alive", bDied ? Record->AgeHours : Hours(World), 100.0 * NoEnergyShare));
		}
		Learning.bPass = Learning.bPass && LearningRead > 0;
		Learning.Lines.push_back(Text("%d of %d gave a reading. One marked -- was never hungry in its first days, so there is nothing to compare.", LearningRead, Starters));
		Results.push_back(Alone);
		Results.push_back(Learning);
		Results.push_back(Lifetime);
	}

	// ---- Reward and Punishment --------------------------------------------------

	// Twins in twin rooms. One is touched each time it does the thing, the
	// other never. Afterwards, how often does each do it?
	struct FTwinShares
	{
		int Given = 0;
		double Taught = 0.0;
		double Control = 0.0;
	};

	FTwinShares RunTouchTwins(std::uint64_t Seed, EAction Action, bool bSlap, int Count)
	{
		FWorld TaughtWorld(Seed, CheckRules());
		FWorld ControlWorld(Seed, CheckRules());
		const FLessonRoom Taught = BuildLessonRoom(TaughtWorld, Seed);
		const FLessonRoom Control = BuildLessonRoom(ControlWorld, Seed);
		Run(TaughtWorld, 300.0);
		Run(ControlWorld, 300.0);

		FTwinShares Out;
		std::int64_t Steps = 0;
		Out.Given = Caretaker::Teach(TaughtWorld, Taught.Id, Action, EObjectKind::Toy, bSlap, Count, 3600.0, Steps);
		Run(ControlWorld, static_cast<double>(Steps) / StepsPerSecond);
		Out.Taught = MeasureShare(TaughtWorld, Taught.Id, Action, EObjectKind::Toy, 1800.0);
		Out.Control = MeasureShare(ControlWorld, Control.Id, Action, EObjectKind::Toy, 1800.0);
		return Out;
	}

	void CheckReward(const FOptions& Options, std::vector<FCheckResult>& Results)
	{
		FCheckResult Check;
		Check.Name = "Reward";
		Check.PassesWhen = "An action rewarded a handful of times becomes clearly more likely in the same situation.";
		const int Seeds = Options.bFull ? 8 : 4;
		int Passed = 0;
		for (int Index = 0; Index < Seeds; ++Index)
		{
			const FTwinShares Twins = RunTouchTwins(Options.Seed + 100 + static_cast<std::uint64_t>(Index), EAction::Pull, false, 6);
			const bool bOk = Twins.Given == 6 && Twins.Taught >= 2.0 * Twins.Control && Twins.Taught - Twins.Control >= 0.05;
			Passed += bOk ? 1 : 0;
			Check.Lines.push_back(Text("pair %d %s: scratched %d times for pulling the toy. In the next 30 minutes it pulls the toy in %.1f%% of its decisions, its unrewarded twin in %.1f%%",
				Index + 1, bOk ? "ok " : "NOT", Twins.Given, 100.0 * Twins.Taught, 100.0 * Twins.Control));
		}
		Check.bPass = Passed >= Seeds - 1;
		Check.Lines.push_back(Text("%d of %d pairs passed. The check allows one miss.", Passed, Seeds));
		Results.push_back(Check);
	}

	void CheckPunishment(const FOptions& Options, std::vector<FCheckResult>& Results)
	{
		FCheckResult Check;
		Check.Name = "Punishment";
		Check.PassesWhen = "An action slapped a handful of times becomes less likely, and a creature slapped heavily comes to avoid the hand.";
		Check.Lines.push_back("A pair marked -- gave no reading: its untouched twin did not do the thing either.");
		const int Seeds = Options.bFull ? 12 : 6;

		// Part one: pushing the toy, which it is born liking, slapped six times.
		// A pair whose unslapped twin hardly pushes the toy either says nothing and is left out.
		// The livelier the valley, the fewer wembits push the toy by themselves,
		// so keep trying pairs until enough of them can be read.
		const int WantedReadings = Seeds / 2 + 1;
		const int MostPairs = Seeds * 3;
		int Passed = 0;
		int Read = 0;
		for (int Index = 0; Index < MostPairs && (Index < Seeds || Read < WantedReadings); ++Index)
		{
			const FTwinShares Twins = RunTouchTwins(Options.Seed + 200 + static_cast<std::uint64_t>(Index), EAction::Push, true, 6);
			const bool bReading = Twins.Given >= 1 && Twins.Control >= 0.02;
			// It may well stop before the sixth slap. That is the lesson working.
			const bool bOk = bReading && Twins.Taught <= 0.5 * Twins.Control;
			Read += bReading ? 1 : 0;
			Passed += bOk ? 1 : 0;
			Check.Lines.push_back(Text("pair %d %s: slapped %d times for pushing the toy. In the next 30 minutes it pushes the toy in %.1f%% of its decisions, its unslapped twin in %.1f%%",
				Index + 1, bOk ? "ok " : (bReading ? "NOT" : "-- "), Twins.Given, 100.0 * Twins.Taught, 100.0 * Twins.Control));
		}
		const bool bActionOk = Read >= WantedReadings && Passed >= Read - 1;
		Check.Lines.push_back(Text("%d of the %d pairs that gave a reading passed. The check allows one miss.", Passed, Read));

		// Part two: the hand stays in one place. One twin is slapped whenever
		// it comes within reach, twelve times in all. Then: who stays near the hand?
		int Avoided = 0;
		int AvoidRead = 0;
		for (int Index = 0; Index < Seeds; ++Index)
		{
			const std::uint64_t Seed = Options.Seed + 300 + static_cast<std::uint64_t>(Index);
			FWorld SlappedWorld(Seed, CheckRules());
			FWorld ControlWorld(Seed, CheckRules());
			const FLessonRoom Slapped = BuildLessonRoom(SlappedWorld, Seed);
			const FLessonRoom Control = BuildLessonRoom(ControlWorld, Seed);
			const FVec2 HandAt{0.0, 3.0};
			Run(SlappedWorld, 60.0);
			Run(ControlWorld, 60.0);
			SlappedWorld.MoveHand(Slapped.Room, HandAt);
			ControlWorld.MoveHand(Control.Room, HandAt);

			int Slaps = 0;
			std::int64_t Steps = 0;
			while (Steps < 1800 * StepsPerSecond && Slaps < 12)
			{
				SlappedWorld.Step();
				++Steps;
				Slaps += SlappedWorld.Slap(Slapped.Id) ? 1 : 0;
			}
			Run(ControlWorld, static_cast<double>(Steps) / StepsPerSecond);

			// Half an hour with the hand still there. A creature knows where
			// the hand is only while it can see it, so the measure is what it
			// does when it notices the hand: go to it, or get away from it.
			struct FSeen
			{
				FShare Near;
				std::int64_t Noticed = 0;
				std::int64_t Came = 0;
				std::int64_t Fled = 0;
			};
			const auto Watch = [&HandAt](FWorld& World, int Id)
			{
				FSeen Seen;
				Run(World, 1800.0, [&]()
				{
					const FWorldCreature* Body = World.FindCreature(Id);
					Seen.Near.Add(Distance(Body->Position, HandAt) <= 2.0);
					if (Body->Creature.DecidedThisStep() && Body->Creature.GetFocusKind() == K(EObjectKind::Hand))
					{
						++Seen.Noticed;
						Seen.Came += Body->Creature.GetAction() == EAction::Come ? 1 : 0;
						Seen.Fled += Body->Creature.GetAction() == EAction::Run ? 1 : 0;
					}
				});
				return Seen;
			};
			const FSeen Hit = Watch(SlappedWorld, Slapped.Id);
			const FSeen Not = Watch(ControlWorld, Control.Id);
			const auto Pct = [](std::int64_t Part, std::int64_t Whole)
			{
				return Whole > 0 ? 100.0 * static_cast<double>(Part) / static_cast<double>(Whole) : 0.0;
			};
			// A reading needs a twin that does go to the hand. Avoiding: it goes
			// to the hand, and is near it, less than half as much as its twin.
			const bool bReading = Slaps >= 3 && Not.Noticed >= 20 && Pct(Not.Came, Not.Noticed) >= 20.0 && Not.Near.Get() >= 0.05;
			const bool bOk = bReading && Pct(Hit.Came, Hit.Noticed) <= 0.5 * Pct(Not.Came, Not.Noticed) && Hit.Near.Get() <= 0.5 * Not.Near.Get();
			AvoidRead += bReading ? 1 : 0;
			Avoided += bOk ? 1 : 0;
			Check.Lines.push_back(Text("pair %d %s: slapped %d times at the hand. In the next 30 minutes, when it notices the hand it goes to it %.0f%% of the time and gets away %.0f%%. Its unslapped twin: %.0f%% and %.0f%%. Within 2 metres of the hand: %.0f%% of the time, its twin %.0f%%",
				Index + 1, bOk ? "ok " : (bReading ? "NOT" : "-- "), Slaps, Pct(Hit.Came, Hit.Noticed), Pct(Hit.Fled, Hit.Noticed), Pct(Not.Came, Not.Noticed),
				Pct(Not.Fled, Not.Noticed), 100.0 * Hit.Near.Get(), 100.0 * Not.Near.Get()));
		}
		const bool bAvoidOk = AvoidRead >= Seeds / 2 && Avoided >= AvoidRead - 1;
		Check.Lines.push_back(Text("%d of the %d pairs that gave a reading came to avoid the hand. The check allows one miss.", Avoided, AvoidRead));
		Check.bPass = bActionOk && bAvoidOk;
		Results.push_back(Check);
	}

	// ---- A word ---------------------------------------------------------------

	bool KnowsWord(const FWorld& World, int Id, const char* Word, EObjectKind Kind, double* OutStrength = nullptr, int* OutSaid = nullptr)
	{
		FWordLine Lines[64];
		const int Count = SimInspect::ReadWords(World, Id, Lines, 64);
		for (int Index = 0; Index < Count; ++Index)
		{
			if (std::strcmp(Lines[Idx(Index)].Text.data(), Word) == 0)
			{
				if (OutStrength != nullptr)
				{
					*OutStrength = Lines[Idx(Index)].Strength;
				}
				if (OutSaid != nullptr)
				{
					*OutSaid = Lines[Idx(Index)].TimesSaid;
				}
				return Lines[Idx(Index)].bFirm && Lines[Idx(Index)].Meaning == EWordMeaning::Kind && Lines[Idx(Index)].Index == K(Kind);
			}
		}
		if (OutStrength != nullptr)
		{
			*OutStrength = 0.0;
		}
		if (OutSaid != nullptr)
		{
			*OutSaid = 0;
		}
		return false;
	}

	void CheckWord(const FOptions& Options, std::vector<FCheckResult>& Results)
	{
		FCheckResult Check;
		Check.Name = "A word";
		Check.PassesWhen = "A word taught with clear repeats is said back, and afterwards pulls the creature's attention.";
		const int Seeds = Options.bFull ? 6 : 3;
		int Passed = 0;
		int Read = 0;
		for (int Index = 0; Index < Seeds; ++Index)
		{
			const std::uint64_t Seed = Options.Seed + 400 + static_cast<std::uint64_t>(Index);
			FWorld World(Seed, CheckRules());
			// A room with a bed and a fruit plant and no toy. The word is for the bed, which it has no other reason to look at while it is rested.
			const FLessonRoom Room = BuildLessonRoom(World, Seed, false);
			FRunWriter Writer(Options, Text("word-%d", Index + 1));

			// A lesson every twelve minutes, until the pupil says the word
			// back. The design's aim is about ten, spread over two days of
			// play, which is two hours. The caretaker gives up after fourteen.
			int Lessons = 0;
			int Tries = 0;
			int SaidBackAfter = 0;
			std::int64_t VeryHungrySteps = 0;
			std::int64_t LessonSteps = 0;
			for (int Lesson = 0; Lesson < 14 && SaidBackAfter == 0; ++Lesson)
			{
				const std::int64_t Until = World.GetStepCount() + 12 * 60 * StepsPerSecond;
				// A lesson that finds it asleep or looking away is tried again a minute later.
				bool bTaught = false;
				for (int Try = 0; Try < 8 && !bTaught; ++Try)
				{
					++Tries;
					bTaught = Caretaker::WordLesson(World, Room.Id, Room.Bed, "bed", &Writer);
					if (!bTaught)
					{
						Run(World, 60.0, [&]() { Writer.Tick(World); });
					}
				}
				Lessons += bTaught ? 1 : 0;
				int SaidSoFar = 0;
				KnowsWord(World, Room.Id, "bed", EObjectKind::Bed, nullptr, &SaidSoFar);
				SaidBackAfter = SaidSoFar > 0 ? Lessons : 0;
				while (World.GetStepCount() < Until)
				{
					World.Step();
					Writer.Tick(World);
					// How the pupil fares meanwhile: a lesson's scratch also rewards whatever it was doing.
					const FChemistry& Chemistry = World.FindCreature(Room.Id)->Creature.GetChemistry();
					VeryHungrySteps += Chemistry.GetDrive(EDrive::Hunger) >= 0.8 ? 1 : 0;
					++LessonSteps;
				}
			}
			const int BitesInLessons = World.FindCreature(Room.Id)->BitesEaten;
			double Strength = 0.0;
			int TimesSaid = 0;
			const bool bKnows = KnowsWord(World, Room.Id, "bed", EObjectKind::Bed, &Strength, &TimesSaid);

			// Afterwards: does the word turn its eye to the bed? Each trial is
			// run twice from the very same moment, once with the word said and
			// once with nothing said, by saving the world and loading it
			// again. So the word is the only difference there can be.
			int Trials = 0;
			int WordOnly = 0;     // It looked with the word and would not have without.
			int Both = 0;         // It looked either way.
			int SilentOnly = 0;   // It looked without the word and not with it.
			std::vector<std::uint8_t> Moment;
			for (int Try = 0; Try < 200 && Trials < 40; ++Try)
			{
				// Wait until it is awake, can sense the bed, and is looking at something else.
				const auto Ready = [&]()
				{
					const FWorldCreature* Pupil = World.FindCreature(Room.Id);
					return !Pupil->Creature.IsSleeping() && Pupil->Creature.GetFocusKind() != K(EObjectKind::Bed)
						&& Pupil->Sensed[Idx(K(EObjectKind::Bed))].Nearness > 0.0;
				};
				for (int Step = 0; Step < 300 * StepsPerSecond && !Ready(); ++Step)
				{
					World.Step();
					Writer.Tick(World);
				}
				if (!Ready())
				{
					continue;
				}
				// The hand speaks from behind it, out of sight. If the pupil can
				// sense the hand anyway (it stands by a wall, say, and the hand
				// has nowhere to go but beside it), the trial is dropped: the
				// hand itself would draw its eye.
				const FWorldCreature* Body = World.FindCreature(Room.Id);
				World.MoveHand(Body->Area, FVec2{Body->Position.X - std::cos(Body->Facing) * 3.0, Body->Position.Y - std::sin(Body->Facing) * 3.0});
				World.Step();
				Writer.Tick(World);
				if (World.FindCreature(Room.Id)->Sensed[Idx(K(EObjectKind::Hand))].Nearness > 0.0 || !Ready())
				{
					World.HideHand();
					Run(World, 20.0, [&]() { Writer.Tick(World); });
					continue;
				}

				// Half a second on, is it looking at the bed? First with the word, then without.
				World.Save(Moment);
				World.Say("bed");
				Run(World, 0.5);
				const bool bWithWord = World.FindCreature(Room.Id)->Creature.GetFocusKind() == K(EObjectKind::Bed);
				World.Load(Moment.data(), Moment.size());
				Run(World, 0.5, [&]() { Writer.Tick(World); });
				const bool bWithout = World.FindCreature(Room.Id)->Creature.GetFocusKind() == K(EObjectKind::Bed);
				++Trials;
				WordOnly += (bWithWord && !bWithout) ? 1 : 0;
				Both += (bWithWord && bWithout) ? 1 : 0;
				SilentOnly += (!bWithWord && bWithout) ? 1 : 0;
				World.HideHand();
				Run(World, 20.0, [&]() { Writer.Tick(World); });
			}

			// Then the caretaker goes on using the word, twenty times in ten
			// minutes, whatever the pupil is looking at. Using a word must not unlearn it.
			for (int Use = 0; Use < 20; ++Use)
			{
				const FWorldCreature* Body = World.FindCreature(Room.Id);
				World.MoveHand(Body->Area, FVec2{Body->Position.X - std::cos(Body->Facing) * 3.0, Body->Position.Y - std::sin(Body->Facing) * 3.0});
				World.Say("bed");
				World.HideHand();
				Run(World, 30.0, [&]() { Writer.Tick(World); });
			}
			double StrengthAfterUse = 0.0;
			const bool bStillKnows = KnowsWord(World, Room.Id, "bed", EObjectKind::Bed, &StrengthAfterUse);
			Writer.Finish(World);

			// The word pulls its attention if, of the moments when it was not
			// about to look at the bed anyway, the word turned it there in at
			// least three of ten, and the word never worked the other way.
			const int NotAnyway = Trials - Both - SilentOnly;
			// A pupil that was about to look at the bed nearly every time gives no reading.
			const bool bReading = Trials >= 20 && NotAnyway >= 3;
			const bool bPulls = bReading && 10 * WordOnly >= 3 * NotAnyway && SilentOnly <= WordOnly / 4;
			const bool bOk = SaidBackAfter > 0 && bKnows && TimesSaid >= 1 && bPulls && bStillKnows;
			Read += bReading ? 1 : 0;
			Passed += bOk ? 1 : 0;
			Check.Lines.push_back(Text("pupil %d      during its lessons it ate %d bites and was very hungry (0.8 or more) %.0f%% of the time",
				Index + 1, BitesInLessons, LessonSteps > 0 ? 100.0 * static_cast<double>(VeryHungrySteps) / static_cast<double>(LessonSteps) : 0.0));
			Check.Lines.push_back(Text("pupil %d %s: %s after %d lessons, one every twelve minutes (%d tries). The word is tied to the bed at %.2f%s. In %d trials from the same moment with and without the word: the word alone turned its eye to the bed in %d, it looked either way in %d, and only without the word in %d. After twenty more uses of the word the tie is %.2f%s",
				Index + 1, bOk ? "ok " : (bReading ? "NOT" : "-- "), SaidBackAfter > 0 ? "it said the word back" : "it had not said the word back",
				Lessons, Tries, Strength, bKnows ? "" : " (not firm)", Trials, WordOnly, Both, SilentOnly,
				StrengthAfterUse, bStillKnows ? "" : " (no longer known)"));
		}
		Check.bPass = Read >= (Seeds + 1) / 2 && Passed >= Read - 1;
		Check.Lines.push_back(Text("%d of the %d pupils that gave a reading passed. The check allows one miss. A pupil marked -- was about to look at the bed anyway in nearly every trial.", Passed, Read));
		Results.push_back(Check);
	}

	// ---- A request ------------------------------------------------------------
	//
	// Not one of the design's thirteen checks. It covers the language step's
	// lines on requests: the word for an action nudges toward it, a word for
	// the act and a word for the thing together make a request, and rewarding
	// a creature after it follows a request makes it follow more readily.

	bool WordMeans(const FWorld& World, int Id, const char* Word, EWordMeaning Meaning, int MeaningIndex, double* OutStrength = nullptr)
	{
		FWordLine Lines[64];
		const int Count = SimInspect::ReadWords(World, Id, Lines, 64);
		for (int Index = 0; Index < Count; ++Index)
		{
			if (std::strcmp(Lines[Idx(Index)].Text.data(), Word) == 0)
			{
				if (OutStrength != nullptr)
				{
					*OutStrength = Lines[Idx(Index)].Strength;
				}
				return Lines[Idx(Index)].bFirm && Lines[Idx(Index)].Meaning == Meaning && Lines[Idx(Index)].Index == MeaningIndex;
			}
		}
		if (OutStrength != nullptr)
		{
			*OutStrength = 0.0;
		}
		return false;
	}

	// True if, in the next few seconds, it decides to pull the toy.
	bool DecidesToPullTheToy(FWorld& World, int Id, double Seconds)
	{
		bool bDid = false;
		Run(World, Seconds, [&]()
		{
			const FWorldCreature* Body = World.FindCreature(Id);
			bDid = bDid || (Body != nullptr && !Body->Creature.IsSleeping() && Chose(*Body, EAction::Pull, EObjectKind::Toy));
		});
		return bDid;
	}

	struct FRequestTrials
	{
		int Trials = 0;
		int AskedOnly = 0;    // It pulled the toy when asked and would not have otherwise.
		int Both = 0;         // It pulled the toy either way.
		int SilentOnly = 0;   // It pulled the toy unasked and not when asked.

		int NotAnyway() const
		{
			return Trials - Both - SilentOnly;
		}
	};

	// Asks "pull toy" in a number of moments. Each is run twice from the very
	// same moment, by saving the world and loading it again: once asked, and
	// once with the hand there and nothing said.
	// A creature has something it wants to do when what it favours scores
	// this much. With nothing on its mind the score is about 0.02. A plain
	// word it knows nudges by about 0.2.
	constexpr double BusyScore = 0.3;

	// Waits for a moment when a request to pull the toy would ask something
	// of it: it is awake, can sense the toy, and is not pulling it. With
	// bBusy, it must also have something else it wants to do. Up to five
	// minutes, or half an hour for a busy moment.
	bool WaitUntilNotPulling(FWorld& World, int Id, bool bBusy = false)
	{
		const auto Ready = [&]()
		{
			const FWorldCreature* Pupil = World.FindCreature(Id);
			const FBrainOutput& Made = Pupil->Creature.GetBrain().GetOutput();
			return !Pupil->Creature.IsSleeping() && !Chose(*Pupil, EAction::Pull, EObjectKind::Toy)
				&& Pupil->Sensed[Idx(K(EObjectKind::Toy))].Nearness > 0.0
				&& (!bBusy || (Made.Favourite != EAction::Pull && Made.Favourite == Made.Action && Made.FavouriteScore >= BusyScore));
		};
		const int MaxSteps = (bBusy ? 1800 : 300) * StepsPerSecond;
		for (int Step = 0; Step < MaxSteps && !Ready(); ++Step)
		{
			World.Step();
		}
		return Ready();
	}

	FRequestTrials RunRequestTrials(FWorld& World, int Id, int Count, const char* Words, bool bBusy = false)
	{
		FRequestTrials Out;
		std::vector<std::uint8_t> Moment;
		for (int Try = 0; Try < Count * 4 && Out.Trials < Count; ++Try)
		{
			if (!WaitUntilNotPulling(World, Id, bBusy))
			{
				continue;
			}
			const FWorldCreature* Body = World.FindCreature(Id);
			World.MoveHand(Body->Area, FVec2{Body->Position.X + 2.0, Body->Position.Y + 2.0});
			World.Save(Moment);
			World.Say(Words);
			const bool bAsked = DecidesToPullTheToy(World, Id, 5.0);
			World.Load(Moment.data(), Moment.size());
			const bool bSilent = DecidesToPullTheToy(World, Id, 5.0);
			++Out.Trials;
			Out.AskedOnly += (bAsked && !bSilent) ? 1 : 0;
			Out.Both += (bAsked && bSilent) ? 1 : 0;
			Out.SilentOnly += (!bAsked && bSilent) ? 1 : 0;
			World.HideHand();
			Run(World, 25.0);
		}
		return Out;
	}

	void CheckRequest(const FOptions& Options, std::vector<FCheckResult>& Results)
	{
		FCheckResult Check;
		Check.Name = "A request";
		Check.PassesWhen = "A creature that knows the words does what it is asked more often than not asked, and more readily once it has been rewarded for it.";
		Check.Lines.push_back("Not one of the design's thirteen checks. It covers the language step's lines on requests.");
		const int Seeds = Options.bFull ? 6 : 3;
		int Passed = 0;
		int Read = 0;
		for (int Index = 0; Index < Seeds; ++Index)
		{
			const std::uint64_t Seed = Options.Seed + 1400 + static_cast<std::uint64_t>(Index);
			FWorld World(Seed, CheckRules());
			const FLessonRoom Room = BuildLessonRoom(World, Seed, true);

			// The word for the thing: a lesson every six minutes until it is said back.
			int ToyLessons = 0;
			bool bToy = false;
			for (int Lesson = 0; Lesson < 20 && !bToy; ++Lesson)
			{
				const std::int64_t Until = World.GetStepCount() + 6 * 60 * StepsPerSecond;
				ToyLessons += Caretaker::WordLesson(World, Room.Id, Room.Toy, "toy") ? 1 : 0;
				bToy = WordMeans(World, Room.Id, "toy", EWordMeaning::Kind, K(EObjectKind::Toy));
				while (World.GetStepCount() < Until)
				{
					World.Step();
				}
			}

			// The word for the act: each time the caretaker sees it pull the
			// toy, it says "pull" and then scratches. Up to three hours.
			int PullLessons = 0;
			bool bPull = false;
			std::int64_t LastLesson = -1000;
			for (std::int64_t Step = 0; Step < 3 * StepsPerHour && PullLessons < 30 && !bPull; ++Step)
			{
				World.Step();
				if (World.GetStepCount() - LastLesson >= 5 * StepsPerSecond && Caretaker::SeesItDoing(World, Room.Id, EAction::Pull, EObjectKind::Toy))
				{
					const FWorldCreature* Body = World.FindCreature(Room.Id);
					World.MoveHand(Body->Area, FVec2{Body->Position.X + 0.5, Body->Position.Y + 0.5});
					if (World.Say("pull") >= 1)
					{
						World.Step();
						World.Scratch(Room.Id);
						++PullLessons;
						LastLesson = World.GetStepCount();
						bPull = WordMeans(World, Room.Id, "pull", EWordMeaning::Action, static_cast<int>(EAction::Pull));
					}
					World.HideHand();
				}
			}
			double ToyTie = 0.0;
			double PullTie = 0.0;
			bToy = WordMeans(World, Room.Id, "toy", EWordMeaning::Kind, K(EObjectKind::Toy), &ToyTie);
			bPull = WordMeans(World, Room.Id, "pull", EWordMeaning::Action, static_cast<int>(EAction::Pull), &PullTie);
			Run(World, 120.0);

			// Copies of this moment. Three are asked at once, each in a
			// different way. One is then asked twenty times and scratched
			// each time it does as asked. One is scratched as often for
			// pulling the toy with nothing asked.
			const int TrialCount = Options.bFull ? 60 : 40;
			std::vector<std::uint8_t> Start;
			World.Save(Start);
			const FRequestTrials ThingOnly = RunRequestTrials(World, Room.Id, TrialCount, "toy");
			World.Load(Start.data(), Start.size());
			const FRequestTrials ActOnly = RunRequestTrials(World, Room.Id, TrialCount, "pull");
			World.Load(Start.data(), Start.size());
			const FRequestTrials Before = RunRequestTrials(World, Room.Id, TrialCount, "pull toy");
			World.Load(Start.data(), Start.size());
			const FRequestTrials BusyBefore = RunRequestTrials(World, Room.Id, TrialCount, "pull toy", true);

			World.Load(Start.data(), Start.size());
			int Followed = 0;
			int Rewards = 0;
			for (int Round = 0; Round < 20; ++Round)
			{
				if (WaitUntilNotPulling(World, Room.Id))
				{
					const FWorldCreature* Body = World.FindCreature(Room.Id);
					World.MoveHand(Body->Area, FVec2{Body->Position.X + 2.0, Body->Position.Y + 2.0});
					World.Say("pull toy");
					bool bRewarded = false;
					bool bFollowed = false;
					Run(World, 6.0, [&]()
					{
						bFollowed = bFollowed || Chose(*World.FindCreature(Room.Id), EAction::Pull, EObjectKind::Toy);
						if (!bRewarded && Caretaker::SeesItDoing(World, Room.Id, EAction::Pull, EObjectKind::Toy))
						{
							bRewarded = Caretaker::Touch(World, Room.Id, false);
						}
					});
					Followed += bFollowed ? 1 : 0;
					Rewards += bRewarded ? 1 : 0;
					World.HideHand();
				}
				Run(World, 54.0);
			}
			const double AskedHeeding = World.FindCreature(Room.Id)->Creature.GetHeeding();
			const FRequestTrials BusyAsked = RunRequestTrials(World, Room.Id, TrialCount, "pull toy", true);

			World.Load(Start.data(), Start.size());
			int Unasked = 0;
			for (std::int64_t Step = 0; Step < 2 * StepsPerHour && Unasked < Rewards; ++Step)
			{
				World.Step();
				if (Step % (10 * StepsPerSecond) == 0 && Caretaker::SeesItDoing(World, Room.Id, EAction::Pull, EObjectKind::Toy))
				{
					Unasked += Caretaker::Touch(World, Room.Id, false) ? 1 : 0;
				}
			}
			Run(World, 54.0);
			const double UnaskedHeeding = World.FindCreature(Room.Id)->Creature.GetHeeding();
			const FRequestTrials BusyPlain = RunRequestTrials(World, Room.Id, TrialCount, "pull toy", true);

			const auto ShareOf = [](const FRequestTrials& Trials)
			{
				return Trials.NotAnyway() > 0 ? 100.0 * static_cast<double>(Trials.AskedOnly) / static_cast<double>(Trials.NotAnyway()) : 0.0;
			};
			// A pupil that never learned both words gives no reading: it
			// never pulled the toy of its own accord, so there was nothing
			// for the caretaker to name.
			const bool bReading = bToy && bPull && Before.NotAnyway() >= 5 && BusyAsked.NotAnyway() >= 5 && BusyPlain.NotAnyway() >= 5;
			// Asked with nothing else on its mind, it does so at least half the time, and asking never puts it off.
			const bool bWorks = 2 * Before.AskedOnly >= Before.NotAnyway() && Before.SilentOnly <= Before.AskedOnly / 3;
			// Readiness comes from being rewarded for doing as asked, and from nothing else.
			const bool bLearned = AskedHeeding >= 0.3 && UnaskedHeeding <= 0.05;
			// With something else on its mind, the readier twin does as asked at least as often.
			const bool bReadier = ShareOf(BusyAsked) >= ShareOf(BusyPlain);
			const bool bOk = bReading && bWorks && bLearned && bReadier;
			Read += bReading ? 1 : 0;
			Passed += bOk ? 1 : 0;
			Check.Lines.push_back(Text("pupil %d      \"toy\" after %d lessons (tie %.2f%s) and \"pull\" after %d (tie %.2f%s)",
				Index + 1, ToyLessons, ToyTie, bToy ? "" : ", not known", PullLessons, PullTie, bPull ? "" : ", not known as the act"));
			Check.Lines.push_back(Text("pupil %d %s: in moments it was not about to pull the toy anyway, it did so when asked \"toy\" in %d of %d (%.0f%%), \"pull\" in %d of %d (%.0f%%) and \"pull toy\" in %d of %d (%.0f%%). Unasked and not when asked: %d, %d and %d",
				Index + 1, bOk ? "ok " : (bReading ? "NOT" : "-- "), ThingOnly.AskedOnly, ThingOnly.NotAnyway(), ShareOf(ThingOnly),
				ActOnly.AskedOnly, ActOnly.NotAnyway(), ShareOf(ActOnly), Before.AskedOnly, Before.NotAnyway(), ShareOf(Before),
				ThingOnly.SilentOnly, ActOnly.SilentOnly, Before.SilentOnly));
			Check.Lines.push_back(Text("pupil %d      asked \"pull toy\" twenty times, it did as asked in %d and was scratched for it %d times: readiness %.2f. Its twin, scratched %d times for pulling the toy with nothing asked: readiness %.2f",
				Index + 1, Followed, Rewards, AskedHeeding, Unasked, UnaskedHeeding));
			Check.Lines.push_back(Text("pupil %d      asked \"pull toy\" while it had something else it wanted to do: %d of %d (%.0f%%) before any of that, then %d of %d (%.0f%%) for the one rewarded for doing as asked, and %d of %d (%.0f%%) for its twin",
				Index + 1, BusyBefore.AskedOnly, BusyBefore.NotAnyway(), ShareOf(BusyBefore), BusyAsked.AskedOnly, BusyAsked.NotAnyway(), ShareOf(BusyAsked),
				BusyPlain.AskedOnly, BusyPlain.NotAnyway(), ShareOf(BusyPlain)));
		}
		Check.bPass = Read >= (Seeds + 1) / 2 && Passed >= Read - 1;
		Check.Lines.push_back(Text("%d of the %d pupils that gave a reading passed. The check allows one miss. A pupil marked -- never pulled the toy of its own accord, so the caretaker had nothing to name.", Passed, Read));
		Results.push_back(Check);
	}

	// ---- Forgetting and Sleep ---------------------------------------------------

	// The test valley, with one more place that no creature can reach, where
	// the caretaker can put the toys away.
	struct FLessonValley
	{
		SimWorldKit::FTestValley Valley;
		int Store = SimWorld::NoArea;
		int Id = SimWorld::NoCreature;
	};

	FLessonValley BuildLessonValley(FWorld& World, int Starter)
	{
		FLessonValley Made;
		Made.Valley = SimWorldKit::BuildTestValley(World);
		FAreaSetup Store;
		Store.Centre = FVec2{100.0, 100.0};
		Store.HalfSize = FVec2{2.0, 2.0};
		Made.Store = World.AddArea(Store);
		Made.Id = World.AddCreature(SimGenome::MakeStarter(Starter), ESex::Female, Made.Valley.Cradle, FVec2{1.0, -1.0});
		return Made;
	}

	void CheckForgetting(const FOptions& Options, std::vector<FCheckResult>& Results)
	{
		FCheckResult Check;
		Check.Name = "Forgetting";
		Check.PassesWhen = "A lesson never repeated fades over days. A daily habit lasts.";
		const int Seeds = Options.bFull ? 4 : 2;
		const int Days = Options.bFull ? 36 : 18;   // A day is an hour of play.
		int Passed = 0;
		for (int Index = 0; Index < Seeds; ++Index)
		{
			const std::uint64_t Seed = Options.Seed + 500 + static_cast<std::uint64_t>(Index);
			FWorld OnceWorld(Seed, CheckRules());
			FWorld HabitWorld(Seed, CheckRules());
			const FLessonValley Once = BuildLessonValley(OnceWorld, Index % 5);
			const FLessonValley Habit = BuildLessonValley(HabitWorld, Index % 5);

			// Both are taught the same lesson: pulling the toy earns a scratch, eight times.
			std::int64_t Steps = 0;
			const int Given = Caretaker::Teach(OnceWorld, Once.Id, EAction::Pull, EObjectKind::Toy, false, 8, 4.0 * 3600.0, Steps);
			std::int64_t Same = 0;
			Caretaker::Teach(HabitWorld, Habit.Id, EAction::Pull, EObjectKind::Toy, false, 8, 4.0 * 3600.0, Same);
			const double LinkAtLesson = LinkTo(*OnceWorld.FindCreature(Once.Id), EObjectKind::Toy, EAction::Pull);

			// The toys are put away for both. For one the lesson is never
			// repeated. For the other the caretaker brings the toy back once a
			// day for a short session, rewards a pull or two, and takes it away again.
			const int HabitToy = FindObjectOfKind(HabitWorld, EObjectKind::Toy, Habit.Valley.Cradle);
			Caretaker::TakeToysAway(OnceWorld, Once.Store);
			Caretaker::TakeToysAway(HabitWorld, Habit.Store);
			int HabitDays = 0;
			double OnceAtHalf = 0.0;
			double HabitAtHalf = 0.0;
			for (int Day = 0; Day < Days; ++Day)
			{
				const std::int64_t DayEnds = HabitWorld.GetStepCount() + StepsPerHour;
				Run(OnceWorld, 3600.0);

				// The day's session, once the pupil is awake: at most five minutes and two scratches.
				const FWorldCreature* Pupil = HabitWorld.FindCreature(Habit.Id);
				while (Pupil->Creature.IsSleeping() && HabitWorld.GetStepCount() < DayEnds - 10 * 60 * StepsPerSecond)
				{
					HabitWorld.Step();
					Pupil = HabitWorld.FindCreature(Habit.Id);
				}
				const FWorldObject* Toy = HabitWorld.FindObject(HabitToy);
				if (!Pupil->Creature.IsSleeping() && !Pupil->Creature.IsDead() && Toy != nullptr)
				{
					HabitWorld.MoveHand(Toy->Area, Toy->Position);
					if (HabitWorld.PickUp(HabitToy))
					{
						HabitWorld.MoveHand(Pupil->Area, FVec2{Pupil->Position.X + std::cos(Pupil->Facing), Pupil->Position.Y + std::sin(Pupil->Facing)});
						HabitWorld.PutDown();
					}
					HabitWorld.HideHand();
					std::int64_t Spent = 0;
					HabitDays += Caretaker::Teach(HabitWorld, Habit.Id, EAction::Pull, EObjectKind::Toy, false, 2, 300.0, Spent) > 0 ? 1 : 0;
					Caretaker::TakeToysAway(HabitWorld, Habit.Store);
				}
				while (HabitWorld.GetStepCount() < DayEnds)
				{
					HabitWorld.Step();
				}
				if (Day + 1 == Days / 2)
				{
					OnceAtHalf = LinkTo(*OnceWorld.FindCreature(Once.Id), EObjectKind::Toy, EAction::Pull);
					HabitAtHalf = LinkTo(*HabitWorld.FindCreature(Habit.Id), EObjectKind::Toy, EAction::Pull);
				}
			}
			const FWorldCreature* OnceBody = OnceWorld.FindCreature(Once.Id);
			const FWorldCreature* HabitBody = HabitWorld.FindCreature(Habit.Id);
			const bool bBothAlive = OnceBody != nullptr && HabitBody != nullptr && !OnceBody->Creature.IsDead() && !HabitBody->Creature.IsDead();
			const double OnceLink = bBothAlive ? LinkTo(*OnceBody, EObjectKind::Toy, EAction::Pull) : 0.0;
			const double HabitLink = bBothAlive ? LinkTo(*HabitBody, EObjectKind::Toy, EAction::Pull) : 0.0;
			// Fading: well below where it started, and still falling. Lasting: at least nine tenths of where it started.
			const bool bOk = bBothAlive && Given == 8 && LinkAtLesson > 0.1 && OnceLink <= 0.7 * LinkAtLesson && OnceLink < OnceAtHalf
				&& HabitLink >= 0.9 * LinkAtLesson;
			Passed += bOk ? 1 : 0;
			Check.Lines.push_back(Text("pair %d %s: the tie from the toy to pulling was %.2f after the lesson. Never repeated: %.2f after %d days and %.2f after %d. Kept up in a short session each day (rewarded on %d days of %d): %.2f and %.2f",
				Index + 1, bOk ? "ok " : "NOT", LinkAtLesson, OnceAtHalf, Days / 2, OnceLink, Days, HabitDays, Days, HabitAtHalf, HabitLink));
		}
		Check.bPass = Passed == Seeds;
		Results.push_back(Check);
	}

	void CheckSleep(const FOptions& Options, std::vector<FCheckResult>& Results)
	{
		FCheckResult Check;
		Check.Name = "Sleep";
		Check.PassesWhen = "A creature kept from sleep learns worse than one that sleeps.";
		const int Seeds = Options.bFull ? 4 : 2;
		int Passed = 0;
		for (int Index = 0; Index < Seeds; ++Index)
		{
			const std::uint64_t Seed = Options.Seed + 600 + static_cast<std::uint64_t>(Index);
			FWorld SleeperWorld(Seed, CheckRules());
			FWorld AwakeWorld(Seed, CheckRules());
			const FLessonValley Sleeper = BuildLessonValley(SleeperWorld, Index % 5);
			const FLessonValley Awake = BuildLessonValley(AwakeWorld, Index % 5);

			// The same lesson for both, then the toys are put away for both.
			std::int64_t Steps = 0;
			const int Given = Caretaker::Teach(SleeperWorld, Sleeper.Id, EAction::Pull, EObjectKind::Toy, false, 8, 4.0 * 3600.0, Steps);
			std::int64_t Same = 0;
			Caretaker::Teach(AwakeWorld, Awake.Id, EAction::Pull, EObjectKind::Toy, false, 8, 4.0 * 3600.0, Same);
			const double LinkAtLesson = LinkTo(*SleeperWorld.FindCreature(Sleeper.Id), EObjectKind::Toy, EAction::Pull);
			Caretaker::TakeToysAway(SleeperWorld, Sleeper.Store);
			Caretaker::TakeToysAway(AwakeWorld, Awake.Store);

			// Eight hours. One sleeps as it likes. The other is kept from
			// sleep: this check clears its tiredness once a minute, which
			// nothing in the game can do.
			std::int64_t SleeperAsleep = 0;
			std::int64_t AwakeAsleep = 0;
			Run(SleeperWorld, 8.0 * 3600.0, [&]()
			{
				SleeperAsleep += SleeperWorld.FindCreature(Sleeper.Id)->Creature.IsSleeping() ? 1 : 0;
			});
			Run(AwakeWorld, 8.0 * 3600.0, [&]()
			{
				FWorldCreature* Body = AwakeWorld.FindCreature(Awake.Id);
				if (AwakeWorld.GetStepCount() % (60 * StepsPerSecond) == 0)
				{
					Body->Creature.GetChemistry().Set(EChemical::Tiredness, 0.0);
				}
				AwakeAsleep += Body->Creature.IsSleeping() ? 1 : 0;
			});
			const double SleeperLink = LinkTo(*SleeperWorld.FindCreature(Sleeper.Id), EObjectKind::Toy, EAction::Pull);
			const double AwakeLink = LinkTo(*AwakeWorld.FindCreature(Awake.Id), EObjectKind::Toy, EAction::Pull);
			const double SleptHours = static_cast<double>(SleeperAsleep) / static_cast<double>(StepsPerHour);
			const bool bOk = Given == 8 && SleptHours >= 0.25 && AwakeAsleep == 0 && SleeperLink >= 0.05 && SleeperLink >= 2.0 * AwakeLink;
			Passed += bOk ? 1 : 0;
			Check.Lines.push_back(Text("pair %d %s: the tie from the toy to pulling was %.2f after the lesson. Eight hours later the one that slept %.1f hours keeps %.2f, and the one kept awake keeps %.3f",
				Index + 1, bOk ? "ok " : "NOT", LinkAtLesson, SleptHours, SleeperLink, AwakeLink));
		}
		Check.bPass = Passed == Seeds;
		Results.push_back(Check);
	}

	// ---- Breeding and Population -------------------------------------------------

	void CheckBreeding(const FOptions& Options, std::vector<FCheckResult>& Results)
	{
		FCheckResult Check;
		Check.Name = "Breeding";
		Check.PassesWhen = "A well-fed pair has a few children across adulthood, not dozens.";
		const int Seeds = Options.bFull ? 3 : 1;
		int Passed = 0;
		for (int Index = 0; Index < Seeds; ++Index)
		{
			FWorld World(Options.Seed + 700 + static_cast<std::uint64_t>(Index), CheckRules());
			const SimWorldKit::FTestValley Valley = SimWorldKit::BuildTestValley(World);
			const int Mother = World.AddCreature(SimGenome::MakeStarter(Index % 5), ESex::Female, Valley.Cradle, FVec2{-1.0, 0.0});
			World.AddCreature(SimGenome::MakeStarter((Index + 1) % 5), ESex::Male, Valley.Cradle, FVec2{1.0, 0.0});
			FRunWriter Writer(Options, Text("breeding-%d", Index + 1));

			// Until the mother dies. Her children grow up beside her and breed in their turn.
			std::int64_t NoEnergy = 0;
			std::int64_t Lived = 0;
			int Peak = 0;
			while (World.GetStepCount() < 100 * StepsPerHour)
			{
				World.Step();
				Writer.Tick(World);
				const FWorldCreature* Body = World.FindCreature(Mother);
				if (Body == nullptr || Body->Creature.IsDead())
				{
					break;
				}
				++Lived;
				NoEnergy += Body->Creature.GetChemistry().Get(EChemical::Energy) <= 0.0 ? 1 : 0;
				if (World.GetStepCount() % StepsPerHour == 0)
				{
					Peak = std::max(Peak, World.GetLivingCreatureCount());
				}
			}
			Run(World, 2.0);   // So the world has noted her death.
			Writer.Finish(World);
			const FLifeRecord* Record = World.FindRecord(Mother);
			const int Children = Record != nullptr ? Record->Children : 0;
			const bool bOk = Record != nullptr && Record->bDead && Record->AgeHours >= 60.0 && Children >= 2 && Children <= 8;
			Passed += bOk ? 1 : 0;
			Check.Lines.push_back(Text("pair %d %s: the mother had %d children that hatched, and died at %.1f hours (%s). She was out of energy %.1f%% of her life. The valley held up to %d",
				Index + 1, bOk ? "ok " : "NOT", Children, Record != nullptr ? Record->AgeHours : 0.0,
				Record != nullptr ? SimInspect::NameOf(Record->Cause) : "?",
				Lived > 0 ? 100.0 * static_cast<double>(NoEnergy) / static_cast<double>(Lived) : 0.0, Peak));
		}
		Check.bPass = Passed == Seeds;
		Results.push_back(Check);
	}

	// How long one adult takes to open the gate of a sealed hall with the
	// caretaker's hand at it, in minutes, or -1 if it has not by then. The
	// hand stands by the gate and points at it. A teaching caretaker also
	// scratches the pupil each time it is seen pushing the gate.
	double MinutesToOpenAGate(std::uint64_t Seed, int Pupil, bool bTeach, double MinutesAllowed, int& OutScratches)
	{
		FWorld World(Seed, CheckRules());
		const SimWorldKit::FTestValley Valley = SimWorldKit::BuildTestValley(World);
		const SimWorldKit::FToolTypes Types = SimWorldKit::AddToolTypes(World);
		const SimWorldKit::FHall Hall = SimWorldKit::AddHall(World, Valley, Types);
		const FVec2 Gate = World.FindObject(Hall.GateId)->Position;
		const int Id = World.AddCreature(MakeAdult(Pupil % 5, Pupil % 2 == 0 ? ESex::Female : ESex::Male, Seed, 1),
			Valley.Terraces, FVec2{Gate.X, Gate.Y - 2.0});
		OutScratches = 0;
		const std::int64_t Allowed = static_cast<std::int64_t>(MinutesAllowed * 60.0 * StepsPerSecond);
		std::int64_t NextTouch = 0;
		World.MoveHand(Valley.Terraces, FVec2{Gate.X + 0.5, Gate.Y - 0.5});
		World.PointAtObject(Hall.GateId);
		for (std::int64_t Step = 0; Step < Allowed; ++Step)
		{
			World.Step();
			if (!World.GetLink(Hall.Link).bShut)
			{
				return static_cast<double>(Step + 1) / (60.0 * StepsPerSecond);
			}
			if (bTeach && Step >= NextTouch && Caretaker::SeesItDoing(World, Id, EAction::Push, EObjectKind::Door) && World.Scratch(Id))
			{
				++OutScratches;
				NextTouch = Step + 2 * StepsPerSecond;
			}
		}
		return -1.0;
	}

	// ---- A gate ---------------------------------------------------------------
	//
	// Scope doc, Step 10: some of the deeper tools sit behind a door only a
	// creature can work, so reaching them takes teaching. So teaching has to
	// be able to do it, and be what does it.

	void CheckGate(const FOptions& Options, std::vector<FCheckResult>& Results)
	{
		FCheckResult Check;
		Check.Name = "A gate";
		Check.PassesWhen = "A caretaker can teach an ordinary creature to open a gate, and a creature nobody teaches seldom does.";
		const int Pupils = Options.bFull ? 40 : 12;
		const double MinutesAllowed = 120.0;
		int Opened[2] = {0, 0};
		double Minutes[2] = {0.0, 0.0};
		double Longest = 0.0;
		int Scratches = 0;
		for (int Pupil = 0; Pupil < Pupils; ++Pupil)
		{
			for (int Taught = 0; Taught < 2; ++Taught)
			{
				int Given = 0;
				const double Took = MinutesToOpenAGate(Options.Seed * 1000 + static_cast<std::uint64_t>(Pupil), Pupil, Taught == 1, MinutesAllowed, Given);
				if (Took >= 0.0)
				{
					++Opened[Taught];
					Minutes[Taught] += Took;
					Longest = Taught == 1 && Took > Longest ? Took : Longest;
				}
				Scratches += Given;
			}
		}
		// Nearly every pupil learns it, and teaching is what does it.
		Check.bPass = 10 * Opened[1] >= 9 * Pupils && 2 * Opened[0] <= Opened[1];
		Check.Lines.push_back(Text("%s: with the hand at the gate, pointing, and a scratch for each push, %d of %d opened it within two hours, after %.1f minutes on average and %.1f at most, with %.1f scratches each",
			Check.bPass ? "ok " : "NOT", Opened[1], Pupils, Opened[1] > 0 ? Minutes[1] / Opened[1] : 0.0, Longest, static_cast<double>(Scratches) / Pupils));
		Check.Lines.push_back(Text("     with the hand there and pointing, but no scratch, %d of %d did, after %.1f minutes on average", Opened[0], Pupils,
			Opened[0] > 0 ? Minutes[0] / Opened[0] : 0.0));
		Results.push_back(Check);
	}

	// ---- A new game -----------------------------------------------------------
	//
	// Scope doc, Step 6: a new world starts with the player choosing starter
	// genomes for the first eggs. A player who only watches must still get a
	// valley that lives. This runs through the play session, as the game does.

	void CheckNewGame(const FOptions& Options, std::vector<FCheckResult>& Results)
	{
		FCheckResult Check;
		Check.Name = "A new game";
		Check.PassesWhen = "Six starter eggs with nobody helping all hatch, grow up and have young of their own.";
		constexpr int Eggs = 6;
		constexpr int Starters[Eggs] = {0, 1, 2, 3, 4, 0};
		constexpr double YoungAtHours = 70.0;   // Dying before this is dying early. Old age comes at about eighty.
		const int Games = Options.bFull ? 4 : 1;
		const int HoursToRun = Options.bFull ? 100 : 40;   // A lifetime and a quarter, or half of one.
		int Passed = 0;
		int AllLostEarly = 0;
		for (int Game = 0; Game < Games; ++Game)
		{
			FWorld World(Options.Seed + 900 + static_cast<std::uint64_t>(Game), CheckRules());
			const SimWorldKit::FTestValley Valley = SimWorldKit::BuildTestValley(World);
			SimWorldKit::PlantMore(World, Valley, 9);
			SimPlay::LayFirstEggs(World, Valley.Cradle, World.GetArea(Valley.Cradle).Setup.Centre, Starters, Eggs);
			FPlaySession Session(World);
			FRunWriter Writer(Options, Text("new-game-%d", Game + 1));
			double FirstEggHours = -1.0;
			while (World.GetStepCount() < HoursToRun * StepsPerHour && World.GetLivingCreatureCount() + World.GetEggCount() > 0)
			{
				Session.Advance(1.0 / StepsPerSecond);
				Writer.Tick(World);
				if (FirstEggHours < 0.0 && World.GetRecordCount() >= Eggs && World.GetEggCount() > 0)
				{
					FirstEggHours = Hours(World);
				}
			}
			Writer.Finish(World);

			int LostEarly = 0;
			int Grandchildren = 0;
			for (int At = 0; At < World.GetRecordCount(); ++At)
			{
				const FLifeRecord& Record = World.GetRecordAt(At);
				LostEarly += At < Eggs && Record.bDead && Record.AgeHours < YoungAtHours ? 1 : 0;
				Grandchildren += Record.MotherId >= Eggs || Record.FatherId >= Eggs ? 1 : 0;
			}
			const int Born = World.GetRecordCount() - Eggs;
			const int Living = World.GetLivingCreatureCount();
			const bool bOk = Born >= 1 && Living >= 4 && (!Options.bFull || Grandchildren >= 1);
			Passed += bOk ? 1 : 0;
			AllLostEarly += LostEarly;
			Check.Lines.push_back(Text("game %d %s: the first egg of their own came after %.1f hours. After %d hours %d are living. %d have hatched, %d of them grandchildren. %d of the first six died before the age of 70 hours",
				Game + 1, bOk ? "ok " : "NOT", FirstEggHours, static_cast<int>(Hours(World) + 0.5), Living, std::max(0, Born), Grandchildren, LostEarly));
		}
		Check.bPass = Passed == Games && AllLostEarly <= Games / 4;
		Results.push_back(Check);
	}

	void CheckPopulation(const FOptions& Options, std::vector<FCheckResult>& Results)
	{
		FCheckResult Check;
		Check.Name = "Population";
		Check.PassesWhen = "A world left alone for several lifetimes neither dies out nor grows without end, and few in it die of hunger.";
		// The plain test valley feeds about ten, and so small a world can lose
		// a generation, or one sex, by chance alone. So this check makes the
		// valley richer. The full run adds eighteen plants, which feed about
		// thirty, the number the design aims to run, and starts with eight
		// founders. The short run adds nine and starts with six, to be quick.
		const int Seeds = 2;
		const int HoursToRun = Options.bFull ? 240 : 120;   // Three lifetimes, or one and a half.
		const int MorePlants = Options.bFull ? 18 : 9;
		const int Founders = Options.bFull ? 8 : 6;
		int Passed = 0;
		int AllStarved = 0;
		int AllStarvedYoung = 0;
		int AllDeaths = 0;
		for (int Index = 0; Index < Seeds; ++Index)
		{
			FWorld World(Options.Seed + 800 + static_cast<std::uint64_t>(Index), CheckRules());
			const SimWorldKit::FTestValley Valley = SimWorldKit::BuildTestValley(World);
			SimWorldKit::PlantMore(World, Valley, MorePlants);
			for (int Founder = 0; Founder < Founders; ++Founder)
			{
				World.AddCreature(SimGenome::MakeStarter((Index + Founder) % 5), Founder % 2 == 0 ? ESex::Female : ESex::Male,
					Valley.Cradle, FVec2{-3.0 + 1.0 * Founder, Founder % 2 == 0 ? -1.0 : 1.0});
			}
			FRunWriter Writer(Options, Text("population-%d", Index + 1));
			std::int64_t LowSteps = 0;
			std::int64_t CreatureSteps = 0;
			while (World.GetStepCount() < HoursToRun * StepsPerHour && World.GetLivingCreatureCount() + World.GetEggCount() > 0)
			{
				World.Step();
				Writer.Tick(World);
				if (World.GetStepCount() % (10 * StepsPerSecond) == 0)
				{
					for (int At = 0; At < World.GetCreatureCount(); ++At)
					{
						const FWorldCreature& Body = World.GetCreatureAt(At);
						if (!Body.Creature.IsDead())
						{
							LowSteps += Body.Creature.GetChemistry().Get(EChemical::Energy) < 0.2 ? 1 : 0;
							++CreatureSteps;
						}
					}
				}
			}
			Writer.Finish(World);

			// From the world graphs: the peak, and the last quarter against the quarter before it.
			int Peak = 0;
			double LastQuarter = 0.0;
			double QuarterBefore = 0.0;
			int Starved = 0;
			int DiedOld = 0;
			int Hurt = 0;
			int Hatched = 0;
			const int Quarter = HoursToRun / 4;
			for (int Hour = 0; Hour < World.GetHourSampleCount(); ++Hour)
			{
				const FWorldHourSample& Sample = World.GetHourSampleAt(Hour);
				Peak = std::max(Peak, Sample.Living);
				Starved += Sample.Starved;
				DiedOld += Sample.DiedOld;
				Hurt += Sample.Hurt;
				Hatched += Sample.Hatched;
				if (Hour >= HoursToRun - Quarter)
				{
					LastQuarter += static_cast<double>(Sample.Living) / Quarter;
				}
				else if (Hour >= HoursToRun - 2 * Quarter)
				{
					QuarterBefore += static_cast<double>(Sample.Living) / Quarter;
				}
			}
			// Of those that died of hunger: how many were not yet in their last ten hours.
			int StarvedYoung = 0;
			for (int At = 0; At < World.GetRecordCount(); ++At)
			{
				const FLifeRecord& Record = World.GetRecordAt(At);
				StarvedYoung += (Record.bDead && Record.Cause == ECauseOfDeath::Starved && Record.AgeHours < 70.0) ? 1 : 0;
			}
			const int Living = World.GetLivingCreatureCount();
			const int Deaths = Starved + DiedOld + Hurt;
			const double LowShare = CreatureSteps > 0 ? 100.0 * static_cast<double>(LowSteps) / static_cast<double>(CreatureSteps) : 0.0;
			AllStarved += Starved;
			AllStarvedYoung += StarvedYoung;
			AllDeaths += Deaths;
			const bool bOk = Living >= 4 && Peak <= 60 && LastQuarter <= 1.5 * QuarterBefore + 3.0;
			Passed += bOk ? 1 : 0;
			Check.Lines.push_back(Text("valley %d %s: after %d hours %d are living. The most at once was %d. The mean was %.1f in the last %d hours and %.1f in the %d before. %d hatched. Deaths: %d of old age, %d of hunger (%d of them before the age of 70 hours), %d of hurt. Creatures were low on energy (under 0.2) %.1f%% of the time",
				Index + 1, bOk ? "ok " : "NOT", static_cast<int>(Hours(World) + 0.5), Living, Peak, LastQuarter, Quarter, QuarterBefore, Quarter,
				Hatched, DiedOld, Starved, StarvedYoung, Hurt, LowShare));
		}
		// Few die of hunger: a quarter of all deaths at most, and hardly any
		// before their last ten hours. The valleys count together, because the
		// short run has only twenty deaths or so, and the share that starve
		// varies widely from valley to valley. In so few, a true quarter can
		// come out as more by chance, so this fails only past two standard
		// errors above it: 9 of 22, or 30 of 90.
		const double Quarter = 0.25 * AllDeaths;
		const double ByChance = 2.0 * std::sqrt(0.25 * 0.75 * AllDeaths);
		const bool bFewStarve = AllStarved <= Quarter + ByChance && AllStarvedYoung <= 1 + AllDeaths / 20;
		Check.Lines.push_back(Text("%s: over both valleys %d of %d deaths were of hunger (%d of them before the age of 70 hours). More than %d would be too many to be a quarter with bad luck.",
			bFewStarve ? "ok " : "NOT", AllStarved, AllDeaths, AllStarvedYoung, static_cast<int>(Quarter + ByChance)));
		Check.bPass = Passed == Seeds && bFewStarve;
		Check.Lines.push_back(Text("The valley here has %d more plants than the plain test valley and feeds about %d. %d founders.", MorePlants, 10 + MorePlants + MorePlants / 9, Founders));
		Results.push_back(Check);
	}

	// ---- Variety ---------------------------------------------------------------

	void CheckVariety(const FOptions& Options, std::vector<FCheckResult>& Results)
	{
		FCheckResult Check;
		Check.Name = "Variety";
		Check.PassesWhen = "Children differ a little from their parents, and after many generations every hatchling is still healthy.";
		const int Generations = Options.bFull ? 40 : 20;
		const int PoolSize = 20;
		const int Hatchlings = Options.bFull ? 20 : 8;

		FSimRandom Random(Options.Seed + 900, 77);
		std::vector<FGenome> Pool;
		for (int Index = 0; Index < PoolSize; ++Index)
		{
			Pool.push_back(SimGenome::MakeStarter(Index % SimGenome::StarterCount()));
		}

		// Children against their parents, over every generation.
		std::int64_t Numbers = 0;
		std::int64_t NotMothers = 0;
		std::int64_t NotFathers = 0;
		std::int64_t Mutated = 0;
		double StepSum = 0.0;
		double StepMax = 0.0;
		int SameAsAParent = 0;
		int Children = 0;
		int Repairs = 0;
		for (int Generation = 0; Generation < Generations; ++Generation)
		{
			std::vector<FGenome> Next;
			for (int Index = 0; Index < PoolSize; ++Index)
			{
				const FGenome& Mother = Pool[Idx(Random.NextInt(PoolSize))];
				const FGenome& Father = Pool[Idx(Random.NextInt(PoolSize))];
				FGenome Child = SimGenome::MakeChild(Mother, Father, Random);
				++Children;
				SameAsAParent += (SimGenome::AreSame(Child, Mother) || SimGenome::AreSame(Child, Father)) ? 1 : 0;
				for (int Gene = 0; Gene < Child.Count && Gene < Mother.Count && Gene < Father.Count; ++Gene)
				{
					const FGene& Mine = Child.Genes[Idx(Gene)];
					if (Mine.Type != EGeneType::Number)
					{
						continue;
					}
					const double FromMother = std::fabs(Mine.Value - Mother.Genes[Idx(Gene)].Value);
					const double FromFather = std::fabs(Mine.Value - Father.Genes[Idx(Gene)].Value);
					++Numbers;
					NotMothers += FromMother > 0.0 ? 1 : 0;
					NotFathers += FromFather > 0.0 ? 1 : 0;
					if (FromMother > 0.0 && FromFather > 0.0)
					{
						const FNumberGeneInfo& Info = SimGenome::InfoOf(static_cast<ENumberGene>(Mine.Id));
						const double Range = Info.Max - Info.Min;
						const double Step = Range > 0.0 ? std::min(FromMother, FromFather) / Range : 0.0;
						++Mutated;
						StepSum += Step;
						StepMax = std::max(StepMax, Step);
					}
				}
				FGenome Checked = Child;
				Repairs += SimGenome::Repair(Checked);
				Next.push_back(Child);
			}
			Pool = Next;
		}
		const double PerChild = Children > 0 ? static_cast<double>(Numbers) / Children : 0.0;
		const double MutatedShare = Numbers > 0 ? static_cast<double>(Mutated) / static_cast<double>(Numbers) : 0.0;
		const double MeanStep = Mutated > 0 ? StepSum / static_cast<double>(Mutated) : 0.0;
		const bool bLittle = MutatedShare > 0.0 && MutatedShare <= 0.15 && StepMax <= 0.1 && Repairs == 0;
		Check.Lines.push_back(Text("%s: over %d generations of %d, a child has %.0f number genes. %.1f%% of them are new, moved by %.1f%% of the allowed range on average and %.1f%% at most. %d of %d children are the same as a parent. %d genes needed repair",
			bLittle ? "ok " : "NOT", Generations, PoolSize, PerChild, 100.0 * MutatedShare, 100.0 * MeanStep, 100.0 * StepMax, SameAsAParent, Children,
			Repairs));
		Check.Lines.push_back(Text("     a child's number genes differ from its mother's in %.0f%% of places and from its father's in %.0f%%",
			Numbers > 0 ? 100.0 * static_cast<double>(NotMothers) / static_cast<double>(Numbers) : 0.0,
			Numbers > 0 ? 100.0 * static_cast<double>(NotFathers) / static_cast<double>(Numbers) : 0.0));

		// The last generation's hatchlings, each alone in the valley for six hours.
		int Healthy = 0;
		double LowestHealth = 1.0;
		int FewestBites = 1000000;
		for (int Index = 0; Index < Hatchlings; ++Index)
		{
			FWorld World(Options.Seed + 950 + static_cast<std::uint64_t>(Index), CheckRules());
			const SimWorldKit::FTestValley Valley = SimWorldKit::BuildTestValley(World);
			const int Id = World.AddCreature(Pool[Idx(Index)], Index % 2 == 0 ? ESex::Female : ESex::Male, Valley.Cradle, FVec2{0.0, 0.0});
			Run(World, 6.0 * 3600.0);
			const FWorldCreature* Body = World.FindCreature(Id);
			const bool bAlive = Body != nullptr && !Body->Creature.IsDead();
			const double Health = bAlive ? Body->Creature.GetChemistry().Get(EChemical::Health) : 0.0;
			const int Bites = bAlive ? Body->BitesEaten : 0;
			LowestHealth = std::min(LowestHealth, Health);
			FewestBites = std::min(FewestBites, Bites);
			Healthy += (bAlive && Health >= 0.9 && Bites > 0) ? 1 : 0;
		}
		const bool bHealthy = Healthy == Hatchlings;
		Check.Lines.push_back(Text("%s: of %d hatchlings from generation %d, each alone in the valley for six hours, %d are alive, fed and in good health. Lowest health %.2f, fewest bites %d",
			bHealthy ? "ok " : "NOT", Hatchlings, Generations, Healthy, LowestHealth, FewestBites));
		Check.bPass = bLittle && bHealthy;
		Results.push_back(Check);
	}

	// ---- Individuals ---------------------------------------------------------------

	struct FRaised
	{
		std::array<double, SimTypes::ActionCount> Actions{};
		double PullsToy = 0.0;
		double PushesToy = 0.0;
		bool bKnowsWord = false;
		int Scratches = 0;
		int Slaps = 0;
		bool bAlive = false;
	};

	// Raises one hatchling for six hours, alone or with the test caretaker, then watches it for two.
	FRaised Raise(std::uint64_t Seed, int Starter, bool bWithCaretaker)
	{
		FWorld World(Seed, CheckRules());
		const FLessonValley Made = BuildLessonValley(World, Starter);
		const int Toy = FindObjectOfKind(World, EObjectKind::Toy, Made.Valley.Cradle);

		int Rewards = 0;
		int Slaps = 0;
		int Lessons = 0;
		const std::int64_t RaiseSteps = 6 * StepsPerHour;
		while (World.GetStepCount() < RaiseSteps)
		{
			World.Step();
			if (!bWithCaretaker)
			{
				continue;
			}
			// The caretaker likes the toy pulled and not pushed, and teaches one word.
			if (Rewards < 12 && Caretaker::SeesItDoing(World, Made.Id, EAction::Pull, EObjectKind::Toy) && Caretaker::Touch(World, Made.Id, false))
			{
				++Rewards;
			}
			else if (Slaps < 8 && Caretaker::SeesItDoing(World, Made.Id, EAction::Push, EObjectKind::Toy) && Caretaker::Touch(World, Made.Id, true))
			{
				++Slaps;
			}
			if (Lessons < 12 && World.GetStepCount() % (20 * 60 * StepsPerSecond) == 0)
			{
				const FWorldObject* Thing = World.FindObject(Toy);
				if (Thing != nullptr && Caretaker::WordLesson(World, Made.Id, Toy, "ball"))
				{
					++Lessons;
				}
			}
		}
		World.HideHand();

		FRaised Out;
		Out.Scratches = Rewards;
		Out.Slaps = Slaps;
		Out.bKnowsWord = KnowsWord(World, Made.Id, "ball", EObjectKind::Toy);
		std::int64_t Decisions = 0;
		std::int64_t Pulls = 0;
		std::int64_t Pushes = 0;
		Run(World, 2.0 * 3600.0, [&]()
		{
			const FWorldCreature* Body = World.FindCreature(Made.Id);
			if (Body != nullptr && !Body->Creature.IsDead() && Body->Creature.DecidedThisStep())
			{
				++Decisions;
				Out.Actions[Idx(static_cast<int>(Body->Creature.GetAction()))] += 1.0;
				Pulls += Chose(*Body, EAction::Pull, EObjectKind::Toy) ? 1 : 0;
				Pushes += Chose(*Body, EAction::Push, EObjectKind::Toy) ? 1 : 0;
			}
		});
		if (Decisions > 0)
		{
			for (double& Share : Out.Actions)
			{
				Share /= static_cast<double>(Decisions);
			}
			Out.PullsToy = static_cast<double>(Pulls) / static_cast<double>(Decisions);
			Out.PushesToy = static_cast<double>(Pushes) / static_cast<double>(Decisions);
		}
		const FWorldCreature* Body = World.FindCreature(Made.Id);
		Out.bAlive = Body != nullptr && !Body->Creature.IsDead();
		return Out;
	}

	double HowDifferent(const FRaised& A, const FRaised& B)
	{
		double Sum = 0.0;
		for (int Action = 0; Action < SimTypes::ActionCount; ++Action)
		{
			Sum += std::fabs(A.Actions[Idx(Action)] - B.Actions[Idx(Action)]);
		}
		return 0.5 * Sum;   // 0 when they act the same, 1 when they never do the same thing.
	}

	void CheckIndividuals(const FOptions& Options, std::vector<FCheckResult>& Results)
	{
		FCheckResult Check;
		Check.Name = "Individuals";
		Check.PassesWhen = "Two creatures with the same genome, raised differently, behave differently.";
		constexpr int Seeds = 4;
		int Passed = 0;
		for (int Index = 0; Index < Seeds; ++Index)
		{
			const std::uint64_t Seed = Options.Seed + 1000 + static_cast<std::uint64_t>(Index);
			const int Starter = (Index + 2) % 5;
			const FRaised Alone = Raise(Seed, Starter, false);
			const FRaised Taught = Raise(Seed, Starter, true);
			const FRaised OtherLuck = Raise(Seed + 5000, Starter, false);   // Raised the same way as the first, with different chance.
			const double Apart = HowDifferent(Alone, Taught);
			const double Luck = HowDifferent(Alone, OtherLuck);
			const bool bToyDiffers = Taught.PullsToy >= 2.0 * Alone.PullsToy + 0.002 || Taught.PushesToy <= 0.5 * Alone.PushesToy;
			const bool bOk = Alone.bAlive && Taught.bAlive && Taught.bKnowsWord && !Alone.bKnowsWord && bToyDiffers && Apart >= 0.02;
			Passed += bOk ? 1 : 0;
			Check.Lines.push_back(Text("twins %d %s: one raised alone, one by the caretaker (%d scratches for pulling the toy, %d slaps for pushing it, one word). Afterwards the taught one pulls the toy in %.2f%% of decisions and pushes it in %.2f%%, the other %.2f%% and %.2f%%. The taught one knows the word: %s. Their choice of actions differs by %.1f%%, and by %.1f%% between two raised alone with different luck",
				Index + 1, bOk ? "ok " : "NOT", Taught.Scratches, Taught.Slaps, 100.0 * Taught.PullsToy, 100.0 * Taught.PushesToy,
				100.0 * Alone.PullsToy, 100.0 * Alone.PushesToy, Taught.bKnowsWord ? "yes" : "no", 100.0 * Apart, 100.0 * Luck));
		}
		// The full run allows one miss in its four pairs. About one pair in ten
		// ends up alike whatever the rules: the lesson fades unused, or the
		// one raised alone happens to take up the same habit by itself.
		Check.bPass = Passed >= Seeds - 1;
		Results.push_back(Check);
	}

	// ---- Speed ---------------------------------------------------------------

	void CheckSpeed(const FOptions& Options, std::vector<FCheckResult>& Results)
	{
		FCheckResult Check;
		Check.Name = "Speed";
		Check.PassesWhen = "The world runs smoothly at the target number of creatures.";
		const int Target = 30;
		FWorld World(Options.Seed + 1100, CheckRules());
		const SimWorldKit::FTestValley Valley = SimWorldKit::BuildTestValley(World);
		for (int Index = 0; Index < Target; ++Index)
		{
			const double Age = 0.05 + 0.02 * Index;
			const bool bInCradle = Index % 3 == 0;
			World.AddCreature(MakeAdult(Index % 5, Index % 2 == 0 ? ESex::Female : ESex::Male, Options.Seed, static_cast<std::uint64_t>(100 + Index), Age),
				bInCradle ? Valley.Cradle : Valley.Terraces,
				bInCradle ? FVec2{-4.0 + 0.8 * (Index / 3), 1.0} : FVec2{8.0 + 0.5 * Index, -2.0 + 0.2 * Index});
		}
		Run(World, 60.0);
		const double SecondsOfPlay = Options.bFull ? 1800.0 : 600.0;
		const auto Start = std::chrono::steady_clock::now();
		Run(World, SecondsOfPlay);
		const double Took = std::chrono::duration<double>(std::chrono::steady_clock::now() - Start).count();
		const double TimesFaster = Took > 0.0 ? SecondsOfPlay / Took : 0.0;
		const double MsPerStep = 1000.0 * Took / (SecondsOfPlay * StepsPerSecond);
		// Smooth means the simulation leaves nearly all of each frame to the
		// game: under a twentieth of one processor core at play speed.
		Check.bPass = World.GetLivingCreatureCount() == Target && TimesFaster >= 20.0;
		Check.Lines.push_back(Text("(timing, differs from run to run) %d creatures: %.0f seconds of play took %.2f seconds, %.0f times faster than play. One step of the world takes %.3f milliseconds, and the game takes 20 steps a second",
			World.GetLivingCreatureCount(), SecondsOfPlay, Took, TimesFaster, MsPerStep));
		Results.push_back(Check);
	}

	bool Wanted(const FOptions& Options, const char* Name)
	{
		return Options.Only.empty() || Options.Only == Name;
	}
}

int main(int ArgCount, char** Args)
{
	FOptions Options;
	FWatchOptions Watch;
	for (int Index = 1; Index < ArgCount; ++Index)
	{
		const std::string Arg = Args[Index];
		if (Arg == "--full")
		{
			Options.bFull = true;
		}
		else if (Arg == "--no-files")
		{
			Options.bFiles = false;
		}
		else if (Arg == "--out" && Index + 1 < ArgCount)
		{
			Options.OutDir = Args[++Index];
		}
		else if (Arg == "--only" && Index + 1 < ArgCount)
		{
			Options.Only = Args[++Index];
		}
		else if (Arg == "--seed" && Index + 1 < ArgCount)
		{
			Options.Seed = std::strtoull(Args[++Index], nullptr, 10);
		}
		else if (Arg == "--watch" && Index + 1 < ArgCount)
		{
			Watch.Hours = std::strtod(Args[++Index], nullptr);
		}
		else if (Arg == "--world" && Index + 1 < ArgCount)
		{
			Watch.WorldFile = Args[++Index];
		}
		else if (Arg == "--save" && Index + 1 < ArgCount)
		{
			Watch.SaveFile = Args[++Index];
		}
		else if (Arg == "--creature" && Index + 1 < ArgCount)
		{
			Watch.CreatureId = static_cast<int>(std::strtol(Args[++Index], nullptr, 10));
		}
		else
		{
			std::printf("Usage: SimCheck [--full] [--out FOLDER] [--only NAME] [--seed N] [--no-files]\n"
				"       SimCheck --watch HOURS [--world FILE] [--creature ID] [--save FILE] [--out FOLDER] [--seed N]\n");
			return 2;
		}
	}
	if (Watch.Hours > 0.0)
	{
		Watch.OutDir = Options.OutDir;
		Watch.Seed = Options.Seed;
		return WatchWorld(Watch);
	}

	std::printf("SimCheck: %s run, seed %llu\n\n", Options.bFull ? "full" : "short", static_cast<unsigned long long>(Options.Seed));
	std::fflush(stdout);

	struct FEntry
	{
		const char* Name;
		void (*Run)(const FOptions&, std::vector<FCheckResult>&);
	};
	const FEntry Entries[] = {
		{"alone", CheckAlone},
		{"reward", CheckReward},
		{"punishment", CheckPunishment},
		{"word", CheckWord},
		{"request", CheckRequest},
		{"forgetting", CheckForgetting},
		{"sleep", CheckSleep},
		{"breeding", CheckBreeding},
		{"gate", CheckGate},
		{"newgame", CheckNewGame},
		{"population", CheckPopulation},
		{"variety", CheckVariety},
		{"individuals", CheckIndividuals},
		{"speed", CheckSpeed},
	};

	std::vector<FCheckResult> Results;
	for (const FEntry& Entry : Entries)
	{
		if (!Wanted(Options, Entry.Name))
		{
			continue;
		}
		const std::size_t Before = Results.size();
		Entry.Run(Options, Results);
		for (std::size_t Index = Before; Index < Results.size(); ++Index)
		{
			const FCheckResult& Result = Results[Index];
			std::printf("%s  %s\n      %s\n", Result.bPass ? "PASS" : "FAIL", Result.Name.c_str(), Result.PassesWhen.c_str());
			for (const std::string& Line : Result.Lines)
			{
				std::printf("      %s\n", Line.c_str());
			}
			std::printf("\n");
			std::fflush(stdout);
		}
	}

	int Failed = 0;
	for (const FCheckResult& Result : Results)
	{
		Failed += Result.bPass ? 0 : 1;
	}
	std::printf("SimCheck: %d checks run, %d failed\n", static_cast<int>(Results.size()), Failed);
	if (Options.bFiles)
	{
		std::printf("World graphs and event logs are in %s\n", Options.OutDir.c_str());
	}
	std::printf("Result: %s\n", Failed == 0 && !Results.empty() ? "Succeeded" : "Failed");
	return Failed == 0 && !Results.empty() ? 0 : 1;
}
