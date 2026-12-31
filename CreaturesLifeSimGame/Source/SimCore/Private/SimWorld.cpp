#include "SimWorld.h"

#include "SimClock.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace
{
	constexpr double Pi = 3.14159265358979323846;
	constexpr double Dt = FSimClock::StepSeconds;

	// A creature's body is about this wide from the middle. Used for touching a hazard.
	constexpr double BodyRadius = 0.3;
	constexpr double SideTurn = 1.5707963267948966;   // A quarter turn.
	constexpr double PullsUpTo = 0.2;   // Metres between its middle and the edge of a thing it pulls.
	constexpr double StandsApart = 0.2;       // Metres from its middle, at a size of 1. Two keep the sum of theirs.
	constexpr double StepsAsideSpeed = 0.6;   // Metres a second.
	constexpr double ThingShare = 0.8;        // Of a thing's radius. All of it, and fruit in the middle of a plant is out of reach.
	constexpr double BesideThing = 0.15;      // And metres more, at a size of 1.
	constexpr double BeforeFeet = 0.25;       // The same, for a thing that it eats, picks up or puts down.
	constexpr double BeforeOther = 0.44;       // Between the middles of two wembits, when one pushes, pulls or hits the other.
	constexpr double NearerStep = 0.004;      // Metres in a step. With less than that something is in its way.
	constexpr double RoundThingsSpeed = 1.6;
	constexpr double HalfWall = 0.125;        // Metres. The wall stands on the edge of its area.
	constexpr double BesideWall = 0.17;       // And metres more, at a size of 1.
	constexpr double AnotherOne = 0.3;        // Metres from where the one it flees was: then this is another one.
	constexpr double TurnsForNearer = 0.6;    // It turns round for that one when it is this much nearer.
	constexpr double HandRadius = 0.1;

	// How long one stands by another that has just died, and its family.
	constexpr double SeesDeathWithin = 3.5;
	constexpr double StandsByDeadSeconds = 8.0;
	constexpr double WakesSeconds = 2.6;       // Getting up and a stretch, before it walks.
	constexpr double WakesAfraidSeconds = 0.4;
	constexpr double StandsByKinSeconds = 20.0;

	// A parent and its baby.
	constexpr double UpsetFrom = 0.3;            // Of fear or pain.
	constexpr double SoothedAt = 0.08;           // Once they hold each other it takes this little.
	constexpr double PlayNeedsHalfSize = 1.5;   // Metres. On a narrower ramp the one that runs has nowhere to dodge, and turns to and fro.
	constexpr double UpsetAgainAt = 0.14;        // Once it has turned away from its parent.
	constexpr double ComfortWithin = 8.0;        // Metres.
	constexpr double HoldsWithin = 0.45;
	constexpr double ComfortFearPerSecond = 0.06;
	constexpr double ComfortPainPerSecond = 0.03;
	constexpr double WaitsFrom = 2.5;            // Metres that a baby lags behind.
	constexpr double WaitsUntil = 1.4;           // While she waits already.
	constexpr double WaitsUpTo = 9.0;
	constexpr double WaitsUpToStill = 9.5;       // While she waits already.

	// Tag.
	constexpr double PlaySeconds = 20.0;
	constexpr double PlaysOnBelowTired = 0.3;    // Less tired than this, the thought of sleep does not end a game.
	constexpr double PlayInviteSeconds = 1.4;    // They face each other and hop first.
	constexpr double PlayCaughtSeconds = 1.0;    // The head start of the one that got it.
	constexpr double PlayAgainSeconds = 90.0;
	constexpr double PlaysWithin = 3.0;          // Metres.
	constexpr double PlayLosesAt = 8.0;
	constexpr double PlayCatchesAt = 0.7;
	constexpr double PlayChanceYoung = 0.25;     // Each second that it could.
	constexpr double PlayChanceAdult = 0.04;
	constexpr double PlayBoredFrom = 0.15;
	constexpr double PlayBoredFromYoung = 0.05;
	constexpr double PlayAgainSecondsYoung = 45.0;
	constexpr double PlayHearsWithin = 12.0;     // A word from the caretaker ends the game.
	constexpr double PlayBoredomRelief = 0.015;  // Per second.
	constexpr int PlayLooksBackEvery = 50;       // Steps. The one that runs stops to look back, so it does get caught.
	constexpr int PlayLooksBackFor = 10;

	bool IsYoung(const FWorldCreature& One)
	{
		return One.Creature.GetStage() == ELifeStage::Baby || One.Creature.GetStage() == ELifeStage::Child;
	}

	// A baby and its mother, and a parent and its egg.
	constexpr double GoesToDearOne = 0.7;     // Chance, for each place it wanders to.
	constexpr double OldOneKnowsWithin = 35.0; // Metres. It has lived here all its life, and knows where food lies this far off,
	constexpr double OldOneGoesWhen = 0.4;    // when it is this hungry.
	constexpr int CompanyRoundSeconds = 150;  // A child visits an old one once in every round,
	constexpr int CompanySeconds = 40;        // for this long, the way there included.
	constexpr double CompanyWithin = 15.0;    // Metres.
	constexpr double BedWithinByDay = 6.0;    // Metres. A tired one goes this far to a bed,
	constexpr double BedWithinByNight = 14.0; // or this far when it is dark,
	constexpr double SleeperWithin = 10.0;    // or then to another one that sleeps.
	constexpr double BesideSleeper = 0.62;
	constexpr double AtSleepPlace = 0.15;
	constexpr double RestsInBedFrom = 0.3;     // Tiredness. One that is less tired rests where it is.
	constexpr double KeepsToBedSeconds = 20.0; // Since it last wished to rest or sleep,
	constexpr double KeepsToBedHunger = 0.3;   // and no hungrier than this. Else it may be off to look for food.
	constexpr double SleepPlaceOff = 0.30;    // From the middle of a bed. It has room for this many:
	constexpr int SleepPlaces = 3;
	constexpr double DarkBelow = 0.5;         // Daylight.
	constexpr double WatchesFrom = 2.5;       // Metres. Closer than this a Snaggle is no show,
	constexpr double WatchesWithin = 8.0;     // and from further off its game is hard to see.
	constexpr double WaitsForChildWithin = 5.0;

	// Nothing drives it, and it has time for somebody.
	bool IsAtEase(const FWorldCreature& One)
	{
		const FChemistry& Chemistry = One.Creature.GetChemistry();
		return !One.Creature.IsSleeping() && !One.Creature.IsDead() && One.PlaysWithId == SimWorld::NoCreature && Chemistry.GetDrive(EDrive::Hunger) < 0.4
			&& Chemistry.GetDrive(EDrive::Tiredness) < 0.6 && Chemistry.GetDrive(EDrive::Fear) < 0.2 && Chemistry.GetDrive(EDrive::Pain) < 0.4;
	}

	constexpr double SeeksAFriend = 0.5;      // The same for a child, and the nearest other young one that is awake.
	constexpr double StaysInShellSeconds = 6.0;
	constexpr double ExploresWithin = 4.0;    // Metres from its mother.
	constexpr double LagsBehind = 2.5;        // Metres. Further from its mother than this a baby follows.
	constexpr double BesideDearOne = 1.0;     // Metres.
	constexpr int PartnerRoundSeconds = 60;   // With nothing better to do, it keeps to its partner for the first part of every round.
	constexpr int PartnerSeconds = 35;
	constexpr int EmbraceRoundSeconds = 180;
	constexpr int EmbraceSeconds = 10;        // With the way there.
	constexpr double EmbraceWithin = 4.0;     // Metres.
	constexpr double PartnerWithin = 25.0;    // Metres.
	constexpr double LooksForMateSeconds = 7200.0;  // A male that finds nobody for so long
	constexpr double GivesUpMateSeconds = 7200.0;   // has no urge for so long.
	constexpr int DearOneRoundSeconds = 12;   // Beside it, it stands for the first part of every round.
	constexpr int DearOneStaysSeconds = 6;
	constexpr int EggRoundSeconds = 90;       // A parent looks in on its egg once in every round,
	constexpr int EggVisitSeconds = 25;       // for this long, the way there included.
	constexpr double EggVisitWithin = 15.0;   // Metres.

	// A thing that is sensed at all has at least this nearness.
	constexpr double FaintestNearness = 0.02;

	std::size_t Idx(int Index)
	{
		return static_cast<std::size_t>(Index);
	}

	double Clamp(double Value, double Low, double High)
	{
		if (!(Value > Low))
		{
			return Low; // Also catches NaN.
		}
		return Value > High ? High : Value;
	}

	double Distance(FVec2 A, FVec2 B)
	{
		const double Dx = B.X - A.X;
		const double Dy = B.Y - A.Y;
		return std::sqrt(Dx * Dx + Dy * Dy);
	}

	// Brings an angle into the range from -Pi to Pi.
	double WrapAngle(double Angle)
	{
		return std::remainder(Angle, 2.0 * Pi);
	}

	// Sight is a cone in front of the creature.
	struct FCone
	{
		double Facing = 0.0;
		double HalfAngle = 0.0;
		FVec2 Ahead;                 // One metre the way it faces.
		double CosHalfAngle = 1.0;
	};

	FCone MakeCone(double Facing, double HalfAngle)
	{
		FCone Cone;
		Cone.Facing = Facing;
		Cone.HalfAngle = HalfAngle;
		Cone.Ahead = FVec2{std::cos(Facing), std::sin(Facing)};
		Cone.CosHalfAngle = std::cos(HalfAngle < Pi ? HalfAngle : Pi);
		return Cone;
	}

	// Whether something Far metres off lies inside the cone. This is asked for
	// every creature and thing in every step, so the slow part, working out
	// an angle, is left for a thing right on the edge of the cone. How far it
	// lies along the way the creature faces settles every other case.
	bool InCone(const FCone& Cone, FVec2 From, FVec2 To, double Far)
	{
		if (!(Far > 1e-6))
		{
			return true;
		}
		const double Along = (To.X - From.X) * Cone.Ahead.X + (To.Y - From.Y) * Cone.Ahead.Y;
		const double Edge = Far * Cone.CosHalfAngle;
		const double Unsure = Far * 1e-6;
		if (Along < Edge - Unsure)
		{
			return false;
		}
		if (Along > Edge + Unsure)
		{
			return true;
		}
		const double Bearing = std::atan2(To.Y - From.Y, To.X - From.X);
		return !(std::fabs(WrapAngle(Bearing - Cone.Facing)) > Cone.HalfAngle);
	}

	// How fast a creature walks now, in metres a second. A weak one is slower.
	double WalkSpeedOf(const FWorldCreature& Body)
	{
		const FCreatureGenes& Genes = Body.Creature.GetGenes();
		return Genes.Body.WalkSpeed * (1.0 - Genes.Reactions.WeakWalkSlowdown * Body.Creature.GetWeakness());
	}

	// How many simulation steps this much time is.
	int StepsFor(double Seconds)
	{
		const double Steps = Seconds * FSimClock::StepsPerSecond;
		return Steps > 0.0 ? static_cast<int>(std::lround(Steps)) : 0;
	}

	EObjectKind KindOfSmell(int Smell)
	{
		switch (static_cast<ESmell>(Smell))
		{
		case ESmell::Food:
			return EObjectKind::Food;
		case ESmell::Fruit:
			return EObjectKind::Fruit;
		case ESmell::Creature:
			return EObjectKind::Creature;
		case ESmell::Hazard:
			return EObjectKind::Hazard;
		case ESmell::Count:
			break;
		}
		return EObjectKind::Something;
	}

	const FArea BlankArea;
	const FAreaLink BlankLink;
	const FObjectType BlankType;
	const FWorldObject BlankObject;
}

int SimWorld::SmellOfKind(EObjectKind Kind)
{
	switch (Kind)
	{
	case EObjectKind::Food:
		return static_cast<int>(ESmell::Food);
	case EObjectKind::Fruit:
		return static_cast<int>(ESmell::Fruit);
	case EObjectKind::Creature:
		return static_cast<int>(ESmell::Creature);
	case EObjectKind::Hazard:
		return static_cast<int>(ESmell::Hazard);
	default:
		return -1;
	}
}

FWorldCreature::FWorldCreature(int InId, const FCreature& InCreature)
	: Id(InId)
	, Creature(InCreature)
{
	// Nothing has been sensed yet, so everything is new the first time.
	LastSensedStep.fill(-1000000000);
	NewUntilStep.fill(-1);
	HurtUntilStep.fill(-1);
}

FWorld::FWorld(std::uint64_t InSeed, const FWorldRules& InRules)
	: Seed(InSeed)
	, Rules(InRules)
	, Random(InSeed, 0)
{
	StepsUntilSecond = FSimClock::StepsPerSecond;
	UpdateLight();
}

// ---------------------------------------------------------------- building

int FWorld::AddArea(const FAreaSetup& Setup)
{
	if (!(Setup.HalfSize.X > 0.0) || !(Setup.HalfSize.Y > 0.0))
	{
		return SimWorld::NoArea;
	}
	FArea Area;
	Area.Setup = Setup;
	Areas.push_back(Area);
	bRoutesStale = true;
	UpdateLight();
	return GetAreaCount() - 1;
}

int FWorld::LinkAreas(int AreaA, int AreaB, FVec2 Point, double HalfWidth, bool bDoorway)
{
	if (AreaA < 0 || AreaA >= GetAreaCount() || AreaB < 0 || AreaB >= GetAreaCount() || AreaA == AreaB || !(HalfWidth > 0.0))
	{
		return -1;
	}
	FAreaLink Link;
	Link.AreaA = AreaA;
	Link.AreaB = AreaB;
	Link.Point = Point;
	Link.HalfWidth = HalfWidth;
	Link.bDoorway = bDoorway;

	// The opening lies on a border of area A. Find out which way that border runs.
	const FAreaSetup& A = Areas[Idx(AreaA)].Setup;
	const double FromEastWestBorder = std::fabs(std::fabs(Point.X - A.Centre.X) - A.HalfSize.X);
	const double FromNorthSouthBorder = std::fabs(std::fabs(Point.Y - A.Centre.Y) - A.HalfSize.Y);
	Link.bAlongY = FromEastWestBorder <= FromNorthSouthBorder;

	Links.push_back(Link);
	bRoutesStale = true;
	return GetLinkCount() - 1;
}

int FWorld::AddGate(int Type, int Link)
{
	if (Type < 0 || Type >= GetObjectTypeCount() || !Types[Idx(Type)].bGate || Link < 0 || Link >= GetLinkCount())
	{
		return SimWorld::NoObject;
	}
	for (const FWorldObject& Object : Objects)
	{
		if (Object.GateLink == Link)
		{
			return SimWorld::NoObject;
		}
	}
	FAreaLink& Join = Links[Idx(Link)];
	const double Out = 0.3;   // Each face stands this far in from the border.
	int First = SimWorld::NoObject;
	for (const int Area : {Join.AreaA, Join.AreaB})
	{
		const FVec2 Centre = Areas[Idx(Area)].Setup.Centre;
		FVec2 Where = Join.Point;
		if (Join.bAlongY)
		{
			Where.X += Centre.X > Join.Point.X ? Out : -Out;
		}
		else
		{
			Where.Y += Centre.Y > Join.Point.Y ? Out : -Out;
		}
		const int Face = AddObject(Type, Area, Where);
		Objects.back().GateLink = Link;
		First = First == SimWorld::NoObject ? Face : First;
	}
	Join.bShut = true;
	bRoutesStale = true;
	return First;
}

void FWorld::OpenGate(FWorldCreature& Body, const FWorldObject& Gate)
{
	FAreaLink& Join = Links[Idx(Gate.GateLink)];
	Join.bShut = false;
	Areas[Idx(Join.AreaA)].bUnsealed = true;
	Areas[Idx(Join.AreaB)].bUnsealed = true;
	RebuildRoutes();
	Note(EWorldEvent::GateOpened, false, Body.Id, SimWorld::NoCreature, Gate.Id, Gate.Area, Gate.Position,
		static_cast<double>(Gate.GateLink));
}

bool FWorld::IsSealed(int Area) const
{
	const FArea& Here = GetArea(Area);
	return Here.Setup.bSealed && !Here.bUnsealed;
}

int FWorld::AddObjectType(const FObjectType& Type)
{
	Types.push_back(Type);
	return GetObjectTypeCount() - 1;
}

int FWorld::AddObject(int Type, int Area, FVec2 Position)
{
	if (Type < 0 || Type >= GetObjectTypeCount() || Area < 0 || Area >= GetAreaCount())
	{
		return SimWorld::NoObject;
	}
	FWorldObject Object;
	Object.Id = NextObjectId++;
	Object.Type = Type;
	Object.Area = Area;
	Object.Position = ClampToArea(Area, Position);
	Object.BitesLeft = Types[Idx(Type)].Bites;
	Objects.push_back(Object);
	return Object.Id;
}

void FWorld::SpawnLater(int Type, int Area, FVec2 Position, int ParentId)
{
	if (Type < 0 || Type >= GetObjectTypeCount() || Area < 0 || Area >= GetAreaCount())
	{
		return;
	}
	FWorldObject Object;
	Object.Id = NextObjectId++;
	Object.Type = Type;
	Object.Area = Area;
	Object.Position = ClampToArea(Area, Position);
	Object.BitesLeft = Types[Idx(Type)].Bites;
	Object.ParentId = ParentId;
	NewObjects.push_back(Object);
}

int FWorld::AddCreature(const FGenome& Genome, ESex Sex, int Area, FVec2 Position)
{
	// Each creature gets its own stream of chance. Stream 0 is the world's.
	const FCreature Creature(Genome, Sex, Seed, static_cast<std::uint64_t>(NextCreatureId) + 1);
	return AddCreature(Creature, Area, Position);
}

int FWorld::AddCreature(const FCreature& Creature, int Area, FVec2 Position)
{
	if (Area < 0 || Area >= GetAreaCount())
	{
		return SimWorld::NoCreature;
	}
	FWorldCreature Body(NextCreatureId++, Creature);
	Body.Area = Area;
	Body.Position = ClampToArea(Area, Position);
	Body.Facing = WrapAngle(Random.NextUnit() * 2.0 * Pi);
	Creatures.push_back(Body);

	FLifeRecord Record;
	Record.Id = Body.Id;
	Record.Sex = Creature.GetSex();
	Record.HatchedAtSeconds = GetSeconds();
	Records.push_back(Record);
	return Body.Id;
}

int FWorld::EggType()
{
	if (EggTypeIndex == SimWorld::NoType)
	{
		for (int Type = 0; Type < GetObjectTypeCount(); ++Type)
		{
			if (Types[Idx(Type)].Kind == EObjectKind::Egg)
			{
				EggTypeIndex = Type;
				break;
			}
		}
	}
	if (EggTypeIndex == SimWorld::NoType)
	{
		// The world was given no egg type, so it makes a plain one.
		FObjectType Egg;
		Egg.Kind = EObjectKind::Egg;
		Egg.Radius = 0.15;
		Egg.bLoose = true;
		EggTypeIndex = AddObjectType(Egg);
	}
	return EggTypeIndex;
}

int FWorld::AddEgg(const FGenome& Genome, ESex Sex, int Area, FVec2 Position, double SecondsToHatch, int MotherId, int FatherId)
{
	const int ObjectId = AddObject(EggType(), Area, Position);
	if (ObjectId == SimWorld::NoObject)
	{
		return SimWorld::NoObject;
	}
	FWorldEgg Egg;
	Egg.ObjectId = ObjectId;
	Egg.Genome = Genome;
	Egg.Sex = Sex;
	Egg.MotherId = MotherId;
	Egg.FatherId = FatherId;
	Egg.SecondsLeft = SecondsToHatch >= 0.0
		? SecondsToHatch
		: SimGenome::Express(Genome, Sex, ELifeStage::Baby).Breeding.EggHatchSeconds;
	Eggs.push_back(Egg);
	return ObjectId;
}

// ---------------------------------------------------------------- reading

std::uint64_t FWorld::GetSeed() const
{
	return Seed;
}

std::int64_t FWorld::GetStepCount() const
{
	return StepCount;
}

double FWorld::GetSeconds() const
{
	return static_cast<double>(StepCount) * Dt;
}

double FWorld::GetDaylight() const
{
	return Daylight;
}

const FWorldRules& FWorld::GetRules() const
{
	return Rules;
}

int FWorld::GetAreaCount() const
{
	return static_cast<int>(Areas.size());
}

const FArea& FWorld::GetArea(int Area) const
{
	return (Area >= 0 && Area < GetAreaCount()) ? Areas[Idx(Area)] : BlankArea;
}

int FWorld::GetLinkCount() const
{
	return static_cast<int>(Links.size());
}

const FAreaLink& FWorld::GetLink(int Link) const
{
	return (Link >= 0 && Link < GetLinkCount()) ? Links[Idx(Link)] : BlankLink;
}

int FWorld::GetObjectTypeCount() const
{
	return static_cast<int>(Types.size());
}

const FObjectType& FWorld::GetObjectType(int Type) const
{
	return (Type >= 0 && Type < GetObjectTypeCount()) ? Types[Idx(Type)] : BlankType;
}

int FWorld::GetObjectCount() const
{
	return static_cast<int>(Objects.size());
}

const FWorldObject& FWorld::GetObjectAt(int Index) const
{
	return (Index >= 0 && Index < GetObjectCount()) ? Objects[Idx(Index)] : BlankObject;
}

const FWorldObject* FWorld::FindObject(int Id) const
{
	for (const FWorldObject& Object : Objects)
	{
		if (Object.Id == Id && !Object.bRemoved)
		{
			return &Object;
		}
	}
	return nullptr;
}

FWorldObject* FWorld::FindObjectMutable(int Id)
{
	for (FWorldObject& Object : Objects)
	{
		if (Object.Id == Id && !Object.bRemoved)
		{
			return &Object;
		}
	}
	return nullptr;
}

int FWorld::CountObjectsOfKind(EObjectKind Kind) const
{
	int Count = 0;
	for (const FWorldObject& Object : Objects)
	{
		if (!Object.bRemoved && Types[Idx(Object.Type)].Kind == Kind)
		{
			++Count;
		}
	}
	return Count;
}

int FWorld::GetCreatureCount() const
{
	return static_cast<int>(Creatures.size());
}

int FWorld::GetLivingCreatureCount() const
{
	int Count = 0;
	for (const FWorldCreature& Body : Creatures)
	{
		if (!Body.Creature.IsDead())
		{
			++Count;
		}
	}
	return Count;
}

const FWorldCreature& FWorld::GetCreatureAt(int Index) const
{
	static const FWorldCreature Blank(SimWorld::NoCreature, FCreature(FCreatureGenes(), 0, 0));
	return (Index >= 0 && Index < GetCreatureCount()) ? Creatures[Idx(Index)] : Blank;
}

FWorldCreature* FWorld::FindCreature(int Id)
{
	for (FWorldCreature& Body : Creatures)
	{
		if (Body.Id == Id)
		{
			return &Body;
		}
	}
	return nullptr;
}

const FWorldCreature* FWorld::FindCreature(int Id) const
{
	for (const FWorldCreature& Body : Creatures)
	{
		if (Body.Id == Id)
		{
			return &Body;
		}
	}
	return nullptr;
}

// ---------------------------------------------------------------- geometry

FVec2 FWorld::ClampToArea(int Area, FVec2 Position) const
{
	const FAreaSetup& Setup = GetArea(Area).Setup;
	FVec2 Result;
	Result.X = Clamp(Position.X, Setup.Centre.X - Setup.HalfSize.X, Setup.Centre.X + Setup.HalfSize.X);
	Result.Y = Clamp(Position.Y, Setup.Centre.Y - Setup.HalfSize.Y, Setup.Centre.Y + Setup.HalfSize.Y);
	return Result;
}

double FWorld::GetFloorHeight(int Area, FVec2 Position) const
{
	if (Area < 0 || Area >= GetAreaCount())
	{
		return 0.0;
	}
	const FAreaSetup& Setup = GetArea(Area).Setup;
	const FVec2 Inside = ClampToArea(Area, Position);
	return Setup.FloorHeight + (Inside.X - Setup.Centre.X) * Setup.RiseEast + (Inside.Y - Setup.Centre.Y) * Setup.RiseNorth;
}

FVec2 FWorld::KeepOffWalls(int Area, FVec2 From, FVec2 To, double Metres) const
{
	const FAreaSetup& Setup = GetArea(Area).Setup;
	const FVec2 In = ClampToArea(Area, To);
	const auto IsWall = [&](bool bAlongY, double Edge)
	{
		for (const FAreaLink& Join : Links)
		{
			if ((Join.AreaA == Area || Join.AreaB == Area) && Join.bAlongY == bAlongY
				&& std::fabs((bAlongY ? Join.Point.X : Join.Point.Y) - Edge) < 0.01
				&& std::fabs(bAlongY ? In.Y - Join.Point.Y : In.X - Join.Point.X) <= Join.HalfWidth)
			{
				return false;
			}
		}
		return true;
	};
	const auto Along = [&](bool bAlongY, double Middle, double Half, double Was, double Goes)
	{
		const double Room = Metres < Half ? Metres : Half;
		if (Goes < Middle - Half + Room && IsWall(bAlongY, Middle - Half))
		{
			const double Least = Clamp(Was, Middle - Half, Middle - Half + Room);
			Goes = Goes > Least ? Goes : Least;
		}
		else if (Goes > Middle + Half - Room && IsWall(bAlongY, Middle + Half))
		{
			const double Most = Clamp(Was, Middle + Half - Room, Middle + Half);
			Goes = Goes < Most ? Goes : Most;
		}
		return Goes;
	};
	return FVec2{Along(true, Setup.Centre.X, Setup.HalfSize.X, From.X, In.X), Along(false, Setup.Centre.Y, Setup.HalfSize.Y, From.Y, In.Y)};
}

void FWorld::ComeOffWalls(int Area, FVec2& Position, double Metres, double Speed) const
{
	const FVec2 Goal = KeepOffWalls(Area, GetArea(Area).Setup.Centre, Position, Metres);
	const double Far = Distance(Position, Goal);
	if (Far > 1e-9)
	{
		const double Share = Speed * Dt < Far ? Speed * Dt / Far : 1.0;
		Position.X += (Goal.X - Position.X) * Share;
		Position.Y += (Goal.Y - Position.Y) * Share;
	}
}

FVec2 FWorld::RandomPointIn(int Area)
{
	// Kept a little way in from the edges.
	const FAreaSetup& Setup = GetArea(Area).Setup;
	const double MarginX = Setup.HalfSize.X > 1.0 ? 0.5 : Setup.HalfSize.X * 0.5;
	const double MarginY = Setup.HalfSize.Y > 1.0 ? 0.5 : Setup.HalfSize.Y * 0.5;
	FVec2 Result;
	Result.X = Setup.Centre.X + (Random.NextUnit() * 2.0 - 1.0) * (Setup.HalfSize.X - MarginX);
	Result.Y = Setup.Centre.Y + (Random.NextUnit() * 2.0 - 1.0) * (Setup.HalfSize.Y - MarginY);
	return Result;
}

int FWorld::OtherSide(int Link, int Area) const
{
	const FAreaLink& Join = GetLink(Link);
	return Join.AreaA == Area ? Join.AreaB : Join.AreaA;
}

int FWorld::FindLink(int FromArea, int ToArea) const
{
	for (int Link = 0; Link < GetLinkCount(); ++Link)
	{
		const FAreaLink& Join = Links[Idx(Link)];
		if (!Join.bShut && ((Join.AreaA == FromArea && Join.AreaB == ToArea) || (Join.AreaA == ToArea && Join.AreaB == FromArea)))
		{
			return Link;
		}
	}
	return -1;
}

void FWorld::RebuildRoutes()
{
	// For every pair of areas, the first link on the shortest way between them,
	// counted in areas passed through. Worked out from each area in turn.
	const int Count = GetAreaCount();
	Routes.assign(Idx(Count) * Idx(Count), -1);
	std::vector<int> Queue;
	std::vector<int> FirstLink;
	for (int From = 0; From < Count; ++From)
	{
		FirstLink.assign(Idx(Count), -1);
		Queue.clear();
		Queue.push_back(From);
		std::vector<bool> bReached(Idx(Count), false);
		bReached[Idx(From)] = true;
		for (std::size_t Next = 0; Next < Queue.size(); ++Next)
		{
			const int Here = Queue[Next];
			for (int Link = 0; Link < GetLinkCount(); ++Link)
			{
				const FAreaLink& Join = Links[Idx(Link)];
				if (Join.bShut || (Join.AreaA != Here && Join.AreaB != Here))
				{
					continue;
				}
				const int There = OtherSide(Link, Here);
				if (bReached[Idx(There)])
				{
					continue;
				}
				bReached[Idx(There)] = true;
				FirstLink[Idx(There)] = Here == From ? Link : FirstLink[Idx(Here)];
				Queue.push_back(There);
			}
		}
		for (int To = 0; To < Count; ++To)
		{
			Routes[Idx(From) * Idx(Count) + Idx(To)] = FirstLink[Idx(To)];
		}
	}
	bRoutesStale = false;
}

int FWorld::NextLinkToward(int FromArea, int ToArea) const
{
	const int Count = GetAreaCount();
	if (bRoutesStale || FromArea < 0 || FromArea >= Count || ToArea < 0 || ToArea >= Count)
	{
		return -1;
	}
	return Routes[Idx(FromArea) * Idx(Count) + Idx(ToArea)];
}

bool FWorld::PassesThrough(int Link, FVec2 From, FVec2 To) const
{
	// Does the straight line from one point to the other go through the opening?
	const FAreaLink& Join = GetLink(Link);
	const double FromAcross = Join.bAlongY ? From.X : From.Y;
	const double ToAcross = Join.bAlongY ? To.X : To.Y;
	const double FromAlong = Join.bAlongY ? From.Y : From.X;
	const double ToAlong = Join.bAlongY ? To.Y : To.X;
	const double Border = Join.bAlongY ? Join.Point.X : Join.Point.Y;
	const double Middle = Join.bAlongY ? Join.Point.Y : Join.Point.X;

	double Along = FromAlong;
	const double Span = ToAcross - FromAcross;
	if (std::fabs(Span) > 1e-9)
	{
		const double Share = (Border - FromAcross) / Span;
		if (Share < 0.0 || Share > 1.0)
		{
			return false; // The line does not reach the border.
		}
		Along = FromAlong + Share * (ToAlong - FromAlong);
	}
	return std::fabs(Along - Middle) <= Join.HalfWidth;
}

FVec2 FWorld::CrossingPoint(int Link, FVec2 From, FVec2 To) const
{
	// Where to cross: on the straight line to the goal if that goes through
	// the opening, otherwise the nearest part of the opening to it.
	const FAreaLink& Join = GetLink(Link);
	const double FromAcross = Join.bAlongY ? From.X : From.Y;
	const double ToAcross = Join.bAlongY ? To.X : To.Y;
	const double FromAlong = Join.bAlongY ? From.Y : From.X;
	const double ToAlong = Join.bAlongY ? To.Y : To.X;
	const double Border = Join.bAlongY ? Join.Point.X : Join.Point.Y;
	const double Middle = Join.bAlongY ? Join.Point.Y : Join.Point.X;

	double Along = ToAlong;
	const double Span = ToAcross - FromAcross;
	if (std::fabs(Span) > 1e-9)
	{
		const double Share = Clamp((Border - FromAcross) / Span, 0.0, 1.0);
		Along = FromAlong + Share * (ToAlong - FromAlong);
	}
	const double Margin = Join.HalfWidth > 0.6 ? 0.3 : Join.HalfWidth * 0.5;
	Along = Clamp(Along, Middle - (Join.HalfWidth - Margin), Middle + (Join.HalfWidth - Margin));

	FVec2 Result;
	Result.X = Join.bAlongY ? Border : Along;
	Result.Y = Join.bAlongY ? Along : Border;
	return Result;
}

bool FWorld::CanReach(int FromArea, FVec2 From, int ToArea, FVec2 To) const
{
	if (FromArea == ToArea)
	{
		return true;
	}
	for (int Link = 0; Link < GetLinkCount(); ++Link)
	{
		const FAreaLink& Join = Links[Idx(Link)];
		const bool bJoinsThem = (Join.AreaA == FromArea && Join.AreaB == ToArea) || (Join.AreaA == ToArea && Join.AreaB == FromArea);
		if (bJoinsThem && !Join.bShut && PassesThrough(Link, From, To))
		{
			return true;
		}
	}
	return false;
}

int FWorld::GetEggCount() const
{
	return static_cast<int>(Eggs.size());
}

const FWorldEgg& FWorld::GetEggAt(int Index) const
{
	static const FWorldEgg None;
	return (Index >= 0 && Index < GetEggCount()) ? Eggs[Idx(Index)] : None;
}

int FWorld::GetRecordCount() const
{
	return static_cast<int>(Records.size());
}

const FLifeRecord& FWorld::GetRecordAt(int Index) const
{
	static const FLifeRecord None;
	return (Index >= 0 && Index < GetRecordCount()) ? Records[Idx(Index)] : None;
}

FLifeRecord* FWorld::FindRecordMutable(int CreatureId)
{
	// Ids are given out in order and records are never removed, so the id is the place.
	return (CreatureId >= 0 && CreatureId < GetRecordCount()) ? &Records[Idx(CreatureId)] : nullptr;
}

const FLifeRecord* FWorld::FindRecord(int CreatureId) const
{
	return (CreatureId >= 0 && CreatureId < GetRecordCount()) ? &Records[Idx(CreatureId)] : nullptr;
}

void FWorld::SetMaxCreatures(int Max)
{
	Rules.MaxCreatures = Max > 0 ? Max : 0;
}

bool FWorld::SetName(int CreatureId, const char* Name)
{
	FLifeRecord* Record = FindRecordMutable(CreatureId);
	if (Record == nullptr || Name == nullptr)
	{
		return false;
	}
	Record->Name.fill('\0');
	for (std::size_t Index = 0; Index + 1 < Record->Name.size() && Name[Index] != '\0'; ++Index)
	{
		Record->Name[Index] = Name[Index];
	}
	return true;
}

bool FWorld::CanSee(int FromArea, FVec2 From, double Facing, int ToArea, FVec2 To, double Range, double HalfAngle) const
{
	// Walls block sight. It sees into an area next door only through an
	// opening, along the same line it could reach through.
	const double Far = Distance(From, To);
	return Far <= Range && CanReach(FromArea, From, ToArea, To) && InCone(MakeCone(Facing, HalfAngle), From, To, Far);
}

// ---------------------------------------------------------------- the world's own life

void FWorld::UpdateLight()
{
	// A day runs dawn, noon, dusk, midnight. Light rises and falls in straight
	// lines: full from a twelfth of the day to five twelfths, dark from seven to eleven.
	double Wave = 1.0;
	if (Rules.DayLengthSeconds > 0.0)
	{
		const double Phase = std::fmod(GetSeconds(), Rules.DayLengthSeconds) / Rules.DayLengthSeconds;
		Wave = Phase < 0.25 ? 4.0 * Phase : (Phase < 0.75 ? 2.0 - 4.0 * Phase : 4.0 * Phase - 4.0);
	}
	Daylight = Clamp(0.5 + 1.5 * Wave, 0.0, 1.0);

	for (FArea& Area : Areas)
	{
		const double Sky = Daylight * Clamp(Area.Setup.Openness, 0.0, 1.0);
		const double Lamp = Clamp(Area.Setup.Lamp, 0.0, 1.0);
		Area.Light = Sky > Lamp ? Sky : Lamp;
	}
}

void FWorld::UpdateSmells()
{
	const int AreaCount = GetAreaCount();
	const int SmellCount = SimWorld::SmellCount;
	SmellScratch.assign(Idx(AreaCount) * Idx(SmellCount), 0.0);

	// Count the sources in each area.
	for (const FWorldObject& Object : Objects)
	{
		const int Smell = Object.bRemoved ? -1 : SimWorld::SmellOfKind(Types[Idx(Object.Type)].Kind);
		if (Smell >= 0)
		{
			SmellScratch[Idx(Object.Area * SmellCount + Smell)] += 1.0;
		}
	}
	for (const FWorldCreature& Body : Creatures)
	{
		if (!Body.Creature.IsDead())
		{
			SmellScratch[Idx(Body.Area * SmellCount + static_cast<int>(ESmell::Creature))] += 1.0;
		}
	}

	// Each source adds to its area. The stronger the smell already, the less one more adds.
	for (int Area = 0; Area < AreaCount; ++Area)
	{
		for (int Smell = 0; Smell < SmellCount; ++Smell)
		{
			double& Level = Areas[Idx(Area)].Smell[Idx(Smell)];
			Level = Clamp(Level + Rules.SmellPerSourcePerSecond * SmellScratch[Idx(Area * SmellCount + Smell)] * (1.0 - Level), 0.0, 1.0);
		}
	}

	// Smell passes from the stronger side of every opening to the weaker.
	for (int Area = 0; Area < AreaCount; ++Area)
	{
		for (int Smell = 0; Smell < SmellCount; ++Smell)
		{
			SmellScratch[Idx(Area * SmellCount + Smell)] = Areas[Idx(Area)].Smell[Idx(Smell)];
		}
	}
	for (const FAreaLink& Join : Links)
	{
		if (Join.bShut)
		{
			continue;
		}
		for (int Smell = 0; Smell < SmellCount; ++Smell)
		{
			const double Flow = Rules.SmellSpreadPerSecond
				* (SmellScratch[Idx(Join.AreaA * SmellCount + Smell)] - SmellScratch[Idx(Join.AreaB * SmellCount + Smell)]);
			Areas[Idx(Join.AreaA)].Smell[Idx(Smell)] -= Flow;
			Areas[Idx(Join.AreaB)].Smell[Idx(Smell)] += Flow;
		}
	}

	// And all of it fades.
	for (FArea& Area : Areas)
	{
		for (double& Level : Area.Smell)
		{
			Level = Clamp(Level * (1.0 - Rules.SmellFadePerSecond), 0.0, 1.0);
		}
	}
}

void FWorld::UpdateObjectsOneSecond()
{
	const std::size_t Count = Objects.size();
	for (std::size_t Index = 0; Index < Count; ++Index)
	{
		FWorldObject& Object = Objects[Index];
		if (Object.bRemoved)
		{
			continue;
		}
		const FObjectType& Type = Types[Idx(Object.Type)];
		Object.AgeSeconds += 1.0;

		// Fruit that nobody eats rots away.
		if (Type.RotSeconds > 0.0 && Object.AgeSeconds >= Type.RotSeconds)
		{
			RemoveObject(Object);
			continue;
		}

		if (Type.BearsType != SimWorld::NoType && Type.MaxFruit > 0)
		{
			// A plant grows toward its next fruit while it has light and warmth.
			// One that is carrying all it can waits until a fruit is taken.
			if (Object.LiveFruit >= Type.MaxFruit)
			{
				Object.TimerSeconds = 0.0;
			}
			else
			{
				const FArea& Area = Areas[Idx(Object.Area)];
				Object.TimerSeconds += Area.Light * Clamp(Area.Setup.Warmth, 0.0, 1.0);
				if (Object.TimerSeconds >= Type.BearSeconds)
				{
					Object.TimerSeconds = 0.0;
					++Object.LiveFruit;
					FVec2 Where = Object.Position;
					Where.X += (Random.NextUnit() * 2.0 - 1.0) * Type.DropRadius;
					Where.Y += (Random.NextUnit() * 2.0 - 1.0) * Type.DropRadius;
					SpawnLater(Type.BearsType, Object.Area, Where, Object.Id);
				}
			}
		}
		else if (Type.DispensesType != SimWorld::NoType && Object.TimerSeconds > 0.0)
		{
			// A machine fills up again.
			Object.TimerSeconds = Object.TimerSeconds > 1.0 ? Object.TimerSeconds - 1.0 : 0.0;
		}
	}

	for (FWorldCreature& Body : Creatures)
	{
		if (Body.Creature.IsDead())
		{
			Body.DeadSeconds += 1.0;
		}
	}
	NoteDeaths();
	UpdateEggsOneSecond();
	UpdateTroubleOneSecond();
	if (++SecondsThisHour >= 3600)
	{
		SecondsThisHour = 0;
		SampleHour();
	}
}

// ---------------------------------------------------------------- notices and logs

void FWorld::Note(EWorldEvent Type, bool bNotice, int CreatureId, int OtherId, int ObjectId, int Area, FVec2 Position, double Value,
	const FWordText* Word)
{
	FWorldEvent Event;
	Event.Serial = NextEventSerial++;
	Event.Step = StepCount;
	Event.Type = Type;
	Event.bNotice = bNotice;
	Event.CreatureId = CreatureId;
	Event.OtherId = OtherId;
	Event.ObjectId = ObjectId;
	Event.Area = Area;
	Event.Position = Position;
	Event.Value = Value;
	if (Word != nullptr)
	{
		Event.Word = *Word;
	}
	Events.push_back(Event);

	// Only the newest are kept. The oldest go a batch at a time.
	const std::size_t Keep = Rules.EventsKept > 0 ? Idx(Rules.EventsKept) : 0;
	if (Events.size() > Keep + Keep / 4 + 1)
	{
		Events.erase(Events.begin(), Events.begin() + static_cast<std::ptrdiff_t>(Events.size() - Keep));
	}
}

int FWorld::GetEventCount() const
{
	return static_cast<int>(Events.size());
}

const FWorldEvent& FWorld::GetEventAt(int Index) const
{
	static const FWorldEvent None;
	return (Index >= 0 && Index < GetEventCount()) ? Events[Idx(Index)] : None;
}

std::int64_t FWorld::GetLastEventSerial() const
{
	return NextEventSerial - 1;
}

int FWorld::FirstEventAfter(std::int64_t Serial) const
{
	// Serials rise along the list, so the place can be found by halving.
	int Low = 0;
	int High = GetEventCount();
	while (Low < High)
	{
		const int Middle = Low + (High - Low) / 2;
		if (Events[Idx(Middle)].Serial > Serial)
		{
			High = Middle;
		}
		else
		{
			Low = Middle + 1;
		}
	}
	return Low;
}

int FWorld::GetHourSampleCount() const
{
	return static_cast<int>(HourSamples.size());
}

const FWorldHourSample& FWorld::GetHourSampleAt(int Index) const
{
	static const FWorldHourSample None;
	return (Index >= 0 && Index < GetHourSampleCount()) ? HourSamples[Idx(Index)] : None;
}

void FWorld::UpdateTroubleOneSecond()
{
	for (FWorldCreature& Body : Creatures)
	{
		if (Body.Creature.IsDead())
		{
			continue;
		}
		const FChemistry& Chemistry = Body.Creature.GetChemistry();
		Body.SecondsWithoutEnergy = Chemistry.Get(EChemical::Energy) <= 0.0 ? Body.SecondsWithoutEnergy + 1 : 0;
		const double Health = Chemistry.Get(EChemical::Health);
		const bool bTrouble = Body.SecondsWithoutEnergy >= Rules.TroubleAfterSecondsWithoutEnergy || Health < Rules.TroubleBelowHealth;
		if (bTrouble && !Body.bInTrouble)
		{
			Body.bInTrouble = true;
			Note(EWorldEvent::InTrouble, true, Body.Id, SimWorld::NoCreature, SimWorld::NoObject, Body.Area, Body.Position, Health);
		}
		else if (!bTrouble && Body.bInTrouble && Body.SecondsWithoutEnergy == 0 && Health >= Rules.TroubleBelowHealth + 0.1)
		{
			// Well clear of it, so that a creature on the edge does not flood the notices.
			Body.bInTrouble = false;
			Note(EWorldEvent::Recovered, false, Body.Id, SimWorld::NoCreature, SimWorld::NoObject, Body.Area, Body.Position, Health);
		}
	}
}

void FWorld::SampleHour()
{
	FWorldHourSample Sample = ThisHour;
	Sample.Hour = static_cast<int>(std::lround(GetSeconds() / 3600.0));
	Sample.Eggs = GetEggCount();
	Sample.Food = CountObjectsOfKind(EObjectKind::Fruit) + CountObjectsOfKind(EObjectKind::Food);
	double Energy = 0.0;
	double Health = 0.0;
	for (const FWorldCreature& Body : Creatures)
	{
		if (Body.Creature.IsDead())
		{
			continue;
		}
		++Sample.Living;
		switch (Body.Creature.GetStage())
		{
		case ELifeStage::Baby:
			++Sample.Babies;
			break;
		case ELifeStage::Child:
			++Sample.Children;
			break;
		case ELifeStage::Old:
			++Sample.Old;
			break;
		default:
			++Sample.Adults;
			break;
		}
		Energy += Body.Creature.GetChemistry().Get(EChemical::Energy);
		Health += Body.Creature.GetChemistry().Get(EChemical::Health);
	}
	if (Sample.Living > 0)
	{
		Sample.MeanEnergy = Energy / Sample.Living;
		Sample.MeanHealth = Health / Sample.Living;
	}
	HourSamples.push_back(Sample);
	const std::size_t Keep = Rules.HoursKept > 0 ? Idx(Rules.HoursKept) : 0;
	if (HourSamples.size() > Keep)
	{
		HourSamples.erase(HourSamples.begin(), HourSamples.begin() + static_cast<std::ptrdiff_t>(HourSamples.size() - Keep));
	}
	ThisHour = FWorldHourSample();
}

// ---------------------------------------------------------------- the hand

const FWorldHand& FWorld::GetHand() const
{
	return Hand;
}

bool FWorld::MoveHand(int Area, FVec2 Position)
{
	if (Area < 0 || Area >= GetAreaCount() || IsSealed(Area))
	{
		return false;
	}
	const FVec2 Where = ClampToArea(Area, Position);
	if (!Hand.bPresent || Hand.Area != Area || Where.X != Hand.Position.X || Where.Y != Hand.Position.Y)
	{
		Hand.MovedAtStep = StepCount;
	}
	Hand.bPresent = true;
	Hand.Area = Area;
	Hand.Position = Where;
	FWorldObject* Held = FindObjectMutable(Hand.CarryingId);
	if (Held != nullptr)
	{
		Held->Area = Area;
		Held->Position = Where;
		Held->MovedAtStep = Hand.MovedAtStep;
	}
	return true;
}

void FWorld::HideHand()
{
	PutDown();
	StopPointing();
	Hand.bPresent = false;
}

bool FWorld::HandCanTouch(int Area, FVec2 Position) const
{
	return Hand.bPresent
		&& Distance(Hand.Position, Position) <= Rules.HandReach
		&& CanReach(Hand.Area, Hand.Position, Area, Position);
}

bool FWorld::Scratch(int CreatureId)
{
	FWorldCreature* Body = FindCreature(CreatureId);
	if (Body == nullptr || Body->Creature.IsDead() || Hand.CarryingId != SimWorld::NoObject
		|| !HandCanTouch(Body->Area, Body->Position))
	{
		return false;
	}
	// A second scratch or slap straight after the first adds nothing.
	if (StepCount - Body->HandTouchedAtStep < StepsFor(Rules.HandTouchGapSeconds))
	{
		return false;
	}
	const FReactionGenes& Reactions = Body->Creature.GetGenes().Reactions;
	const double Reward = Reactions.ScratchReward * Body->Creature.GetJoy();
	Body->Creature.GetChemistry().Add(EChemical::Reward, Reward);
	Body->Creature.GetChemistry().Add(EChemical::Boredom, -Reactions.ScratchBoredomRelief);
	Body->Creature.SoothedBy(EObjectKind::Hand);
	Body->HandTouchedAtStep = StepCount;
	Body->bLastTouchWasSlap = false;
	++Body->TimesScratched;
	Note(EWorldEvent::Scratched, false, Body->Id, SimWorld::NoCreature, SimWorld::NoObject, Body->Area, Body->Position, Reward);
	return true;
}

bool FWorld::Slap(int CreatureId)
{
	FWorldCreature* Body = FindCreature(CreatureId);
	if (Body == nullptr || Body->Creature.IsDead() || Hand.CarryingId != SimWorld::NoObject
		|| !HandCanTouch(Body->Area, Body->Position))
	{
		return false;
	}
	if (StepCount - Body->HandTouchedAtStep < StepsFor(Rules.HandTouchGapSeconds))
	{
		return false;
	}
	const FReactionGenes& Reactions = Body->Creature.GetGenes().Reactions;
	Body->Creature.GetChemistry().Add(EChemical::Punishment, Reactions.SlapPunishment);
	Body->Creature.GetChemistry().Add(EChemical::Pain, Reactions.SlapPain);
	// Only the hand is remembered this way for now. A creature hit by another
	// would come to dread every creature, since it cannot tell them apart,
	// and a hazard is frightening to it from birth.
	Body->Creature.HurtBy(EObjectKind::Hand, Reactions.SlapPain);
	Hurt(*Body, EObjectKind::Hand);
	Body->HandTouchedAtStep = StepCount;
	Body->bLastTouchWasSlap = true;
	++Body->TimesSlapped;
	Note(EWorldEvent::Slapped, false, Body->Id, SimWorld::NoCreature, SimWorld::NoObject, Body->Area, Body->Position, Reactions.SlapPunishment);
	return true;
}

bool FWorld::PickUp(int ObjectId)
{
	FWorldObject* Object = FindObjectMutable(ObjectId);
	if (Object == nullptr || Object->bRemoved || Hand.CarryingId != SimWorld::NoObject
		|| (!Types[Idx(Object->Type)].bLoose && Types[Idx(Object->Type)].Tool == ETool::None) || Object->CarriedById != SimWorld::NoCreature
		|| !HandCanTouch(Object->Area, Object->Position))
	{
		return false;
	}
	StopPointing();
	const ETool Tool = Types[Idx(Object->Type)].Tool;
	if (Tool != ETool::None)
	{
		// A tool is found by picking it up. It leaves the world and stays in the kit.
		const bool bNew = !HasTool(Tool);
		GiveTool(Tool);
		if (bNew)
		{
			Note(EWorldEvent::ToolFound, false, SimWorld::NoCreature, SimWorld::NoCreature, Object->Id, Object->Area, Object->Position,
				static_cast<double>(static_cast<int>(Tool)));
		}
		RemoveObject(*Object);
		return true;
	}
	Object->bInHand = true;
	Object->Area = Hand.Area;
	Object->Position = Hand.Position;
	Object->MovedAtStep = StepCount;
	Hand.CarryingId = Object->Id;
	return true;
}

bool FWorld::HasTool(ETool Tool) const
{
	const int Bit = static_cast<int>(Tool);
	return Tool != ETool::None && Bit < SimWorld::ToolCount && (Hand.Kit & (std::uint32_t{1} << Bit)) != 0;
}

void FWorld::GiveTool(ETool Tool)
{
	const int Bit = static_cast<int>(Tool);
	if (Tool != ETool::None && Bit < SimWorld::ToolCount)
	{
		Hand.Kit |= std::uint32_t{1} << Bit;
	}
}

int FWorld::CountTools() const
{
	int Found = 0;
	for (int Bit = 1; Bit < SimWorld::ToolCount; ++Bit)
	{
		Found += (Hand.Kit & (std::uint32_t{1} << Bit)) != 0 ? 1 : 0;
	}
	return Found;
}

int FWorld::SoundBeacon()
{
	if (!Hand.bPresent || !HasTool(ETool::Beacon))
	{
		return -1;
	}
	FUtterance Said;
	SimWords::MakeWord(SimWorld::BeaconWord, Said.Words[0]);
	Said.WordCount = 1;
	Said.bBeacon = true;
	Said.Area = Hand.Area;
	Said.Position = Hand.Position;
	Said.Step = StepCount;
	for (FWorldCreature& Listener : Creatures)
	{
		if (Listener.Creature.IsDead() || Listener.Creature.IsSleeping()
			|| Distance(Hand.Position, Listener.Position) > Rules.BeaconRange)
		{
			continue;
		}
		++Said.Heard;
		CreatureHears(Listener, Said.Words[0], true, true);
	}
	Utterances.push_back(Said);
	Note(EWorldEvent::BeaconSounded, false, SimWorld::NoCreature, SimWorld::NoCreature, SimWorld::NoObject, Hand.Area, Hand.Position,
		static_cast<double>(Said.Heard), &Said.Words[0]);
	return Said.Heard;
}

bool FWorld::PutDown()
{
	FWorldObject* Held = FindObjectMutable(Hand.CarryingId);
	Hand.LastPutDownId = Hand.CarryingId;
	Hand.CarryingId = SimWorld::NoObject;
	if (Held == nullptr)
	{
		return false;
	}
	Held->bInHand = false;
	Held->Area = Hand.Area;
	Held->Position = Hand.Position;
	return true;
}

bool FWorld::PointAtObject(int ObjectId)
{
	const FWorldObject* Object = FindObject(ObjectId);
	if (Object == nullptr || Object->bRemoved || Hand.CarryingId != SimWorld::NoObject
		|| !HandCanTouch(Object->Area, Object->Position))
	{
		return false;
	}
	Hand.PointingAtObjectId = ObjectId;
	Hand.PointingAtCreatureId = SimWorld::NoCreature;
	return true;
}

bool FWorld::PointAtCreature(int CreatureId)
{
	const FWorldCreature* Body = FindCreature(CreatureId);
	if (Body == nullptr || Body->Creature.IsDead() || Hand.CarryingId != SimWorld::NoObject
		|| !HandCanTouch(Body->Area, Body->Position))
	{
		return false;
	}
	Hand.PointingAtCreatureId = CreatureId;
	Hand.PointingAtObjectId = SimWorld::NoObject;
	return true;
}

void FWorld::StopPointing()
{
	Hand.PointingAtObjectId = SimWorld::NoObject;
	Hand.PointingAtCreatureId = SimWorld::NoCreature;
}

bool FWorld::Call(int CreatureId)
{
	FWorldCreature* Body = FindCreature(CreatureId);
	if (Body == nullptr || Body->Creature.IsDead() || !Hand.bPresent
		|| Distance(Hand.Position, Body->Position) > Body->Creature.GetGenes().Senses.HearingRange)
	{
		return false;
	}
	Body->CalledUntilStep = StepCount + StepsFor(Rules.CallLastsSeconds);
	return true;
}

// ---------------------------------------------------------------- words

int FWorld::GetUtteranceCount() const
{
	return static_cast<int>(Utterances.size());
}

const FUtterance& FWorld::GetUtteranceAt(int Index) const
{
	static const FUtterance None;
	return (Index >= 0 && Index < GetUtteranceCount()) ? Utterances[Idx(Index)] : None;
}

void FWorld::ForgetOldUtterances()
{
	for (const FUtterance& Said : SaidBack)
	{
		Utterances.push_back(Said);
	}
	SaidBack.clear();
	const std::int64_t Oldest = StepCount - StepsFor(Rules.UtteranceStaysSeconds);
	std::size_t Kept = 0;
	for (std::size_t Index = 0; Index < Utterances.size(); ++Index)
	{
		if (Utterances[Index].Step >= Oldest)
		{
			if (Kept != Index)
			{
				Utterances[Kept] = Utterances[Index];
			}
			++Kept;
		}
	}
	Utterances.resize(Kept);
}

void FWorld::CreatureHears(FWorldCreature& Listener, const FWordText& Word, bool bFromHand, bool bBeacon)
{
	bool bPraised = false;
	bool bScolded = false;
	bool bOwnName = false;
	if (bFromHand)
	{
		// A word typed while the hand scratches or slaps is tied to that.
		const bool bJustTouched = StepCount - Listener.HandTouchedAtStep <= StepsFor(Rules.PraiseWindowSeconds);
		bPraised = bJustTouched && !Listener.bLastTouchWasSlap;
		bScolded = bJustTouched && Listener.bLastTouchWasSlap;

		// Its name is the name the caretaker gave it.
		const FLifeRecord* Record = FindRecord(Listener.Id);
		FWordText Name{};
		bOwnName = Record != nullptr && SimWords::MakeWord(Record->Name.data(), Name) && SimWords::SameWord(Name, Word);
	}

	// What it already makes of the word decides how it answers.
	const FWordMemory& Known = Listener.Creature.GetWords();
	EWordMeaning Meaning = EWordMeaning::None;
	int Index = -1;
	double Strength = 0.0;
	Known.BestMeaning(Known.FindWord(Word.data()), Meaning, Index, Strength);
	if (bFromHand && Meaning == EWordMeaning::OwnName && Strength >= Listener.Creature.GetWordRules().AnswerStrength)
	{
		// Its name pulls its attention to the hand, more surely the better it knows the name.
		const double Seconds = Rules.CallLastsSeconds * Strength;
		const std::int64_t Until = StepCount + StepsFor(Seconds);
		Listener.CalledUntilStep = Until > Listener.CalledUntilStep ? Until : Listener.CalledUntilStep;
	}

	// The hand pointing at the very thing the creature is looking at makes this a lesson.
	bool bShown = bFromHand && Listener.PointedKind >= 0 && Listener.PointedKind == Listener.Creature.GetFocusKind();
	if (bBeacon)
	{
		// The sound comes from the hand. A creature that is looking at the
		// hand as it sounds is being shown what the sound belongs to. One that
		// has learned that knows for a while where the hand is when it hears
		// the sound, more surely the better it knows it. To any other creature
		// it is a strange noise.
		bShown = bShown || Listener.Creature.GetFocusKind() == static_cast<int>(EObjectKind::Hand);
		if (Meaning == EWordMeaning::Kind && Index == static_cast<int>(EObjectKind::Hand)
			&& Strength >= Listener.Creature.GetWordRules().AnswerStrength)
		{
			const std::int64_t Until = StepCount + StepsFor(Rules.BeaconLastsSeconds * Strength);
			Listener.BeaconUntilStep = Until > Listener.BeaconUntilStep ? Until : Listener.BeaconUntilStep;
		}
	}
	const FHeardResult Result = Listener.Creature.HearWord(Word.data(), bPraised, bScolded, bOwnName, bShown);
	if (Result.bBecameFirm)
	{
		// The first time a word ties firmly, the creature says it back.
		FUtterance Back;
		Back.SpeakerId = Listener.Id;
		Back.Area = Listener.Area;
		Back.Position = Listener.Position;
		Back.Words[0] = Listener.Creature.GetWords().GetWord(Result.WordIndex).Text;
		Back.WordCount = 1;
		Back.bSaidBack = true;
		Back.Step = StepCount;
		Back.bCaretakerHeard = Hand.bPresent && Distance(Hand.Position, Listener.Position) <= Rules.HandHearsRange;
		SaidBack.push_back(Back);
		Listener.Creature.GetWords().NoteSaid(Result.WordIndex);
		if (Back.bCaretakerHeard)
		{
			Listener.Creature.GetWords().NoteCaretakerHeard(Result.WordIndex);
		}
		Note(EWorldEvent::WordLearned, false, Listener.Id, SimWorld::NoCreature, SimWorld::NoObject, Listener.Area, Listener.Position,
			Result.Strength, &Back.Words[0]);
	}
}

int FWorld::Say(const char* Text)
{
	FUtterance Said;
	Said.WordCount = SimWords::SplitWords(Text, Said.Words.data(), SimWords::MaxWordsSaidAtOnce);
	if (!Hand.bPresent || Said.WordCount <= 0)
	{
		return -1;
	}
	Said.Area = Hand.Area;
	Said.Position = Hand.Position;
	Said.Step = StepCount;
	for (FWorldCreature& Listener : Creatures)
	{
		if (Listener.Creature.IsDead() || Listener.Creature.IsSleeping()
			|| Distance(Hand.Position, Listener.Position) > Rules.HandVoiceRange)
		{
			continue;
		}
		++Said.Heard;
		for (int Word = 0; Word < Said.WordCount; ++Word)
		{
			CreatureHears(Listener, Said.Words[Idx(Word)], true);
		}
	}
	Utterances.push_back(Said);
	Note(EWorldEvent::HandSpoke, false, SimWorld::NoCreature, SimWorld::NoCreature, SimWorld::NoObject, Hand.Area, Hand.Position,
		static_cast<double>(Said.Heard), &Said.Words[0]);
	return Said.Heard;
}

void FWorld::CreatureSpeaks(FWorldCreature& Body, bool bCall)
{
	FUtterance Said;
	Said.bCall = bCall;
	Said.WordCount = bCall
		? Body.Creature.ComposeCall(Said.Words.data(), SimWords::MaxWordsSaidAtOnce, Said.bBabble)
		: Body.Creature.ComposeSpeech(Said.Words.data(), SimWords::MaxWordsSaidAtOnce, Said.bBabble);
	if (Said.WordCount <= 0)
	{
		// It has nothing to say. That is not an act that failed.
		return;
	}
	Said.SpeakerId = Body.Id;
	Said.Area = Body.Area;
	Said.Position = Body.Position;
	Said.Step = StepCount;
	Body.SpeakWaitSteps = StepsFor(Rules.SpeakSeconds);
	++Body.TimesSpoken;
	Body.TimesCalled += bCall ? 1 : 0;

	// The caretaker hears what is said near the hand, and remembers which words.
	Said.bCaretakerHeard = Hand.bPresent && Distance(Hand.Position, Body.Position) <= Rules.HandHearsRange;
	if (Said.bCaretakerHeard && !Said.bBabble)
	{
		FWordMemory& Own = Body.Creature.GetWords();
		for (int Word = 0; Word < Said.WordCount; ++Word)
		{
			Own.NoteCaretakerHeard(Own.FindWord(Said.Words[Idx(Word)].data()));
		}
	}

	// Creatures pick up words from hearing each other, mistakes included.
	// A babble is not a word, so nothing is learned from it.
	if (!Said.bBabble)
	{
		for (FWorldCreature& Listener : Creatures)
		{
			if (Listener.Id == Body.Id || Listener.Creature.IsDead() || Listener.Creature.IsSleeping()
				|| Distance(Body.Position, Listener.Position) > Listener.Creature.GetGenes().Senses.HearingRange)
			{
				continue;
			}
			++Said.Heard;
			for (int Word = 0; Word < Said.WordCount; ++Word)
			{
				CreatureHears(Listener, Said.Words[Idx(Word)], false);
			}
		}
	}
	Utterances.push_back(Said);
	Note(EWorldEvent::Spoke, false, Body.Id, SimWorld::NoCreature, SimWorld::NoObject, Body.Area, Body.Position,
		Said.bBabble ? 1.0 : 0.0, &Said.Words[0]);
}

void FWorld::UpdateHand()
{
	// Pointing lasts while the hand stays at the thing.
	if (Hand.PointingAtObjectId != SimWorld::NoObject)
	{
		const FWorldObject* Object = FindObject(Hand.PointingAtObjectId);
		if (Object == nullptr || Object->bRemoved || !HandCanTouch(Object->Area, Object->Position))
		{
			StopPointing();
		}
	}
	if (Hand.PointingAtCreatureId != SimWorld::NoCreature)
	{
		const FWorldCreature* Body = FindCreature(Hand.PointingAtCreatureId);
		if (Body == nullptr || Body->Creature.IsDead() || !HandCanTouch(Body->Area, Body->Position))
		{
			StopPointing();
		}
	}
}

// ---------------------------------------------------------------- life and breeding

void FWorld::NoteDeaths()
{
	for (const FWorldCreature& Body : Creatures)
	{
		if (!Body.Creature.IsDead())
		{
			continue;
		}
		FLifeRecord* Record = FindRecordMutable(Body.Id);
		if (Record == nullptr || Record->bDead)
		{
			continue;
		}
		const FChemistry& Chemistry = Body.Creature.GetChemistry();
		Record->bDead = true;
		Record->DiedAtSeconds = GetSeconds();
		Record->AgeHours = Chemistry.Get(EChemical::Age) * Body.Creature.GetGenes().Chemistry.LifespanHours;
		// Health falls for four reasons only: a Snaggle runs into it, energy runs out, a hazard hurts, or it is old.
		if (StepCount < Body.HurtUntilStep[Idx(static_cast<int>(EObjectKind::Critter))])
		{
			Record->Cause = ECauseOfDeath::Snaggle;
		}
		else if (Chemistry.Get(EChemical::Energy) <= 0.0)
		{
			Record->Cause = ECauseOfDeath::Starved;
		}
		else if (Body.Creature.GetOldAge() > 0.0)
		{
			Record->Cause = ECauseOfDeath::OldAge;
		}
		else
		{
			Record->Cause = ECauseOfDeath::Hurt;
		}
		switch (Record->Cause)
		{
		case ECauseOfDeath::Starved:
			++ThisHour.Starved;
			break;
		case ECauseOfDeath::OldAge:
			++ThisHour.DiedOld;
			break;
		default:
			++ThisHour.Hurt;
			break;
		}
		Note(EWorldEvent::Died, true, Body.Id, SimWorld::NoCreature, SimWorld::NoObject, Body.Area, Body.Position,
			static_cast<double>(static_cast<int>(Record->Cause)));
	}
}

void FWorld::UpdateEggsOneSecond()
{
	std::size_t Kept = 0;
	for (std::size_t Index = 0; Index < Eggs.size(); ++Index)
	{
		FWorldEgg& Egg = Eggs[Index];
		FWorldObject* Shell = FindObjectMutable(Egg.ObjectId);
		bool bGone = Shell == nullptr || Shell->bRemoved;
		if (!bGone)
		{
			Egg.SecondsLeft = Egg.SecondsLeft > 1.0 ? Egg.SecondsLeft - 1.0 : 0.0;
			const bool bRoom = Rules.MaxCreatures <= 0 || GetLivingCreatureCount() < Rules.MaxCreatures;
			bool bInMouth = false;
			for (int Id = 0; Id < GetSnaggleCount(); ++Id)
			{
				bInMouth = bInMouth || Snaggles[Idx(Id)].HasInMouth(Shell->Id);
			}
			if (Egg.SecondsLeft <= 0.0 && bRoom && !bInMouth)
			{
				// It hatches where the egg lies, or in the arms of whoever carries it.
				const int ChildId = AddCreature(Egg.Genome, Egg.Sex, Shell->Area, Shell->Position);
				FLifeRecord* Record = FindRecordMutable(ChildId);
				if (Record != nullptr)
				{
					Record->MotherId = Egg.MotherId;
					Record->FatherId = Egg.FatherId;
				}
				FLifeRecord* Mother = FindRecordMutable(Egg.MotherId);
				if (Mother != nullptr)
				{
					++Mother->Children;
				}
				FLifeRecord* Father = FindRecordMutable(Egg.FatherId);
				if (Father != nullptr)
				{
					++Father->Children;
				}
				++ThisHour.Hatched;
				Note(EWorldEvent::Hatched, true, ChildId, Egg.MotherId, Shell->Id, Shell->Area, Shell->Position, 0.0);
				RemoveObject(*Shell);
				bGone = true;
			}
		}
		if (!bGone)
		{
			if (Kept != Index)
			{
				Eggs[Kept] = Eggs[Index];
			}
			++Kept;
		}
	}
	Eggs.resize(Kept);
}

bool FWorld::WantsToMate(const FWorldCreature& Body) const
{
	// Mating needs no action of its own. A creature that is ready, and has
	// chosen to come to another creature, is willing.
	return Body.Creature.HasGenome()
		&& Body.Creature.IsReadyToMate()
		&& Body.Creature.GetAction() == EAction::Come
		&& Body.Creature.GetFocusKind() == static_cast<int>(EObjectKind::Creature);
}

const FWorldCreature* FWorld::GetPartner(const FWorldCreature& Body) const
{
	const FWorldCreature* Partner = Body.PartnerId != SimWorld::NoCreature ? FindCreature(Body.PartnerId) : nullptr;
	return Partner != nullptr && !Partner->Creature.IsDead() && Partner->PartnerId == Body.Id ? Partner : nullptr;
}

// Every few minutes two partners that are at ease and near come to each other and put their arms round each other.
const FWorldCreature* FWorld::WhomToEmbrace(const FWorldCreature& Body) const
{
	const FWorldCreature* const Partner = GetPartner(Body);
	const auto Can = [](const FWorldCreature& One)
	{
		const EAction Action = One.Creature.GetAction();
		return IsAtEase(One) && One.CarryingId == SimWorld::NoObject && !One.Creature.IsLaying() && Action != EAction::Eat
			&& One.Creature.GetChemistry().GetDrive(EDrive::Tiredness) < 0.4; // At ease, a wish to sleep or to run off is only a whim.
	};
	if (Partner == nullptr || Distance(Body.Position, Partner->Position) > EmbraceWithin || !Can(Body) || !Can(*Partner) || !CanReach(Body.Area, Body.Position, Partner->Area, Partner->Position))
	{
		return nullptr;
	}
	const std::int64_t Second = (StepCount / FSimClock::StepsPerSecond + 7 * static_cast<std::int64_t>(std::min(Body.Id, Partner->Id))) % EmbraceRoundSeconds;
	return Second < EmbraceSeconds ? Partner : nullptr;
}

int FWorld::GetEmbracedId(const FWorldCreature& Body) const
{
	const FWorldCreature* const Partner = WhomToEmbrace(Body);
	return Partner != nullptr && Distance(Body.Position, Partner->Position) <= HoldsWithin + 0.05 ? Partner->Id : SimWorld::NoCreature;
}

bool FWorld::Embrace(FWorldCreature& Body)
{
	const FWorldCreature* const Partner = WhomToEmbrace(Body);
	if (Partner == nullptr)
	{
		return false;
	}
	if (!WalkToward(Body, Partner->Area, Partner->Position, HoldsWithin))
	{
		return true;
	}
	Body.Facing = Distance(Body.Position, Partner->Position) > 0.05 ? std::atan2(Partner->Position.Y - Body.Position.Y, Partner->Position.X - Body.Position.X) : Body.Facing;
	return true;
}

bool FWorld::IsFreeFor(const FWorldCreature& Body, const FWorldCreature& Other) const
{
	const FWorldCreature* Partner = GetPartner(Body);
	return Partner == nullptr || Partner->Id == Other.Id || !Partner->Creature.IsBreedingAge();
}

// A male that wants to mate for hours, while there is nobody for him, loses the urge for a while.
void FWorld::GiveUpLooking(FWorldCreature& Body)
{
	if (Body.Creature.GetSex() != ESex::Male || Body.Creature.IsDead())
	{
		return;
	}
	if (StepCount % FSimClock::StepsPerSecond == 0)
	{
		const bool bWants = Body.Creature.GetChemistry().GetDrive(EDrive::UrgeToMate) >= Body.Creature.GetGenes().Breeding.MateUrgeNeeded;
		bool bSomebody = GetPartner(Body) != nullptr; // He waits for her.
		for (std::size_t Index = 0; !bSomebody && (bWants || StepCount < Body.NoUrgeUntilStep) && Index < Creatures.size(); ++Index)
		{
			const FWorldCreature& Other = Creatures[Index];
			bSomebody = Other.Creature.GetSex() == ESex::Female && !Other.Creature.IsDead() && Other.Creature.IsBreedingAge() && IsFreeFor(Other, Body);
		}
		Body.LonelySteps = bWants && !bSomebody ? Body.LonelySteps + FSimClock::StepsPerSecond : 0;
		if (bSomebody)
		{
			Body.NoUrgeUntilStep = -1;
		}
		else if (Body.LonelySteps >= StepsFor(LooksForMateSeconds))
		{
			Body.LonelySteps = 0;
			Body.NoUrgeUntilStep = StepCount + StepsFor(GivesUpMateSeconds);
		}
	}
	if (StepCount < Body.NoUrgeUntilStep)
	{
		Body.Creature.GetChemistry().Set(EChemical::UrgeToMate, 0.0);
	}
}

double FWorld::ChanceOfADaughter() const
{
	int Females = 0;
	int Males = 0;
	for (const FWorldCreature& Body : Creatures)
	{
		if (!Body.Creature.IsDead() && Body.Creature.GetStage() != ELifeStage::Old)
		{
			++(Body.Creature.GetSex() == ESex::Female ? Females : Males);
		}
	}
	for (const FWorldEgg& Egg : Eggs)
	{
		++(Egg.Sex == ESex::Female ? Females : Males);
	}
	return Females + Males == 0 ? 0.5 : 0.5 + Rules.RarerSexLean * static_cast<double>(Males - Females) / static_cast<double>(Males + Females);
}

void FWorld::UpdateBreeding()
{
	const std::size_t Count = Creatures.size();
	for (std::size_t Index = 0; Index < Count; ++Index)
	{
		FWorldCreature& Body = Creatures[Index];
		GiveUpLooking(Body);
		if (Body.Creature.GetSex() != ESex::Female)
		{
			continue;
		}

		// A mother who has carried her egg long enough lays it where she stands.
		if (Body.Creature.HasEggToLay())
		{
			FGenome Child;
			ESex ChildSex = ESex::Female;
			if (Body.Creature.LayEgg(Child, ChildSex))
			{
				const int EggObject = AddEgg(Child, ChildSex, Body.Area, Body.Position, -1.0, Body.Id, Body.EggFatherId);
				Note(EWorldEvent::EggLaid, true, Body.Id, Body.EggFatherId, EggObject, Body.Area, Body.Position, 0.0);
				++Body.EggsLaid;
				Body.EggFatherId = SimWorld::NoCreature;
			}
		}

		// Is she close to a willing male who is close to her?
		int Partner = SimWorld::NoCreature;
		if (WantsToMate(Body))
		{
			const FSensedKind& Seen = Body.Sensed[Idx(static_cast<int>(EObjectKind::Creature))];
			const FWorldCreature* Male = Seen.bTouching ? FindCreature(Seen.CreatureId) : nullptr;
			if (Male != nullptr && Male->Creature.GetSex() == ESex::Male && WantsToMate(*Male) && IsFreeFor(Body, *Male) && IsFreeFor(*Male, Body))
			{
				const FSensedKind& SeenByHim = Male->Sensed[Idx(static_cast<int>(EObjectKind::Creature))];
				if (SeenByHim.bTouching && SeenByHim.CreatureId == Body.Id)
				{
					Partner = Male->Id;
				}
			}
		}
		if (Partner == SimWorld::NoCreature)
		{
			Body.MatePartnerId = SimWorld::NoCreature;
			Body.MateSteps = 0;
			continue;
		}
		if (Partner != Body.MatePartnerId)
		{
			Body.MatePartnerId = Partner;
			Body.MateSteps = 0;
		}
		if (++Body.MateSteps >= StepsFor(Rules.MateSeconds))
		{
			FWorldCreature* Male = FindCreature(Partner);
			if (Male != nullptr && Body.Creature.Conceive(Male->Creature.GetGenome(), ChanceOfADaughter()))
			{
				Body.EggFatherId = Partner;
				Body.Creature.Mated();
				Male->Creature.Mated();
				if (GetPartner(Body) == nullptr && GetPartner(*Male) == nullptr)
				{
					Body.PartnerId = Partner;
					Male->PartnerId = Body.Id;
				}
				Note(EWorldEvent::Mated, false, Body.Id, Partner, SimWorld::NoObject, Body.Area, Body.Position, 0.0);
			}
			Body.MatePartnerId = SimWorld::NoCreature;
			Body.MateSteps = 0;
		}
	}
}

void FWorld::RemoveObject(FWorldObject& Object)
{
	if (Object.bRemoved)
	{
		return;
	}
	Object.bRemoved = true;
	if (Object.bInHand)
	{
		Object.bInHand = false;
		if (Hand.CarryingId == Object.Id)
		{
			Hand.CarryingId = SimWorld::NoObject;
		}
	}
	if (Object.ParentId != SimWorld::NoObject)
	{
		FWorldObject* Parent = FindObjectMutable(Object.ParentId);
		if (Parent != nullptr && Parent->LiveFruit > 0)
		{
			--Parent->LiveFruit;
		}
	}
	if (Object.CarriedById != SimWorld::NoCreature)
	{
		FWorldCreature* Carrier = FindCreature(Object.CarriedById);
		if (Carrier != nullptr && Carrier->CarryingId == Object.Id)
		{
			Carrier->CarryingId = SimWorld::NoObject;
		}
		Object.CarriedById = SimWorld::NoCreature;
	}
}

void FWorld::SweepRemoved()
{
	std::size_t Kept = 0;
	for (std::size_t Index = 0; Index < Objects.size(); ++Index)
	{
		if (!Objects[Index].bRemoved)
		{
			if (Kept != Index)
			{
				Objects[Kept] = Objects[Index];
			}
			++Kept;
		}
	}
	Objects.resize(Kept);
	for (const FWorldObject& Object : NewObjects)
	{
		Objects.push_back(Object);
	}
	NewObjects.clear();

	// A body stays for a short while and then fades.
	std::size_t KeptBodies = 0;
	for (std::size_t Index = 0; Index < Creatures.size(); ++Index)
	{
		const bool bGone = Creatures[Index].Creature.IsDead() && Creatures[Index].DeadSeconds >= Rules.BodyStaysSeconds;
		if (!bGone)
		{
			if (KeptBodies != Index)
			{
				Creatures[KeptBodies] = Creatures[Index];
			}
			++KeptBodies;
		}
	}
	while (Creatures.size() > KeptBodies)
	{
		Creatures.pop_back();
	}
}

void FWorld::Step()
{
	++StepCount;
	if (bRoutesStale)
	{
		RebuildRoutes();
	}
	UpdateLight();

	if (--StepsUntilSecond <= 0)
	{
		StepsUntilSecond = FSimClock::StepsPerSecond;
		UpdateObjectsOneSecond();
		UpdateSmells();
	}

	// Creatures act in the order they were added, so a run can be repeated exactly.
	const std::size_t Count = Creatures.size();
	for (std::size_t Index = 0; Index < Count; ++Index)
	{
		StepCreature(Creatures[Index]);
	}
	KeepApart();
	for (FWorldCreature& Body : Creatures)
	{
		KeepOutOfThings(Body);
		if (!Body.Creature.IsDead() && !Body.Creature.IsSleeping())
		{
			ComeOffWalls(Body.Area, Body.Position, HalfWall + BesideWall * Body.Creature.GetGenes().Body.Size, StepsAsideSpeed);
		}
	}
	for (int Index = 0; Index < GetSnaggleCount(); ++Index)
	{
		StepSnaggle(Snaggles[Idx(Index)]);
	}
	UpdateHand();
	UpdateBreeding();
	ForgetOldUtterances();

	SweepRemoved();
}

// ---------------------------------------------------------------- senses

void FWorld::UpdateSenses(FWorldCreature& Body)
{
	const FCreatureGenes& Genes = Body.Creature.GetGenes();
	const bool bAsleep = Body.Creature.IsSleeping();
	const double SightRange = Genes.Senses.SightRange > 0.1 ? Genes.Senses.SightRange : 0.1;
	const double HalfAngle = Genes.Senses.SightHalfAngleDegrees * Pi / 180.0;
	const double Reach = Genes.Body.Reach;
	const FCone Cone = MakeCone(Body.Facing, HalfAngle);

	for (FSensedKind& Sense : Body.Sensed)
	{
		Sense = FSensedKind();
	}
	Body.Danger = 0.0;
	Body.TouchPainPerSecond = 0.0;
	Body.TouchHealthPerSecond = 0.0;
	Body.bHasCompany = false;

	const auto Notice = [&Body, SightRange](EObjectKind Kind, double Far, bool bTouching, int ObjectId, int CreatureId, FVec2 Where)
	{
		double Nearness = 1.0 - Far / SightRange;
		if (Nearness < FaintestNearness)
		{
			Nearness = FaintestNearness;
		}
		FSensedKind& Sense = Body.Sensed[Idx(static_cast<int>(Kind))];
		if (Nearness > Sense.Nearness)
		{
			Sense.Nearness = Nearness;
			Sense.ObjectId = ObjectId;
			Sense.CreatureId = CreatureId;
			Sense.bTouching = bTouching;
			Sense.bSmellOnly = false;
			Sense.Position = Where;
		}
	};

	// Objects: touch reaches whatever is within arm's length, sight whatever is in view.
	// A sleeping creature senses by touch alone.
	for (const FWorldObject& Object : Objects)
	{
		if (Object.bRemoved)
		{
			continue;
		}
		const FObjectType& Type = Types[Idx(Object.Type)];
		const bool bHolding = Object.CarriedById == Body.Id;
		const double Far = bHolding ? 0.0 : Distance(Body.Position, Object.Position);
		const bool bNextDoor = Far <= SightRange && CanReach(Body.Area, Body.Position, Object.Area, Object.Position);

		if (Type.DangerRange > 0.0 && bNextDoor)
		{
			const double Gap = Far - Type.Radius - BodyRadius;
			const double Closeness = Clamp(1.0 - Gap / Type.DangerRange, 0.0, 1.0);
			if (Closeness > Body.Danger)
			{
				Body.Danger = Closeness;
			}
			if (Gap <= 0.0)
			{
				Body.TouchPainPerSecond += Type.TouchPainPerSecond;
				Body.TouchHealthPerSecond += Type.TouchHealthPerSecond;
			}
			// A hazard this close is felt, in view or not, asleep or awake.
			if (Closeness > 0.0)
			{
				Notice(Type.Kind, Far, bNextDoor && Far <= Reach + Type.Radius, Object.Id, SimWorld::NoCreature, Object.Position);
			}
		}

		const bool bTouching = bHolding || (bNextDoor && Far <= Reach + Type.Radius);
		const bool bSeen = !bAsleep && Object.CarriedById != Body.Id
			&& bNextDoor && InCone(Cone, Body.Position, Object.Position, Far);
		if (bTouching || bSeen)
		{
			Notice(Type.Kind, Far, bTouching, Object.Id, SimWorld::NoCreature, Object.Position);
		}
	}

	// Other creatures. One that would like to mate has eyes only for its partner, if that is near and would like to as well.
	const FWorldCreature* const Partner = GetPartner(Body);
	const bool bOnlyPartner = Partner != nullptr && Body.Creature.IsReadyToMate() && Partner->Creature.IsReadyToMate()
		&& Distance(Body.Position, Partner->Position) <= SightRange && CanSee(Body.Area, Body.Position, Body.Facing, Partner->Area, Partner->Position, SightRange, Pi);
	for (const FWorldCreature& Other : Creatures)
	{
		if (Other.Id == Body.Id || Other.Creature.IsDead())
		{
			continue;
		}
		const double Far = Distance(Body.Position, Other.Position);
		const bool bNextDoor = Far <= SightRange && CanReach(Body.Area, Body.Position, Other.Area, Other.Position);
		const bool bTouching = bNextDoor && Far <= Reach + BodyRadius;
		const bool bSeen = !bAsleep && bNextDoor && InCone(Cone, Body.Position, Other.Position, Far);
		if ((bTouching || bSeen) && (!bOnlyPartner || Other.Id == Partner->Id))
		{
			Notice(EObjectKind::Creature, Far, bTouching, SimWorld::NoObject, Other.Id, Other.Position);
		}
		if (bNextDoor && Far <= Rules.CompanyRange)
		{
			Body.bHasCompany = true;
		}
	}

	// A Snaggle.
	for (int Index = 0; Index < GetSnaggleCount(); ++Index)
	{
		const FSnaggle& Snaggle = Snaggles[Idx(Index)];
		const double Far = Distance(Body.Position, Snaggle.Position);
		const bool bNextDoor = Far <= SightRange && CanReach(Body.Area, Body.Position, Snaggle.Area, Snaggle.Position);
		const bool bTouching = bNextDoor && Far <= Reach + SimWorld::SnaggleRadius;
		if (bTouching || (!bAsleep && bNextDoor && InCone(Cone, Body.Position, Snaggle.Position, Far)))
		{
			Notice(EObjectKind::Critter, Far, bTouching, SimWorld::NoObject, SimWorld::NoCreature, Snaggle.Position);
		}
	}

	// The hand. A creature knows where it is only when it is in view or in
	// reach, or for a moment after the creature was called by name.
	bool bSeesHand = false;
	if (Hand.bPresent)
	{
		const double Far = Distance(Body.Position, Hand.Position);
		const bool bNextDoor = Far <= SightRange && CanReach(Body.Area, Body.Position, Hand.Area, Hand.Position);
		const bool bTouching = bNextDoor && Far <= Reach + HandRadius;
		const bool bSeen = !bAsleep && bNextDoor && InCone(Cone, Body.Position, Hand.Position, Far);
		const bool bCalled = !bAsleep && (StepCount < Body.CalledUntilStep || StepCount < Body.BeaconUntilStep);
		if (bTouching || bSeen || bCalled)
		{
			Notice(EObjectKind::Hand, Far, bTouching, SimWorld::NoObject, SimWorld::NoCreature, Hand.Position);
			Body.Sensed[Idx(static_cast<int>(EObjectKind::Hand))].bHand = true;
		}
		bSeesHand = bSeen || bCalled;
	}

	// What the hand points at. A creature that sees the hand looks where it
	// points: that thing becomes the one of its kind the creature attends to.
	Body.PointedKind = -1;
	if (bSeesHand)
	{
		if (Hand.PointingAtObjectId != SimWorld::NoObject)
		{
			const FWorldObject* Shown = FindObject(Hand.PointingAtObjectId);
			if (Shown != nullptr && !Shown->bRemoved)
			{
				const FObjectType& Type = Types[Idx(Shown->Type)];
				const double Far = Distance(Body.Position, Shown->Position);
				FSensedKind& Sense = Body.Sensed[Idx(static_cast<int>(Type.Kind))];
				double Nearness = 1.0 - Far / SightRange;
				Sense.Nearness = Nearness > FaintestNearness ? Nearness : FaintestNearness;
				Sense.ObjectId = Shown->Id;
				Sense.CreatureId = SimWorld::NoCreature;
				Sense.bTouching = Far <= Reach + Type.Radius && CanReach(Body.Area, Body.Position, Shown->Area, Shown->Position);
				Sense.bSmellOnly = false;
				Sense.bHand = false;
				Sense.Position = Shown->Position;
				Body.PointedKind = static_cast<int>(Type.Kind);
			}
		}
		else if (Hand.PointingAtCreatureId != SimWorld::NoCreature && Hand.PointingAtCreatureId != Body.Id)
		{
			const FWorldCreature* Shown = FindCreature(Hand.PointingAtCreatureId);
			if (Shown != nullptr && !Shown->Creature.IsDead())
			{
				const double Far = Distance(Body.Position, Shown->Position);
				FSensedKind& Sense = Body.Sensed[Idx(static_cast<int>(EObjectKind::Creature))];
				double Nearness = 1.0 - Far / SightRange;
				Sense.Nearness = Nearness > FaintestNearness ? Nearness : FaintestNearness;
				Sense.ObjectId = SimWorld::NoObject;
				Sense.CreatureId = Shown->Id;
				Sense.bTouching = Far <= Reach + BodyRadius && CanReach(Body.Area, Body.Position, Shown->Area, Shown->Position);
				Sense.bSmellOnly = false;
				Sense.bHand = false;
				Sense.Position = Shown->Position;
				Body.PointedKind = static_cast<int>(EObjectKind::Creature);
			}
		}
	}

	// Smell: what it cannot see or touch but the air carries.
	if (!bAsleep)
	{
		const FArea& Here = GetArea(Body.Area);
		for (int Smell = 0; Smell < SimWorld::SmellCount; ++Smell)
		{
			FSensedKind& Sense = Body.Sensed[Idx(static_cast<int>(KindOfSmell(Smell)))];
			const double Level = Here.Smell[Idx(Smell)];
			if (Sense.Nearness > 0.0 || Level < Genes.Senses.SmellThreshold)
			{
				continue;
			}
			if (Smell == static_cast<int>(ESmell::Creature))
			{
				// Its own area always smells of itself. It smells other creatures
				// only where the smell is stronger next door.
				bool bStrongerNextDoor = false;
				for (int Link = 0; Link < GetLinkCount(); ++Link)
				{
					const FAreaLink& Join = Links[Idx(Link)];
					if (!Join.bShut && (Join.AreaA == Body.Area || Join.AreaB == Body.Area)
						&& GetArea(OtherSide(Link, Body.Area)).Smell[Idx(Smell)] > Level)
					{
						bStrongerNextDoor = true;
					}
				}
				if (!bStrongerNextDoor)
				{
					continue;
				}
			}
			const double Nearness = Rules.SmellNearness * Level;
			Sense.Nearness = Nearness > FaintestNearness ? Nearness : FaintestNearness;
			Sense.bSmellOnly = true;
			Sense.Position = Body.Position;
		}
	}

	// A kind that comes into its senses after a while away is new for a moment.
	const std::int64_t NewAfter = StepsFor(Rules.NewAfterSeconds);
	for (int Kind = 0; Kind < SimTypes::ObjectKindCount; ++Kind)
	{
		if (Body.Sensed[Idx(Kind)].Nearness > 0.0)
		{
			if (StepCount - Body.LastSensedStep[Idx(Kind)] > NewAfter)
			{
				Body.NewUntilStep[Idx(Kind)] = StepCount + StepsFor(Rules.NewLastsSeconds);
			}
			Body.LastSensedStep[Idx(Kind)] = StepCount;
		}
	}
}

void FWorld::Hurt(FWorldCreature& Body, EObjectKind ByKind)
{
	Body.HurtUntilStep[Idx(static_cast<int>(ByKind))] = StepCount + StepsFor(Rules.HurtLastsSeconds);
}

void FWorld::LetGo(FWorldCreature& Body)
{
	if (Body.CarryingId == SimWorld::NoObject)
	{
		return;
	}
	FWorldObject* Held = FindObjectMutable(Body.CarryingId);
	if (Held != nullptr)
	{
		Held->CarriedById = SimWorld::NoCreature;
		const double Ahead = ThingShare * Types[Idx(Held->Type)].Radius + BeforeFeet * Body.Creature.GetGenes().Body.Size;
		Held->Position = KeepOffWalls(Body.Area, Body.Position, FVec2{Body.Position.X + Ahead * std::cos(Body.Facing), Body.Position.Y + Ahead * std::sin(Body.Facing)}, HalfWall + ThingShare * Types[Idx(Held->Type)].Radius);
		Held->Area = Body.Area;
	}
	Body.CarryingId = SimWorld::NoObject;
}

// ---------------------------------------------------------------- one creature's step

void FWorld::StepCreature(FWorldCreature& Body)
{
	FCreature& Creature = Body.Creature;
	if (Creature.IsDead())
	{
		// However it died, what it carried is left where it fell.
		LetGo(Body);
		return;
	}

	UpdateSenses(Body);

	// What the world tells the creature.
	FCreatureSenses Senses;
	Senses.bInWorld = true;
	for (int Kind = 0; Kind < SimTypes::ObjectKindCount; ++Kind)
	{
		const FSensedKind& Sense = Body.Sensed[Idx(Kind)];
		Senses.Nearness[Idx(Kind)] = Sense.Nearness;
		if (!(Sense.Nearness > 0.0))
		{
			continue;
		}

		// Attention: a thing pulls harder when it is moving, new, or has just hurt the creature.
		double Pull = 0.0;
		bool bMoving = false;
		if (Sense.ObjectId != SimWorld::NoObject)
		{
			const FWorldObject* Object = FindObject(Sense.ObjectId);
			bMoving = Object != nullptr && Object->MovedAtStep >= StepCount - 1;
		}
		else if (Sense.CreatureId != SimWorld::NoCreature)
		{
			const FWorldCreature* Other = FindCreature(Sense.CreatureId);
			bMoving = Other != nullptr && Other->bWalkedLastStep;
		}
		if (bMoving)
		{
			Pull += Rules.MovingPull;
		}
		if (StepCount < Body.NewUntilStep[Idx(Kind)])
		{
			Pull += Rules.NewPull;
		}
		if (StepCount < Body.HurtUntilStep[Idx(Kind)])
		{
			Pull += Rules.HurtPull;
		}
		if (Kind == static_cast<int>(EObjectKind::Hazard))
		{
			Pull += Rules.DangerPull * Body.Danger;
		}
		if (Sense.bHand)
		{
			if (Hand.MovedAtStep >= StepCount - 1)
			{
				Pull += Rules.MovingPull;
			}
			if (StepCount < Body.CalledUntilStep)
			{
				Pull += Rules.CallPull;
			}
		}
		if (Kind == Body.PointedKind)
		{
			Pull += Rules.PointPull;
		}
		Senses.ExtraPull[Idx(Kind)] = Pull;
	}

	const FSensedKind& Bed = Body.Sensed[Idx(static_cast<int>(EObjectKind::Bed))];
	Senses.bOnBed = Bed.Nearness > 0.0 && Bed.bTouching;
	Senses.bWalked = Body.bWalkedLastStep;
	Senses.Danger = Body.Danger;
	Senses.Darkness = 1.0 - GetArea(Body.Area).Light;

	// A creature that chose to sleep on a bed it can see walks to the bed first.
	const bool bHeadingForBed = Creature.GetAction() == EAction::Sleep
		&& Creature.GetFocusKind() == static_cast<int>(EObjectKind::Bed)
		&& Bed.Nearness > 0.0 && !Bed.bSmellOnly && !Bed.bTouching;
	// Nor does one fall asleep in the middle of a game without being tired.
	const bool bPlaysOn = Body.PlaysWithId != SimWorld::NoCreature && Creature.GetChemistry().GetDrive(EDrive::Tiredness) < PlaysOnBelowTired;
	FDearOne SleepPlace;
	double SleepFacing = 0.0;
	Senses.bMaySleep = !bHeadingForBed && !bPlaysOn && !FindSleepPlace(Body, SleepPlace, SleepFacing);

	// Touching a hazard hurts.
	if (Body.TouchPainPerSecond > 0.0 || Body.TouchHealthPerSecond > 0.0)
	{
		Creature.GetChemistry().Add(EChemical::Pain, Body.TouchPainPerSecond * Dt);
		Creature.GetChemistry().Add(EChemical::Health, -Body.TouchHealthPerSecond * Dt);
		Hurt(Body, EObjectKind::Hazard);
	}

	// Company lowers boredom a little.
	if (Body.bHasCompany)
	{
		Creature.GetChemistry().Add(EChemical::Boredom, -Creature.GetGenes().Reactions.CompanyBoredomReliefPerSecond * Dt);
	}

	Creature.Step(Senses);

	Body.bWalkedLastStep = false;
	if (Creature.IsDead())
	{
		LetGo(Body);
		return;
	}
	if (Body.ActWaitSteps > 0)
	{
		--Body.ActWaitSteps;
	}
	if (Body.SpeakWaitSteps > 0)
	{
		--Body.SpeakWaitSteps;
	}
	UpdateWeakness(Body);
	if (Creature.IsSleeping())
	{
		Body.UpAtStep = StepCount + StepsFor(WakesSeconds);
	}
	if (!Creature.IsSleeping())
	{
		if (!Comfort(Body) && !Scold(Body) && !Embrace(Body) && !Play(Body))
		{
			CarryOutAction(Body);
			FollowParent(Body);
		}
	}
	else if (Body.PlaysWithId != SimWorld::NoCreature)
	{
		EndPlay(Body);
	}

	// What it carries goes where it goes.
	if (Body.CarryingId != SimWorld::NoObject)
	{
		FWorldObject* Held = FindObjectMutable(Body.CarryingId);
		if (Held == nullptr)
		{
			Body.CarryingId = SimWorld::NoObject;
		}
		else
		{
			if (Body.bWalkedLastStep)
			{
				Held->MovedAtStep = StepCount;
			}
			Held->Position = Body.Position;
			Held->Area = Body.Area;
		}
	}
}

// ---------------------------------------------------------------- walking

// What a weak body does whatever the brain has chosen (scope doc, Step 8):
// it stops for breath, and it calls out its hunger or its pain.
void FWorld::UpdateWeakness(FWorldCreature& Body)
{
	const double Weakness = Body.Creature.GetWeakness();
	if (Body.BreathStepsLeft > 0)
	{
		--Body.BreathStepsLeft;
	}
	if (Weakness <= 0.0)
	{
		Body.WalkedStepsSinceBreath = 0;
		Body.StepsSinceCall = 0;
		return;
	}
	if (Body.Creature.IsSleeping())
	{
		return;
	}
	const FReactionGenes& Reactions = Body.Creature.GetGenes().Reactions;
	++Body.StepsSinceCall;
	if (Body.SpeakWaitSteps <= 0 && Body.StepsSinceCall * Weakness >= Reactions.WeakCallSecondsAtWorst * FSimClock::StepsPerSecond)
	{
		// With no need strong enough to speak of it stays quiet, and is asked again next time.
		Body.StepsSinceCall = 0;
		CreatureSpeaks(Body, true);
	}
}

bool FWorld::AreKin(int IdA, int IdB) const
{
	const FLifeRecord* A = FindRecord(IdA);
	const FLifeRecord* B = FindRecord(IdB);
	if (A == nullptr || B == nullptr)
	{
		return false;
	}
	const auto Same = [](int One, int Other) { return One != SimWorld::NoCreature && One == Other; };
	return Same(A->MotherId, IdB) || Same(A->FatherId, IdB) || Same(B->MotherId, IdA) || Same(B->FatherId, IdA)
		|| Same(A->MotherId, B->MotherId) || Same(A->FatherId, B->FatherId);
}

const FWorldCreature* FWorld::FindDeathNear(const FWorldCreature& Body, double Seconds, double KinSeconds) const
{
	const FWorldCreature* Found = nullptr;
	double Nearest = SeesDeathWithin;
	for (const FWorldCreature& Other : Creatures)
	{
		if (!Other.Creature.IsDead() || Other.Id == Body.Id || Other.DeadSeconds >= (Seconds > KinSeconds ? Seconds : KinSeconds))
		{
			continue;
		}
		const double Far = Distance(Body.Position, Other.Position);
		if (Far <= Nearest && CanReach(Body.Area, Body.Position, Other.Area, Other.Position)
			&& (Other.DeadSeconds < Seconds || AreKin(Body.Id, Other.Id) || Body.PartnerId == Other.Id))
		{
			Nearest = Far;
			Found = &Other;
		}
	}
	return Found;
}

// Whether its legs will carry it this step. A weak creature that has walked
// as long as it can stands still until it has its breath back.
bool FWorld::CanWalk(FWorldCreature& Body)
{
	// A mother keeps still to lay her egg, unless she is afraid.
	if (Body.Creature.IsLaying() && Body.Creature.GetChemistry().GetDrive(EDrive::Fear) < 0.4)
	{
		return false;
	}
	// One that sees another die stands by it for a moment, unless it is afraid.
	if (Body.Creature.GetChemistry().GetDrive(EDrive::Fear) < 0.4 && FindDeathNear(Body, StandsByDeadSeconds, StandsByKinSeconds) != nullptr)
	{
		return false;
	}
	if (StepCount < Body.UpAtStep - (Body.Creature.GetChemistry().GetDrive(EDrive::Fear) < 0.4 ? 0 : StepsFor(WakesSeconds - WakesAfraidSeconds)))
	{
		return false;
	}
	if (Body.BreathStepsLeft > 0)
	{
		return false;
	}
	const double Weakness = Body.Creature.GetWeakness();
	if (Weakness <= 0.0)
	{
		return true;
	}
	const FReactionGenes& Reactions = Body.Creature.GetGenes().Reactions;
	++Body.WalkedStepsSinceBreath;
	if (Body.WalkedStepsSinceBreath * Weakness >= Reactions.WeakWalkSecondsAtWorst * FSimClock::StepsPerSecond)
	{
		Body.WalkedStepsSinceBreath = 0;
		Body.BreathStepsLeft = StepsFor(Reactions.WeakBreathSeconds);
	}
	return true;
}

bool FWorld::WalkStraight(FWorldCreature& Body, FVec2 Goal, double StopWithin)
{
	const double Dx = Goal.X - Body.Position.X;
	const double Dy = Goal.Y - Body.Position.Y;
	const double Far = std::sqrt(Dx * Dx + Dy * Dy);
	if (Far > 1e-6)
	{
		Body.Facing = std::atan2(Dy, Dx);
	}
	if (Far <= StopWithin + 1e-6) // A rounding error short is there.
	{
		return true;
	}
	if (!CanWalk(Body))
	{
		return false;
	}
	const double Room = Far - StopWithin;
	double Move = WalkSpeedOf(Body) * Dt;
	if (Move > Room)
	{
		Move = Room;
	}
	if (Move > 0.0)
	{
		FVec2 Next = Body.Position;
		Next.X += Dx / Far * Move;
		Next.Y += Dy / Far * Move;
		Body.Position = KeepOffWalls(Body.Area, Body.Position, Next, HalfWall + BesideWall * Body.Creature.GetGenes().Body.Size);
		Body.MetresWalked += Move;
		Body.bWalkedLastStep = true;
	}
	return Room - Move <= 1e-9;
}

bool FWorld::WalkToward(FWorldCreature& Body, int GoalArea, FVec2 Goal, double StopWithin)
{
	if (GoalArea == Body.Area || GoalArea < 0 || GoalArea >= GetAreaCount())
	{
		return WalkStraight(Body, Goal, StopWithin);
	}
	// Already close enough, across an opening.
	if (Distance(Body.Position, Goal) <= StopWithin && FindLink(Body.Area, GoalArea) >= 0)
	{
		return true;
	}
	const int Link = NextLinkToward(Body.Area, GoalArea);
	if (Link < 0)
	{
		return false; // There is no way there.
	}
	if (WalkStraight(Body, CrossingPoint(Link, Body.Position, Goal), 0.02))
	{
		Body.Area = OtherSide(Link, Body.Area);
	}
	return false;
}

void FWorld::WalkAwayFrom(FWorldCreature& Body, FVec2 Danger)
{
	if (!CanWalk(Body))
	{
		return;
	}
	double Dx = Body.Position.X - Danger.X;
	double Dy = Body.Position.Y - Danger.Y;
	double Far = std::sqrt(Dx * Dx + Dy * Dy);
	if (Far < 1e-6)
	{
		// Right on top of it: go the way it is facing.
		Dx = std::cos(Body.Facing);
		Dy = std::sin(Body.Facing);
		Far = 1.0;
	}
	const double Move = WalkSpeedOf(Body) * Dt;
	FVec2 Next = Body.Position;
	Next.X += Dx / Far * Move;
	Next.Y += Dy / Far * Move;
	const double OffWall = HalfWall + BesideWall * Body.Creature.GetGenes().Body.Size;
	const FVec2 Wanted = Next;
	Next = KeepOffWalls(Body.Area, Body.Position, Next, OffWall);

	// Against a wall it slides along it, away from the danger.
	const double Moved = Distance(Body.Position, Next);
	if (Moved < Move * 0.5)
	{
		const bool bPinnedX = std::fabs(Next.X - Wanted.X) > 1e-9;
		FVec2 Slide = Body.Position;
		if (bPinnedX)
		{
			Slide.Y += (Dy >= 0.0 ? Move : -Move);
		}
		else
		{
			Slide.X += (Dx >= 0.0 ? Move : -Move);
		}
		Next = KeepOffWalls(Body.Area, Body.Position, Slide, OffWall);
	}

	const double Walked = Distance(Body.Position, Next);
	if (Walked > 1e-9)
	{
		Body.Facing = std::atan2(Next.Y - Body.Position.Y, Next.X - Body.Position.X);
		Body.Position = Next;
		Body.MetresWalked += Walked;
		Body.bWalkedLastStep = true;
	}
}

bool FWorld::FindDearOne(const FWorldCreature& Body, FDearOne& Out) const
{
	if (Body.Creature.GetStage() == ELifeStage::Baby)
	{
		const FLifeRecord* Record = FindRecord(Body.Id);
		const FWorldCreature* Parent = Record != nullptr ? FindCreature(Record->MotherId) : nullptr;
		if (Record != nullptr && (Parent == nullptr || Parent->Creature.IsDead()))
		{
			Parent = FindCreature(Record->FatherId);
		}
		if (Parent == nullptr || Parent->Creature.IsDead())
		{
			return false;
		}
		Out.Area = Parent->Area;
		Out.Position = Parent->Position;
		Out.CreatureId = Parent->Id;
		return true;
	}
	bool bFound = false;
	double Nearest = 0.0;
	for (const FWorldEgg& Egg : Eggs)
	{
		const FWorldObject* Shell = Egg.MotherId == Body.Id || Egg.FatherId == Body.Id ? FindObject(Egg.ObjectId) : nullptr;
		if (Shell == nullptr)
		{
			continue;
		}
		const double Far = Distance(Body.Position, Shell->Position);
		if (!bFound || Far < Nearest)
		{
			Nearest = Far;
			Out.Area = Shell->Area;
			Out.Position = Shell->Position;
			Out.CreatureId = SimWorld::NoCreature;
			bFound = true;
		}
	}
	return bFound;
}

bool FWorld::FindWhomToFollow(const FWorldCreature& Body, FDearOne& Out) const
{
	if (FindDearOne(Body, Out))
	{
		return true;
	}
	if (Body.Creature.GetStage() != ELifeStage::Baby)
	{
		return false;
	}
	// Nobody looks after it. It tags along with the next older one that is alone as well, and the oldest leads.
	const FWorldCreature* Ahead = nullptr;
	for (const FWorldCreature& Other : Creatures)
	{
		FDearOne Parent;
		if (Other.Id < Body.Id && (Ahead == nullptr || Other.Id > Ahead->Id) && Other.Creature.GetStage() == ELifeStage::Baby
			&& !Other.Creature.IsDead() && !FindDearOne(Other, Parent))
		{
			Ahead = &Other;
		}
	}
	if (Ahead == nullptr)
	{
		return false;
	}
	Out.Area = Ahead->Area;
	Out.Position = Ahead->Position;
	Out.CreatureId = Ahead->Id;
	return true;
}

bool FWorld::FindSleepPlace(const FWorldCreature& Body, FDearOne& Out, double& OutFacing) const
{
	OutFacing = Body.Facing;
	const EAction Action = Body.Creature.GetAction();
	const FChemistry& Chemistry = Body.Creature.GetChemistry();
	const bool bKeepsToIt = StepCount < Body.BedUntilStep && Chemistry.GetDrive(EDrive::Hunger) < KeepsToBedHunger;
	const bool bWants = Action == EAction::Sleep || (Action == EAction::Rest && (bKeepsToIt || Chemistry.GetDrive(EDrive::Tiredness) >= RestsInBedFrom))
		|| (Action == EAction::Wander && bKeepsToIt);
	if (!bWants || Body.Creature.IsSleeping() || Body.Creature.IsDead() || Body.Creature.IsLaying()
		|| Chemistry.GetDrive(EDrive::Tiredness) < Body.Creature.GetGenes().SleepNeedsTiredness || Chemistry.GetDrive(EDrive::Hunger) > 0.5
		|| Chemistry.GetDrive(EDrive::Fear) > 0.4 || Chemistry.GetDrive(EDrive::Pain) > 0.4 || Body.PlaysWithId != SimWorld::NoCreature)
	{
		return false;
	}
	// A baby stays with its parent, and a parent with its egg.
	FDearOne Dear;
	if (FindWhomToFollow(Body, Dear))
	{
		return false;
	}
	const bool bDark = Daylight < DarkBelow;
	const double Up = GetFloorHeight(Body.Area, Body.Position);
	const auto IsWay = [&](int Area, FVec2 Place)
	{
		return (Area == Body.Area || NextLinkToward(Body.Area, Area) >= 0) && std::fabs(GetFloorHeight(Area, Place) - Up) < 1.0;
	};
	double Nearest = bDark ? BedWithinByNight : BedWithinByDay;
	bool bFound = false;
	const FWorldCreature* const Partner = GetPartner(Body);
	const bool bPartner = Partner != nullptr && Partner->Creature.IsSleeping() && Distance(Body.Position, Partner->Position) < Nearest && IsWay(Partner->Area, Partner->Position);
	const auto IsWithPartner = [&](FVec2 Place) { return bPartner && Distance(Place, Partner->Position) < 0.8; };
	bool bWithPartner = false;
	for (const FWorldObject& Object : Objects)
	{
		if (Object.bRemoved || Object.bInHand || Types[Idx(Object.Type)].Kind != EObjectKind::Bed || (bWithPartner || (!IsWithPartner(Object.Position) && Distance(Body.Position, Object.Position) >= Nearest)) || !IsWay(Object.Area, Object.Position))
		{
			continue;
		}
		double NearestPlace = 1e9;
		for (int Place = 0; Place < SleepPlaces; ++Place)
		{
			const double Way = 2.0 * Pi * Place / SleepPlaces;
			const FVec2 At{Object.Position.X + SleepPlaceOff * std::cos(Way), Object.Position.Y + SleepPlaceOff * std::sin(Way)};
			bool bFree = Distance(Body.Position, At) < NearestPlace;
			for (std::size_t Index = 0; bFree && Index < Creatures.size(); ++Index)
			{
				const FWorldCreature& Other = Creatures[Index];
				bFree = Other.Id == Body.Id || !(Other.Creature.IsSleeping() || Other.Creature.IsDead()) || Distance(Other.Position, At) > 0.35;
			}
			if (bFree)
			{
				NearestPlace = Distance(Body.Position, At);
				Nearest = Distance(Body.Position, Object.Position);
				Out.Area = Object.Area;
				Out.Position = At;
				OutFacing = WrapAngle(Way + Pi); // To the middle. One that lies on its side then lies along the rim, and no head hangs over it.
				Out.CreatureId = SimWorld::NoCreature;
				bFound = true;
				bWithPartner = IsWithPartner(Object.Position);
			}
		}
	}
	if (bFound)
	{
		return Distance(Body.Position, Out.Position) > AtSleepPlace;
	}
	if (!bDark)
	{
		return false;
	}
	Nearest = SleeperWithin;
	for (const FWorldCreature& Other : Creatures)
	{
		const double Far = Distance(Body.Position, Other.Position);
		if (Other.Id != Body.Id && Far < Nearest && Other.Creature.IsSleeping() && !Other.Creature.IsDead() && IsWay(Other.Area, Other.Position))
		{
			Nearest = bPartner && Other.Id == Partner->Id ? 0.0 : Far; // Nobody is nearer to it than its partner.
			const double Share = Far > BesideSleeper ? BesideSleeper / Far : 1.0;
			Out.Area = Other.Area;
			Out.Position = FVec2{Other.Position.X + Share * (Body.Position.X - Other.Position.X), Other.Position.Y + Share * (Body.Position.Y - Other.Position.Y)};
			Out.CreatureId = Other.Id;
			bFound = true;
		}
	}
	return bFound && Distance(Body.Position, Out.Position) > AtSleepPlace;
}

int FWorld::FindGameToWatch(const FWorldCreature& Body) const
{
	if (Body.Creature.IsSleeping() || Body.Creature.IsDead())
	{
		return -1;
	}
	for (int Index = 0; Index < GetSnaggleCount(); ++Index)
	{
		const FSnaggle& Snaggle = GetSnaggleAt(Index);
		if (Snaggle.Doing == ESnaggleDoing::Playing && Distance(Body.Position, Snaggle.Position) > WatchesFrom
			&& CanSee(Body.Area, Body.Position, Body.Facing, Snaggle.Area, Snaggle.Position, WatchesWithin, Pi))
		{
			return Index;
		}
	}
	return -1;
}

const FWorldCreature* FWorld::FindCompany(const FWorldCreature& Body) const
{
	const ELifeStage Stage = Body.Creature.GetStage();
	if ((Stage != ELifeStage::Child && Stage != ELifeStage::Old) || !IsAtEase(Body)
		|| (Stage == ELifeStage::Child && (StepCount / FSimClock::StepsPerSecond + 37 * static_cast<std::int64_t>(Body.Id)) % CompanyRoundSeconds >= CompanySeconds))
	{
		return nullptr;
	}
	const FWorldCreature* Found = nullptr;
	double Nearest = Stage == ELifeStage::Child ? CompanyWithin : WaitsForChildWithin;
	for (const FWorldCreature& Other : Creatures)
	{
		const double Far = Distance(Body.Position, Other.Position);
		if (Far >= Nearest || Other.Creature.GetStage() != (Stage == ELifeStage::Child ? ELifeStage::Old : ELifeStage::Child))
		{
			continue;
		}
		if (Stage == ELifeStage::Child ? IsAtEase(Other) && CanReach(Body.Area, Body.Position, Other.Area, Other.Position) : FindCompany(Other) == &Body)
		{
			Found = &Other;
			Nearest = Far;
		}
	}
	return Found;
}

bool FWorld::FindKnownFood(const FWorldCreature& Body, FDearOne& Out) const
{
	if (Body.Creature.GetStage() != ELifeStage::Old || Body.Creature.GetChemistry().GetDrive(EDrive::Hunger) < OldOneGoesWhen)
	{
		return false;
	}
	double Nearest = OldOneKnowsWithin;
	bool bFound = false;
	for (const FWorldObject& Object : Objects)
	{
		if (Object.bRemoved || Object.bInHand || Object.CarriedById != SimWorld::NoCreature || Object.BitesLeft <= 0)
		{
			continue;
		}
		const EObjectKind Kind = Types[Idx(Object.Type)].Kind;
		const double Far = Distance(Body.Position, Object.Position);
		if ((Kind == EObjectKind::Food || Kind == EObjectKind::Fruit) && Far < Nearest
			&& (Object.Area == Body.Area || NextLinkToward(Body.Area, Object.Area) >= 0))
		{
			bFound = true;
			Nearest = Far;
			Out.Area = Object.Area;
			Out.Position = Object.Position;
		}
	}
	return bFound;
}

bool FWorld::FindFriend(const FWorldCreature& Body, FDearOne& Out) const
{
	double Nearest = 0.0;
	bool bFound = false;
	for (const FWorldCreature& Other : Creatures)
	{
		if (Other.Id == Body.Id || !IsYoung(Other) || Other.Creature.IsDead() || Other.Creature.IsSleeping()
			|| (Other.Area != Body.Area && NextLinkToward(Body.Area, Other.Area) < 0))
		{
			continue;
		}
		const double Far = Distance(Body.Position, Other.Position);
		if (!bFound || Far < Nearest)
		{
			bFound = true;
			Nearest = Far;
			Out.Area = Other.Area;
			Out.Position = Other.Position;
			Out.CreatureId = Other.Id;
		}
	}
	return bFound;
}

void FWorld::KeepApart()
{
	const std::size_t Count = Creatures.size();
	for (std::size_t First = 0; First < Count; ++First)
	{
		for (std::size_t Second = First + 1; Second < Count; ++Second)
		{
			FWorldCreature& A = Creatures[First];
			FWorldCreature& B = Creatures[Second];
			const double Dx = B.Position.X - A.Position.X;
			const double Dy = B.Position.Y - A.Position.Y;
			if (std::fabs(Dx) > 1.0 || std::fabs(Dy) > 1.0)
			{
				continue;
			}
			const double Apart = StandsApart * (A.Creature.GetGenes().Body.Size + B.Creature.GetGenes().Body.Size);
			const double Far = std::hypot(Dx, Dy);
			if (Far >= Apart || !CanReach(A.Area, A.Position, B.Area, B.Position))
			{
				continue;
			}
			// One that sleeps, gets up, lies dead or lays stays where it is, and one that is
			// busy with something stays if the other can go.
			const auto Stays = [this](const FWorldCreature& Body) { return StepCount < Body.UpAtStep || Body.Creature.IsDead() || Body.Creature.IsSleeping() || Body.Creature.IsLaying(); };
			const auto Busy = [](const FWorldCreature& Body) { return Body.ActWaitSteps > 0; };
			const bool bMovesA = !Stays(A) && (!Busy(A) || Busy(B) || Stays(B));
			const bool bMovesB = !Stays(B) && (!Busy(B) || Busy(A) || Stays(A));
			// On the very same spot, any way will do, as long as it is always the same.
			const double Way = 2.4 * static_cast<double>(A.Id);
			const double Ux = Far > 1e-6 ? Dx / Far : std::cos(Way);
			const double Uy = Far > 1e-6 ? Dy / Far : std::sin(Way);
			const double Gap = bMovesA && bMovesB ? 0.5 * (Apart - Far) : Apart - Far;
			const double Move = Gap < StepsAsideSpeed * Dt ? Gap : StepsAsideSpeed * Dt;
			// One that walks goes past on its right, and does not just push.
			const auto StepAside = [this, Move](FWorldCreature& Body, double AwayX, double AwayY)
			{
				const double Aside = Body.bWalkedLastStep ? 1.0 : 0.0;
				Body.Position = ClampToArea(Body.Area, FVec2{Body.Position.X + Move * (AwayX + Aside * std::sin(Body.Facing)),
					Body.Position.Y + Move * (AwayY - Aside * std::cos(Body.Facing))});
			};
			if (bMovesA)
			{
				StepAside(A, -Ux, -Uy);
			}
			if (bMovesB)
			{
				StepAside(B, Ux, Uy);
			}
		}
	}
}

bool FWorld::IsWedged(const FWorldCreature& Body, const FVec2& Thing) const
{
	const double AlongX = std::cos(Body.Facing);
	const double AlongY = std::sin(Body.Facing);
	const auto IsAhead = [&](const FVec2& Of)
	{
		return (Of.X - Body.Position.X) * AlongX + (Of.Y - Body.Position.Y) * AlongY > 0.0;
	};
	if (!Body.bWalkedLastStep || Body.Creature.GetAction() != EAction::Wander || !IsAhead(Thing))
	{
		return false;
	}
	constexpr double Touch = 0.05;
	for (const FWorldCreature& Other : Creatures)
	{
		const double Apart = StandsApart * (Body.Creature.GetGenes().Body.Size + Other.Creature.GetGenes().Body.Size) + Touch;
		if (Other.Id != Body.Id && Other.Area == Body.Area && !Other.bWalkedLastStep && Distance(Other.Position, Body.Position) < Apart && IsAhead(Other.Position))
		{
			return true;
		}
	}
	for (const FWorldObject& Object : Objects)
	{
		if (Object.bRemoved || Object.Area != Body.Area || Object.CarriedById != SimWorld::NoCreature || Distance(Object.Position, Thing) < 1e-6)
		{
			continue;
		}
		const FObjectType& Type = Types[Idx(Object.Type)];
		const bool bSolid = Type.Kind == EObjectKind::Plant || Type.Kind == EObjectKind::Toy || Type.Kind == EObjectKind::Machine
			|| Type.Kind == EObjectKind::Switch || Type.Kind == EObjectKind::Gadget || Type.Kind == EObjectKind::Egg;
		if (bSolid && Distance(Object.Position, Body.Position) < ThingShare * Type.Radius + BesideThing * Body.Creature.GetGenes().Body.Size + Touch && IsAhead(Object.Position))
		{
			return true;
		}
	}
	return false;
}

void FWorld::KeepOutOfThings(FWorldCreature& Body)
{
	if (Body.Creature.IsDead() || Body.Creature.IsSleeping() || Body.Creature.IsLaying() || StepCount < Body.UpAtStep)
	{
		return;
	}
	for (const FWorldObject& Object : Objects)
	{
		const double Dx = Body.Position.X - Object.Position.X;
		const double Dy = Body.Position.Y - Object.Position.Y;
		if (std::fabs(Dx) > 1.5 || std::fabs(Dy) > 1.5 || Object.bRemoved || Object.Area != Body.Area || Object.CarriedById != SimWorld::NoCreature)
		{
			continue;
		}
		const FObjectType& Type = Types[Idx(Object.Type)];
		if (Type.Kind != EObjectKind::Plant && Type.Kind != EObjectKind::Toy && Type.Kind != EObjectKind::Machine
			&& Type.Kind != EObjectKind::Switch && Type.Kind != EObjectKind::Gadget && Type.Kind != EObjectKind::Egg)
		{
			continue; // It lies on a bed, goes through a door, and steps over food. A hazard is meant to hurt.
		}
		const double Apart = ThingShare * Type.Radius + BesideThing * Body.Creature.GetGenes().Body.Size;
		const double Far = std::hypot(Dx, Dy);
		if (Far >= Apart)
		{
			continue;
		}
		// Where a thing stands in a narrow opening it does not bar the way.
		bool bInOpening = false;
		for (const FAreaLink& Join : Links)
		{
			bInOpening = bInOpening || (Join.HalfWidth < 1.5 && (Join.AreaA == Body.Area || Join.AreaB == Body.Area) && Distance(Join.Point, Object.Position) < Apart + Join.HalfWidth);
		}
		if (bInOpening)
		{
			continue;
		}
		if (Body.bHasWanderGoal && ((Body.WanderArea == Body.Area && Distance(Body.WanderGoal, Object.Position) < Apart + 0.1) || IsWedged(Body, Object.Position)))
		{
			Body.bHasWanderGoal = false; // It would never get there.
		}
		const double Way = 2.4 * static_cast<double>(Body.Id);
		const double Ux = Far > 1e-6 ? Dx / Far : std::cos(Way);
		const double Uy = Far > 1e-6 ? Dy / Far : std::sin(Way);
		const double Most = (Body.bWalkedLastStep ? RoundThingsSpeed : StepsAsideSpeed) * Dt;
		const double Move = Apart - Far < Most ? Apart - Far : Most;
		// One that walks goes round on the side that it is on already.
		const double AlongX = std::cos(Body.Facing);
		const double AlongY = std::sin(Body.Facing);
		const double Side = Dx * -AlongY + Dy * AlongX >= 0.0 ? 1.0 : -1.0;
		const double Round = Body.bWalkedLastStep && Dx * AlongX + Dy * AlongY < 0.0 ? 0.5 * RoundThingsSpeed * Dt * Side : 0.0;
		Body.Position = ClampToArea(Body.Area, FVec2{Body.Position.X + Move * Ux - Round * AlongY, Body.Position.Y + Move * Uy + Round * AlongX});
	}
}

int FWorld::ComforterOf(const FWorldCreature& Baby) const
{
	const FCreature& Small = Baby.Creature;
	if (Small.GetStage() != ELifeStage::Baby || Small.IsDead() || Small.IsSleeping() || Baby.Danger > 0.0 || StepCount < Baby.CalledUntilStep)
	{
		return SimWorld::NoCreature;
	}
	const double Fear = Small.GetChemistry().GetDrive(EDrive::Fear);
	const double Pain = Small.GetChemistry().GetDrive(EDrive::Pain);
	FDearOne Dear;
	if ((Fear > Pain ? Fear : Pain) < SoothedAt || !FindDearOne(Baby, Dear))
	{
		return SimWorld::NoCreature;
	}
	const double Far = Distance(Baby.Position, Dear.Position);
	const FWorldCreature* Parent = FindCreature(Dear.CreatureId);
	if (Parent == nullptr || Far > ComfortWithin || ((Fear > Pain ? Fear : Pain) < UpsetFrom && Far > HoldsWithin + 0.05)
		|| (Parent->Area != Baby.Area && NextLinkToward(Baby.Area, Parent->Area) < 0))
	{
		return SimWorld::NoCreature;
	}
	// Soothed, it goes its way. It does not turn back at the next step for the first bit of pain.
	const double Toward = std::atan2(Dear.Position.Y - Baby.Position.Y, Dear.Position.X - Baby.Position.X);
	if ((Fear > Pain ? Fear : Pain) < UpsetAgainAt && std::cos(Baby.Facing - Toward) < 0.0)
	{
		return SimWorld::NoCreature;
	}
	const FChemistry& Big = Parent->Creature.GetChemistry();
	const bool bCan = !Parent->Creature.IsSleeping() && !Parent->Creature.IsLaying() && Parent->Danger <= 0.0 && Big.GetDrive(EDrive::Fear) < 0.4
		&& Big.GetDrive(EDrive::Hunger) < 0.8 && Big.GetDrive(EDrive::Tiredness) < 0.9 && StepCount >= Parent->CalledUntilStep;
	return bCan ? Parent->Id : SimWorld::NoCreature;
}

const FWorldCreature* FWorld::UpsetBabyOf(const FWorldCreature& Parent) const
{
	if (Parent.Creature.GetStage() == ELifeStage::Baby)
	{
		return nullptr;
	}
	const FWorldCreature* Nearest = nullptr;
	for (const FWorldCreature& Baby : Creatures)
	{
		if (Baby.Creature.GetStage() == ELifeStage::Baby && AreKin(Parent.Id, Baby.Id) && ComforterOf(Baby) == Parent.Id
			&& (Nearest == nullptr || Distance(Baby.Position, Parent.Position) < Distance(Nearest->Position, Parent.Position)))
		{
			Nearest = &Baby;
		}
	}
	return Nearest;
}

int FWorld::GetHeldId(const FWorldCreature& Body) const
{
	int OtherId = ComforterOf(Body);
	if (OtherId != SimWorld::NoCreature)
	{
		// With two upset at once, only the nearest is held.
		const FWorldCreature* Held = UpsetBabyOf(*FindCreature(OtherId));
		OtherId = Held != nullptr && Held->Id == Body.Id ? OtherId : SimWorld::NoCreature;
	}
	else if (const FWorldCreature* Baby = Body.Creature.IsDead() ? nullptr : UpsetBabyOf(Body))
	{
		OtherId = Baby->Id;
	}
	const FWorldCreature* Other = FindCreature(OtherId);
	const bool bHolds = Other != nullptr && CanReach(Body.Area, Body.Position, Other->Area, Other->Position) && Distance(Other->Position, Body.Position) <= HoldsWithin + 0.05;
	return bHolds ? OtherId : SimWorld::NoCreature;
}

bool FWorld::Comfort(FWorldCreature& Body)
{
	const int ParentId = ComforterOf(Body);
	const FWorldCreature* Other = ParentId != SimWorld::NoCreature ? FindCreature(ParentId) : UpsetBabyOf(Body);
	if (Other == nullptr)
	{
		return false;
	}
	if (Body.PlaysWithId != SimWorld::NoCreature)
	{
		EndPlay(Body);
	}
	WalkToward(Body, Other->Area, Other->Position, HoldsWithin);
	if (ParentId != SimWorld::NoCreature && GetHeldId(Body) == ParentId)
	{
		Body.Creature.GetChemistry().Add(EChemical::Fear, -ComfortFearPerSecond * Dt);
		Body.Creature.GetChemistry().Add(EChemical::Pain, -ComfortPainPerSecond * Dt);
	}
	return true;
}

bool FWorld::WaitsForBaby(FWorldCreature& Body) const
{
	// Half of the time, so that one that does not come does not keep her there.
	const bool bGoesOn = (StepCount / FSimClock::StepsPerSecond + 5 * static_cast<std::int64_t>(Body.Id)) % DearOneRoundSeconds >= DearOneStaysSeconds;
	if (bGoesOn || Body.Creature.GetStage() == ELifeStage::Baby)
	{
		return false;
	}
	for (const FWorldCreature& Baby : Creatures)
	{
		FDearOne Dear;
		if (Baby.Creature.GetStage() != ELifeStage::Baby || Baby.Creature.IsDead() || Baby.Creature.IsSleeping() || !FindDearOne(Baby, Dear) || Dear.CreatureId != Body.Id)
		{
			continue;
		}
		const double Far = Distance(Baby.Position, Body.Position);
		// One that looks round at it already waits until it is really there. With one distance for both she
		// went on and stopped at every step, and turned her head each time.
		const double Toward = std::atan2(Baby.Position.Y - Body.Position.Y, Baby.Position.X - Body.Position.X);
		const bool bWaits = std::cos(Body.Facing - Toward) > 0.95;
		if (Far > (bWaits ? WaitsUntil : WaitsFrom) && Far < (bWaits ? WaitsUpToStill : WaitsUpTo) && CanReach(Body.Area, Body.Position, Baby.Area, Baby.Position))
		{
			Body.Facing = Toward;
			return true;
		}
	}
	return false;
}

bool FWorld::MayPlay(const FWorldCreature& Body) const
{
	for (const FUtterance& Said : Utterances)
	{
		if (Said.SpeakerId == SimWorld::NoCreature && StepCount - Said.Step < StepsFor(3.0) && Distance(Said.Position, Body.Position) < PlayHearsWithin)
		{
			return false;
		}
	}
	const FCreature& Creature = Body.Creature;
	const FChemistry& Chemistry = Creature.GetChemistry();
	const EAction Action = Creature.GetAction();
	// It begins only with nothing better to do. After that a passing thought does not end the game, but a need does.
	const bool bIdle = Body.PlaysWithId != SimWorld::NoCreature ? Action != EAction::Sleep || Chemistry.GetDrive(EDrive::Tiredness) < PlaysOnBelowTired : Action == EAction::Wander || Action == EAction::Rest || Action == EAction::Speak
			|| (Action == EAction::Come && Creature.GetFocusKind() == static_cast<int>(EObjectKind::Creature));
	return bIdle && !Creature.IsDead() && !Creature.IsSleeping() && Creature.GetStage() != ELifeStage::Old && !Creature.IsLaying() && !Creature.IsCarryingEgg()
		&& Creature.GetWeakness() <= 0.0 && Body.BreathStepsLeft <= 0 && Body.CarryingId == SimWorld::NoObject && !Body.bInTrouble
		&& StepCount >= Body.CalledUntilStep && StepCount >= Body.BeaconUntilStep && StepCount - Body.HandTouchedAtStep > StepsFor(3.0)
		&& Chemistry.GetDrive(EDrive::Fear) < 0.2 && Chemistry.GetDrive(EDrive::Pain) < 0.2 && Chemistry.GetDrive(EDrive::Hunger) < 0.5
		&& Chemistry.GetDrive(EDrive::Tiredness) < 0.6 && FindDeathNear(Body, StandsByDeadSeconds, StandsByKinSeconds) == nullptr;
}

void FWorld::BeginPlay(FWorldCreature& Body)
{
	if ((StepCount + 7 * static_cast<std::int64_t>(Body.Id)) % FSimClock::StepsPerSecond != 0 || StepCount < Body.PlayAgainStep
		|| Body.Creature.GetChemistry().GetDrive(EDrive::Boredom) < (IsYoung(Body) ? PlayBoredFromYoung : PlayBoredFrom)
		|| std::fmin(GetArea(Body.Area).Setup.HalfSize.X, GetArea(Body.Area).Setup.HalfSize.Y) < PlayNeedsHalfSize || !MayPlay(Body))
	{
		return;
	}
	FWorldCreature* Friend = nullptr;
	double Nearest = PlaysWithin;
	for (FWorldCreature& Other : Creatures)
	{
		const double Far = Distance(Body.Position, Other.Position);
		if (Other.Id != Body.Id && Other.Area == Body.Area && Far < Nearest && Other.PlaysWithId == SimWorld::NoCreature
			&& StepCount >= Other.PlayAgainStep && MayPlay(Other))
		{
			Friend = &Other;
			Nearest = Far;
		}
	}
	if (Friend == nullptr || !Random.NextChance(IsYoung(Body) || IsYoung(*Friend) ? PlayChanceYoung : PlayChanceAdult))
	{
		return;
	}
	FWorldCreature* const Pair[2] = { &Body, Friend };
	for (int Index = 0; Index < 2; ++Index)
	{
		FWorldCreature& One = *Pair[Index];
		One.PlaysWithId = Pair[1 - Index]->Id;
		One.PlayUntilStep = StepCount + StepsFor(PlaySeconds);
		One.PlayWaitUntilStep = StepCount + StepsFor(PlayInviteSeconds);
		One.bChases = Index == 0;
		One.bHasWanderGoal = false;
		++One.TimesPlayed;
	}
}

void FWorld::EndPlay(FWorldCreature& Body)
{
	FWorldCreature* Friend = FindCreature(Body.PlaysWithId);
	if (Friend != nullptr && Friend->PlaysWithId == Body.Id)
	{
		Friend->PlaysWithId = SimWorld::NoCreature;
		Friend->PlayAgainStep = StepCount + StepsFor(IsYoung(*Friend) ? PlayAgainSecondsYoung : PlayAgainSeconds);
	}
	Body.PlaysWithId = SimWorld::NoCreature;
	Body.PlayAgainStep = StepCount + StepsFor(IsYoung(Body) ? PlayAgainSecondsYoung : PlayAgainSeconds);
}

bool FWorld::Play(FWorldCreature& Body)
{
	if (Body.PlaysWithId == SimWorld::NoCreature)
	{
		BeginPlay(Body);
		if (Body.PlaysWithId == SimWorld::NoCreature)
		{
			return false;
		}
	}
	FWorldCreature* Friend = FindCreature(Body.PlaysWithId);
	if (Friend == nullptr || Friend->PlaysWithId != Body.Id || Friend->Area != Body.Area || StepCount >= Body.PlayUntilStep
		|| Distance(Body.Position, Friend->Position) > PlayLosesAt || !MayPlay(Body))
	{
		EndPlay(Body);
		return false;
	}
	Body.Creature.GetChemistry().Add(EChemical::Boredom, -PlayBoredomRelief * Dt);

	const double Dx = Body.Position.X - Friend->Position.X;
	const double Dy = Body.Position.Y - Friend->Position.Y;
	const double Far = std::hypot(Dx, Dy);
	const bool bLooksBack = !Body.bChases && (StepCount + 11 * static_cast<std::int64_t>(Body.Id)) % PlayLooksBackEvery < PlayLooksBackFor;
	if (StepCount < Body.PlayWaitUntilStep || bLooksBack)
	{
		Body.Facing = Far > 1e-6 ? std::atan2(-Dy, -Dx) : Body.Facing;
		return true;
	}
	if (Body.bChases)
	{
		WalkStraight(Body, Friend->Position, PlayCatchesAt * 0.8);
		if (Distance(Body.Position, Friend->Position) <= PlayCatchesAt)
		{
			// Got it. Now the other way round.
			Body.bChases = false;
			Friend->bChases = true;
			Friend->PlayWaitUntilStep = StepCount + StepsFor(PlayCaughtSeconds);
			++Friend->TimesCaught;
		}
		return true;
	}
	// Away from it in a bend, and never into a corner.
	const FAreaSetup& Setup = GetArea(Body.Area).Setup;
	const double Ux = Far > 1e-6 ? Dx / Far : std::cos(Body.Facing);
	const double Uy = Far > 1e-6 ? Dy / Far : std::sin(Body.Facing);
	const double AcrossX = (Body.Position.X - Setup.Centre.X) / Setup.HalfSize.X;
	const double AcrossY = (Body.Position.Y - Setup.Centre.Y) / Setup.HalfSize.Y;
	const double Bend = Body.Id % 2 == 0 ? 0.6 : -0.6;
	const FVec2 Goal{Body.Position.X + 3.0 * (Ux - Bend * Uy - 1.8 * AcrossX * AcrossX * AcrossX),
		Body.Position.Y + 3.0 * (Uy + Bend * Ux - 1.8 * AcrossY * AcrossY * AcrossY)};
	WalkStraight(Body, KeepOffWalls(Body.Area, Setup.Centre, Goal, HalfWall + BesideWall * Body.Creature.GetGenes().Body.Size), 0.05);
	return true;
}

void FWorld::FollowParent(FWorldCreature& Body)
{
	const EAction Action = Body.Creature.GetAction();
	const int Focus = Body.Creature.GetFocusKind();
	const bool bAtSomething = Focus >= 0 && Focus < SimTypes::ObjectKindCount && Body.Sensed[Idx(Focus)].bTouching;
	FDearOne Dear;
	const bool bBaby = Body.Creature.GetStage() == ELifeStage::Baby;
	if (Body.bWalkedLastStep || bAtSomething || Body.ActWaitSteps > 0
		|| Action == EAction::Wander || Action == EAction::Sleep || Action == EAction::Run || !FindWhomToFollow(Body, Dear))
	{
		return;
	}
	if (!bBaby)
	{
		const FChemistry& Chemistry = Body.Creature.GetChemistry();
		const bool bVisits = (StepCount / FSimClock::StepsPerSecond + 37 * static_cast<std::int64_t>(Body.Id)) % EggRoundSeconds < EggVisitSeconds;
		const double Away = Distance(Body.Position, Dear.Position);
		if (bVisits && Away > BesideDearOne && Away < EggVisitWithin && Chemistry.GetDrive(EDrive::Hunger) < 0.5 && Chemistry.GetDrive(EDrive::Fear) < 0.4)
		{
			WalkToward(Body, Dear.Area, Dear.Position, BesideDearOne);
		}
		return;
	}
	const FLifeRecord* Record = FindRecord(Body.Id);
	if (Record != nullptr && GetSeconds() - Record->HatchedAtSeconds < StaysInShellSeconds)
	{
		return;
	}
	// It catches up in one go, and does not start again for every step she takes.
	const double Far = Distance(Body.Position, Dear.Position);
	const bool bCatchesUp = (StepCount / FSimClock::StepsPerSecond + 5 * static_cast<std::int64_t>(Body.Id)) % DearOneRoundSeconds >= DearOneStaysSeconds;
	if (Far > LagsBehind || (Far > BesideDearOne && bCatchesUp))
	{
		WalkToward(Body, Dear.Area, Dear.Position, BesideDearOne);
	}
}

bool FWorld::Wander(FWorldCreature& Body)
{
	FDearOne Dear;
	const bool bDear = FindWhomToFollow(Body, Dear) && (Dear.Area == Body.Area || NextLinkToward(Body.Area, Dear.Area) >= 0);
	if (bDear && Distance(Body.Position, Dear.Position) < BesideDearOne + 0.3 && CanReach(Body.Area, Body.Position, Dear.Area, Dear.Position)
		&& (StepCount / FSimClock::StepsPerSecond + 5 * static_cast<std::int64_t>(Body.Id)) % DearOneRoundSeconds < DearOneStaysSeconds)
	{
		return false; // It stays with it for a while.
	}
	if (bDear && Dear.CreatureId != SimWorld::NoCreature && Body.bHasWanderGoal && Distance(Body.WanderGoal, Dear.Position) > ExploresWithin)
	{
		Body.bHasWanderGoal = false; // She has gone on, or it was too far for a baby.
	}
	if (WaitsForBaby(Body))
	{
		return false;
	}
	const bool bPartnerTime = !bDear && Body.PartnerId != SimWorld::NoCreature && IsAtEase(Body) // Both at the same time.
		&& (StepCount / FSimClock::StepsPerSecond + 7 * static_cast<std::int64_t>(std::min(Body.Id, Body.PartnerId))) % PartnerRoundSeconds < PartnerSeconds;
	const FWorldCreature* Partner = bPartnerTime ? GetPartner(Body) : nullptr;
	if (Partner != nullptr && (Distance(Body.Position, Partner->Position) > PartnerWithin || (Partner->Area != Body.Area && NextLinkToward(Body.Area, Partner->Area) < 0)))
	{
		Partner = nullptr;
	}
	if (const FWorldCreature* Other = bDear ? nullptr : (Partner != nullptr ? Partner : FindCompany(Body)))
	{
		// The child, or the partner, goes there and stays for a while. The old one waits for a child.
		const double Far = Distance(Body.Position, Other->Position);
		if (Far < BesideDearOne + 0.3 || (Partner == nullptr && Body.Creature.GetStage() == ELifeStage::Old))
		{
			Body.Facing = Far > 0.05 ? std::atan2(Other->Position.Y - Body.Position.Y, Other->Position.X - Body.Position.X) : Body.Facing;
			Body.bHasWanderGoal = false;
			return false;
		}
		const double Share = BesideDearOne / Far;
		Body.WanderArea = Other->Area;
		Body.WanderGoal = KeepOffWalls(Other->Area, GetArea(Other->Area).Setup.Centre, FVec2{Other->Position.X + Share * (Body.Position.X - Other->Position.X), Other->Position.Y + Share * (Body.Position.Y - Other->Position.Y)}, 0.5);
		Body.bHasWanderGoal = true;
	}
	if (!Body.bHasWanderGoal)
	{
		// Somewhere in this area, or now and then in one next door.
		Body.WanderArea = Body.Area;
		const bool bLeave = Random.NextChance(Rules.WanderLeaveChance);
		const int Pick = Random.NextInt(GetLinkCount() > 0 ? GetLinkCount() : 1);
		if (bLeave)
		{
			// The first link from here, counting on from a random one.
			for (int Offset = 0; Offset < GetLinkCount(); ++Offset)
			{
				const int Link = (Pick + Offset) % GetLinkCount();
				const FAreaLink& Join = Links[Idx(Link)];
				if (!Join.bShut && (Join.AreaA == Body.Area || Join.AreaB == Body.Area))
				{
					Body.WanderArea = OtherSide(Link, Body.Area);
					break;
				}
			}
		}
		Body.WanderGoal = RandomPointIn(Body.WanderArea);
		const bool bFriend = !bDear && Body.Creature.GetStage() == ELifeStage::Child && FindFriend(Body, Dear) && Random.NextChance(SeeksAFriend);
		if (bFriend || (bDear && Random.NextChance(GoesToDearOne)))
		{
			// To this side of it.
			const double Far = Distance(Body.Position, Dear.Position);
			const double Share = Far > BesideDearOne ? BesideDearOne / Far : 1.0;
			Body.WanderArea = Dear.Area;
			Body.WanderGoal = KeepOffWalls(Dear.Area, GetArea(Dear.Area).Setup.Centre, FVec2{Dear.Position.X + Share * (Body.Position.X - Dear.Position.X), Dear.Position.Y + Share * (Body.Position.Y - Dear.Position.Y)}, 0.5);
		}
		if (FindKnownFood(Body, Dear))
		{
			Body.WanderArea = Dear.Area;
			Body.WanderGoal = Dear.Position;
		}
		Body.bHasWanderGoal = true;
	}
	const bool bArrived = WalkToward(Body, Body.WanderArea, Body.WanderGoal, 0.3);
	const bool bNoWay = Body.Area != Body.WanderArea && NextLinkToward(Body.Area, Body.WanderArea) < 0;
	if (bArrived || bNoWay)
	{
		Body.bHasWanderGoal = false;
	}
	return bArrived;
}

void FWorld::FollowSmell(FWorldCreature& Body, ESmell Smell)
{
	// Toward the area next door where the smell is strongest, if it is stronger than here.
	const std::size_t Which = Idx(static_cast<int>(Smell));
	double Best = GetArea(Body.Area).Smell[Which];
	int BestArea = SimWorld::NoArea;
	for (int Link = 0; Link < GetLinkCount(); ++Link)
	{
		const FAreaLink& Join = Links[Idx(Link)];
		if (Join.bShut || (Join.AreaA != Body.Area && Join.AreaB != Body.Area))
		{
			continue;
		}
		const int There = OtherSide(Link, Body.Area);
		const double Level = GetArea(There).Smell[Which];
		if (Level > Best)
		{
			Best = Level;
			BestArea = There;
		}
	}
	if (BestArea != SimWorld::NoArea)
	{
		WalkToward(Body, BestArea, GetArea(BestArea).Setup.Centre, 0.5);
		return;
	}
	// It is strongest here, so the source is close but out of view: look round for it.
	Body.Facing = WrapAngle(Body.Facing + Rules.TurnPerSecond * Dt);
}

// ---------------------------------------------------------------- acting

void FWorld::NothingHappened(FWorldCreature& Body)
{
	// The creature acted on a thing and nothing came of it.
	Body.Creature.GetChemistry().Add(EChemical::Punishment, Body.Creature.GetGenes().Reactions.FutileActPunishment);
	Body.ActWaitSteps = StepsFor(Rules.PushSeconds);
}

void FWorld::ActOnObject(FWorldCreature& Body, EAction Action, FWorldObject& Object)
{
	const FObjectType& Type = Types[Idx(Object.Type)];
	FChemistry& Chemistry = Body.Creature.GetChemistry();
	const bool bGateIsShut = Type.bGate && Object.GateLink >= 0 && GetLink(Object.GateLink).bShut;
	const auto TurnToIt = [&]()
	{
		if (Distance(Body.Position, Object.Position) > 0.05)
		{
			Body.Facing = std::atan2(Object.Position.Y - Body.Position.Y, Object.Position.X - Body.Position.X);
		}
	};
	// Moves a loose thing straight away from the body, or towards it with less than nothing, and never into it. The body turns to it.
	const auto Shove = [&](double Metres)
	{
		TurnToIt();
		const double Far = Distance(Body.Position, Object.Position);
		const double Room = std::fmax(0.0, Far - Type.Radius - PullsUpTo);
		const double Goes = std::fmax(Metres, -Room);
		const auto Towards = [&](double Angle)
		{
			const FVec2 Next{Object.Position.X + std::cos(Angle) * Goes, Object.Position.Y + std::sin(Angle) * Goes};
			return KeepOffWalls(Object.Area, Object.Position, Next, HalfWall + ThingShare * Type.Radius);
		};
		FVec2 To = Towards(Body.Facing);
		if (Goes > 0.0 && Distance(To, Object.Position) < 0.5 * Goes)
		{
			// A wall stops it, so it rolls off sideways, to the side with more room. Otherwise it would stay in the corner for good.
			const FVec2 Middle = GetArea(Object.Area).Setup.Centre;
			const FVec2 Left = Towards(Body.Facing + SideTurn);
			const FVec2 Right = Towards(Body.Facing - SideTurn);
			To = Distance(Left, Middle) < Distance(Right, Middle) ? Left : Right;
		}
		Object.Position = To;
		Object.MovedAtStep = StepCount;
	};

	switch (Action)
	{
	case EAction::Eat:
		if (Object.BitesLeft > 0)
		{
			Chemistry.Add(EChemical::StoredFood, Type.FoodPerBite);
			--Object.BitesLeft;
			++Body.BitesEaten;
			Body.ActWaitSteps = StepsFor(Rules.BiteSeconds);
			if (Object.BitesLeft <= 0)
			{
				RemoveObject(Object);
			}
		}
		else
		{
			NothingHappened(Body);
		}
		break;

	case EAction::Push:
	case EAction::Pull:
		if (Type.PlayValue > 0.0)
		{
			// Play lowers boredom, and the toy moves a little.
			const double BoredBefore = Chemistry.Get(EChemical::Boredom);
			Chemistry.Add(EChemical::Boredom, -Body.Creature.GetGenes().Reactions.PlayBoredomRelief * Type.PlayValue);
			if (Type.bLoose && Object.CarriedById == SimWorld::NoCreature && !Object.bInHand)
			{
				Shove(Action == EAction::Push ? 0.5 : -0.3);
			}
			Body.ActWaitSteps = StepsFor(Rules.PushSeconds);
			// Play is only fun while there is boredom to chase off. With none
			// it is a very small disappointment, a fifth of an act that fails
			// outright. Without this, play cost nothing and a toy could take
			// over a creature's whole day.
			if (BoredBefore < Rules.PlayNeedsBoredom)
			{
				Chemistry.Add(EChemical::Punishment, Body.Creature.GetGenes().Reactions.FutileActPunishment * Rules.IdlePlayShare);
			}
		}
		else if (Action == EAction::Push && (bGateIsShut || (Type.DispensesType != SimWorld::NoType && Object.TimerSeconds <= 0.0
				&& (Type.GivesAtMost <= 0 || Object.TimesGiven < Type.GivesAtMost)))
			&& (!Type.bNeedsHand || HandCanTouch(Object.Area, Object.Position)))
		{
			Body.ActWaitSteps = StepsFor(Rules.PushSeconds);
			if (Type.PushesNeeded > 1)
			{
				// A stiff lever moves a little with each push and springs back if it is left.
				if (StepCount - Object.LastPushStep > StepsFor(Type.PushesWithinSeconds))
				{
					Object.PushesSoFar = 0;
				}
				Object.LastPushStep = StepCount;
				++Object.PushesSoFar;
				if (Object.PushesSoFar < Type.PushesNeeded)
				{
					// Nothing comes of it yet, and that is a small disappointment like
					// any act that fails. A creature with nothing better to do gives
					// up. One that has been taught to push keeps on.
					Chemistry.Add(EChemical::Punishment, Body.Creature.GetGenes().Reactions.FutileActPunishment);
					break;
				}
				Object.PushesSoFar = 0;
			}
			if (bGateIsShut)
			{
				OpenGate(Body, Object);
				break;
			}
			++Object.TimesGiven;
			// A machine gives one thing when pushed, then needs time to fill again.
			FVec2 Where = Object.Position;
			Where.X += (Body.Position.X - Object.Position.X) * 0.5;
			Where.Y += (Body.Position.Y - Object.Position.Y) * 0.5;
			SpawnLater(Type.DispensesType, Object.Area, Where, SimWorld::NoObject);
			Object.TimerSeconds = Type.RefillSeconds;
			Body.ActWaitSteps = StepsFor(Rules.PushSeconds);
		}
		else
		{
			NothingHappened(Body);
		}
		break;

	case EAction::Get:
		if (Type.bLoose && Object.CarriedById == SimWorld::NoCreature && !Object.bInHand && Body.CarryingId == SimWorld::NoObject)
		{
			TurnToIt();
			Object.CarriedById = Body.Id;
			Body.CarryingId = Object.Id;
			Object.MovedAtStep = StepCount;
			Body.ActWaitSteps = StepsFor(Rules.PushSeconds);
		}
		else if (Object.CarriedById != Body.Id)
		{
			NothingHappened(Body);
		}
		break;

	case EAction::Hit:
		if (Type.bLoose && Object.CarriedById == SimWorld::NoCreature && !Object.bInHand)
		{
			Shove(0.5);
			Body.ActWaitSteps = StepsFor(Rules.HitSeconds);
		}
		else
		{
			NothingHappened(Body);
		}
		break;

	default:
		break;
	}
}

void FWorld::ActOnCreature(FWorldCreature& Body, EAction Action, FWorldCreature& Other)
{
	if (Action == EAction::Hit)
	{
		// Being hit raises pain, and fear with it. It never lowers health.
		Other.Creature.GetChemistry().Add(EChemical::Pain, Other.Creature.GetGenes().Reactions.HitPain);
		Hurt(Other, EObjectKind::Creature);
		Body.ActWaitSteps = StepsFor(Rules.HitSeconds);
	}
	else
	{
		// Another creature cannot be eaten, picked up or worked like a toy.
		NothingHappened(Body);
	}
}

void FWorld::CarryOutAction(FWorldCreature& Body)
{
	const EAction Action = Body.Creature.GetAction();
	const int Focus = Body.Creature.GetFocusKind();
	const bool bHasFocus = Focus >= 0 && Focus < SimTypes::ObjectKindCount && Body.Sensed[Idx(Focus)].Nearness > 0.0;
	const FSensedKind Target = bHasFocus ? Body.Sensed[Idx(Focus)] : FSensedKind();
	const double Reach = Body.Creature.GetGenes().Body.Reach;

	// Where the thing it attends to is, if it is a thing it can see or touch.
	FWorldObject* Object = (bHasFocus && Target.ObjectId != SimWorld::NoObject) ? FindObjectMutable(Target.ObjectId) : nullptr;
	FWorldCreature* Other = (bHasFocus && Target.CreatureId != SimWorld::NoCreature) ? FindCreature(Target.CreatureId) : nullptr;
	const bool bIsHand = bHasFocus && Target.bHand && Hand.bPresent;
	const FSnaggle* Snaggle = (bHasFocus && Object == nullptr && Focus == static_cast<int>(EObjectKind::Critter)) ? NearestSnaggle(Target.Position) : nullptr;
	const bool bThing = Object != nullptr || Other != nullptr || bIsHand || Snaggle != nullptr;
	const int ThingArea = Object != nullptr ? Object->Area : (Other != nullptr ? Other->Area : (bIsHand ? Hand.Area : (Snaggle != nullptr ? Snaggle->Area : Body.Area)));
	const double ThingRadius = Object != nullptr ? Types[Idx(Object->Type)].Radius : (bIsHand ? HandRadius : (Snaggle != nullptr ? SimWorld::SnaggleRadius : BodyRadius));
	const bool bSmellOnly = bHasFocus && Target.bSmellOnly;
	const int SmellKind = bHasFocus ? SimWorld::SmellOfKind(static_cast<EObjectKind>(Focus)) : -1;

	// It goes right up to a thing before it eats it or picks it up, and to one that it pushes, pulls or hits, unless something is in the way.
	bool bGoesNearer = false;
	const bool bWorks = Action == EAction::Push || Action == EAction::Pull || Action == EAction::Hit;
	const bool bFree = Object != nullptr && Object->CarriedById == SimWorld::NoCreature && !Object->bInHand;
	const EObjectKind ThingKind = Object != nullptr ? Types[Idx(Object->Type)].Kind : EObjectKind::Creature;
	// Not to food that it only pushes about: with that, fewer of them learned the words they were taught.
	const bool bToThing = bFree && (Types[Idx(Object->Type)].bLoose ? (bWorks && ThingKind == EObjectKind::Toy) || Action == EAction::Eat || Action == EAction::Get
		: bWorks && ThingKind != EObjectKind::Hazard && ThingKind != EObjectKind::Bed && ThingKind != EObjectKind::Plant && ThingKind != EObjectKind::Door); // At a gate it would stand in the way.
	if (Target.bTouching && (bToThing || (bWorks && Other != nullptr)))
	{
		const FVec2 There = Object != nullptr ? Object->Position : Other->Position;
		const double Far = Distance(Body.Position, There);
		const double Size = Body.Creature.GetGenes().Body.Size;
		const double Close = Object != nullptr ? ThingShare * ThingRadius + BeforeFeet * Size : BeforeOther * 0.5 * (Size + Other->Creature.GetGenes().Body.Size);
		if (Far > Body.NearestCame + 0.1)
		{
			Body.NearestCame = 1000.0; // Another thing, or it was moved.
		}
		bGoesNearer = Far > Close + 0.02 && Far < Body.NearestCame - NearerStep;
		Body.NearestCame = Far < Body.NearestCame ? Far : Body.NearestCame;
		if (bGoesNearer)
		{
			WalkToward(Body, ThingArea, There, Close);
		}
	}
	else
	{
		Body.NearestCame = 1000.0;
	}

	FDearOne SleepPlace;
	double SleepFacing = 0.0;
	const bool bOnItsWay = FindSleepPlace(Body, SleepPlace, SleepFacing);
	const bool bToBed = SleepPlace.Area != SimWorld::NoArea && SleepPlace.CreatureId == SimWorld::NoCreature;
	if (bToBed && Action != EAction::Wander)
	{
		Body.BedUntilStep = StepCount + StepsFor(KeepsToBedSeconds);
	}
	if (bOnItsWay)
	{
		WalkToward(Body, SleepPlace.Area, SleepPlace.Position, 0.5 * AtSleepPlace);
		if (Distance(Body.Position, SleepPlace.Position) <= AtSleepPlace)
		{
			Body.Facing = SleepFacing;
		}
		return;
	}
	if (bToBed && Action == EAction::Wander)
	{
		return; // It is there, and stays a while.
	}

	switch (Action)
	{
	case EAction::Wander:
	{
		// Exploring lowers boredom a little, each time it gets somewhere.
		if (Wander(Body))
		{
			Body.Creature.GetChemistry().Add(EChemical::Boredom, -Body.Creature.GetGenes().Reactions.WanderBoredomRelief);
		}
		break;
	}

	case EAction::Run:
	{
		// It runs from the thing it attends to. But a hazard it can feel close
		// by is what it runs from, whatever it is looking at.
		//
		// Running turns its back on the thing, so it can no longer see it. It
		// keeps going from where the thing was for a few seconds more. Without
		// this a frightened creature took one step, lost sight of what scared
		// it and stood still beside it.
		const FSensedKind& Hazard = Body.Sensed[Idx(static_cast<int>(EObjectKind::Hazard))];
		const bool bStillFleeing = StepCount < Body.FleeUntilStep;
		if (Body.Danger > 0.0 && Hazard.Nearness > 0.0 && !Hazard.bSmellOnly)
		{
			Body.FleeFrom = Hazard.Position;
			Body.FleeKind = static_cast<int>(EObjectKind::Hazard);
			Body.FleeUntilStep = StepCount + StepsFor(Rules.FleeSeconds);
		}
		else if (bThing && (!bStillFleeing || Focus == Body.FleeKind))
		{
			// With one on either side it turned round at every step, and got away from neither.
			const bool bAnother = bStillFleeing && Distance(Target.Position, Body.FleeFrom) > AnotherOne;
			if (!bAnother || Distance(Body.Position, Target.Position) < TurnsForNearer * Distance(Body.Position, Body.FleeFrom))
			{
				Body.FleeFrom = Target.Position;
				Body.FleeKind = Focus;
				Body.FleeUntilStep = StepCount + StepsFor(Rules.FleeSeconds);
			}
		}
		if (StepCount < Body.FleeUntilStep)
		{
			WalkAwayFrom(Body, Body.FleeFrom);
		}
		break;
	}

	case EAction::Come:
		if (bThing)
		{
			WalkToward(Body, ThingArea, Target.Position, Reach * 0.8 + ThingRadius);
		}
		else if (bSmellOnly && SmellKind >= 0)
		{
			FollowSmell(Body, static_cast<ESmell>(SmellKind));
		}
		break;

	case EAction::Sleep:
		// Still awake, so it is on its way to the bed it chose.
		if (bThing && Focus == static_cast<int>(EObjectKind::Bed) && !Target.bTouching)
		{
			WalkToward(Body, ThingArea, Target.Position, Reach * 0.8 + ThingRadius);
		}
		break;

	case EAction::Drop:
		LetGo(Body);
		break;

	case EAction::Eat:
	case EAction::Push:
	case EAction::Pull:
	case EAction::Get:
	case EAction::Hit:
		// An action aimed at a thing out of reach takes the creature to it first.
		if (bThing)
		{
			if (Target.bTouching)
			{
				if (Body.ActWaitSteps <= 0 && !bGoesNearer)
				{
					if (Object != nullptr)
					{
						ActOnObject(Body, Action, *Object);
					}
					else if (Other != nullptr)
					{
						ActOnCreature(Body, Action, *Other);
					}
					else
					{
						// Neither the hand nor a Snaggle can be eaten, pushed, picked up or hurt.
						NothingHappened(Body);
					}
				}
			}
			else
			{
				WalkToward(Body, ThingArea, Target.Position, Reach * 0.8 + ThingRadius);
			}
		}
		else if (bSmellOnly && SmellKind >= 0)
		{
			FollowSmell(Body, static_cast<ESmell>(SmellKind));
		}
		break;

	case EAction::Speak:
		// It stays where it is and says what it has to say.
		if (Body.SpeakWaitSteps <= 0)
		{
			CreatureSpeaks(Body);
		}
		break;

	default:
		// Rest: it stays where it is.
		break;
	}
}
