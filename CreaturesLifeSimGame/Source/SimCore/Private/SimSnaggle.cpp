#include "SimClock.h"
#include "SimWorld.h"

#include <array>
#include <cmath>

// The Snaggle's mind and body. What it is like is told at FSnaggle in SimWorld.h.

namespace
{
	constexpr double StepSeconds = 1.0 / FSimClock::StepsPerSecond;

	// Metres and metres per second.
	constexpr double SnaggleReach = 0.5;
	constexpr double SnaggleSightRange = 9.0;
	constexpr double RoamSpeed = 0.7;
	constexpr double LeaveSpeed = 1.3;
	constexpr double TooClose = 1.6;          // A stranger nearer than this is warned.
	constexpr double GiverRange = 6.0;        // Food this near the hand was given by it.

	// Seconds to go from 0 to 1, or back.
	constexpr double HungerSeconds = 1500.0;
	constexpr double TireByNightSeconds = 2400.0;
	constexpr double TireByDaySeconds = 1200.0;
	constexpr double SleepSeconds = 700.0;
	constexpr double CalmSeconds = 25.0;
	constexpr double GetUpAtOnceSeconds = 0.5;
	constexpr double ForgetSeconds = 7200.0;

	constexpr double HungerPerBite = 0.12;
	constexpr double BiteSeconds = 1.5;
	constexpr double HungryFrom = 0.45;
	constexpr double TiredFrom = 0.8;
	constexpr double AfraidFrom = 0.5;
	constexpr double LampTooBright = 0.2;     // It does not go where a lamp is this bright.

	constexpr double WarnSeconds = 2.5;
	constexpr double LeaveSeconds = 6.0;
	constexpr double WarnAgainSeconds = 20.0; // It puts up with company for this long after a warning.

	// Its temper, and what a charge does.
	constexpr double TemperPerWarning = 0.35;   // For each warning that was not taken. Half that from a Snaggle that trusts the caretaker fully.
	constexpr double TemperSeconds = 900.0;     // To calm down from 1 to 0.
	constexpr double ChargeFrom = 0.6;
	constexpr double ChargeSpeed = 2.4;
	constexpr double ChargeSeconds = 2.5;
	constexpr double StrikeWithin = 0.35;       // From its own edge.
	constexpr double StrikePain = 0.4;
	constexpr double StrikeMemory = 0.8;        // It is remembered like this much pain, so that once is enough to dread it.
	constexpr double StrikeHealth = 0.2;
	constexpr double StrikeThrow = 0.7;         // Metres.
	constexpr double WarningFright = 0.2;       // Fear in the one it warns.
	constexpr double CalmAfterStrikeSeconds = 90.0;

	// Raids.
	constexpr double RaidSpeed = 1.9;
	constexpr double CarryOffSpeed = 2.0;
	constexpr double RaidSeconds = 12.0;        // Then it gives up.
	constexpr double GuardedWithin = 3.0;       // Food with a wembit this near has to be snatched.
	constexpr double RaidFrightWithin = 2.5;
	constexpr double RaidFright = 0.25;
	constexpr double CarryOffSeconds = 6.0;     // After that it eats as soon as nobody is near.
	constexpr double CarryOffAtMostSeconds = 60.0;
	constexpr double OffWalls = 0.5;            // Its middle keeps this far from a wall. More, and food beside one is out of its reach.
	constexpr double BesideThing = 0.45;        // From 0.8 of a thing's radius to its own middle. More, and food at the foot of a plant is out of its reach.
	constexpr double RoundSpeed = 3.0;          // Metres a second.
	constexpr double ShoveApart = 0.9;          // It and a wembit it walks past are at least this far apart,
	constexpr double ShoveSpeed = 3.0;          // as fast as this can make them.
	constexpr double ScoldsWithin = 6.0;        // A grown wembit this near scolds the thief,
	constexpr double ScoldsFrom = 2.4;          // and keeps this far away.
	constexpr double ScoldFear = 0.09;          // Per second, from each. One alone does not make it drop the food.
	constexpr double MouthAhead = 0.88;         // From its middle.

	// Eggs.
	constexpr double EggGapSeconds = 600.0;     // It takes no other so soon after one,
	constexpr double EggLostSeconds = 60.0;     // and looks for no other so soon after one that somebody came to guard.
	constexpr double EggGuardedWithin = 4.0;    // Metres. By a wembit that is awake and no baby, or by the hand.
	constexpr double EggSpeed = 0.9;
	constexpr double CarryEggSpeed = 1.2;       // With care.
	constexpr double SeekEggSeconds = 30.0;
	constexpr double CarryEggSeconds = 180.0;
	constexpr double EggFromDen = 1.5;          // Metres. Beside the place where it sleeps.
	constexpr double EggDenTaken = 3.0;         // It wants one egg at a time. One this near its den is there already.
	constexpr double ParentScolds = 2.0;        // A parent alone can make it lay the egg down.

	// Play.
	constexpr double PlayChance = 0.5;          // After a rest, with a ball in sight.
	constexpr double PlayLeastSeconds = 10.0;
	constexpr double PlayMoreSeconds = 12.0;
	constexpr double PlayRunSpeed = 1.3;
	constexpr double PlayCrouchSeconds = 0.7;   // Before it strikes.
	constexpr double CrouchFrom = 1.05;         // From its middle, so that its nose does not touch the ball yet.
	constexpr double BatMetres = 1.3;
	constexpr double BallOffWalls = 0.3;
	constexpr double BatAside = 0.5;            // Radians to either side, at most.
	constexpr double BallTakenWithin = 4.0;     // By a wembit that is awake.

	// Trust in the caretaker, from 0 to 1.
	constexpr double TrustPerGift = 0.03;     // For each bite of food the hand brought it.
	constexpr double TrustPerScratch = 0.03;
	constexpr double TrustPerSlap = -0.25;
	constexpr double HandWelcomeFrom = 0.3;   // From here on the hand may come close.
	constexpr double FriendFrom = 0.7;        // From here on it comes to the hand by itself.

	double Limit(double Value)
	{
		return Value < 0.0 ? 0.0 : (Value > 1.0 ? 1.0 : Value);
	}

	double SnaggleApart(FVec2 A, FVec2 B)
	{
		return std::hypot(A.X - B.X, A.Y - B.Y);
	}

	std::int64_t SnaggleSteps(double Seconds)
	{
		return static_cast<std::int64_t>(Seconds * FSimClock::StepsPerSecond + 0.5);
	}

	std::size_t SnaggleAt(int Index)
	{
		return static_cast<std::size_t>(Index);
	}
}

int FWorld::AddSnaggle(int Area, FVec2 Den)
{
	if (Area < 0 || Area >= GetAreaCount())
	{
		return -1;
	}
	FSnaggle New;
	New.Id = static_cast<int>(Snaggles.size());
	New.Area = Area;
	New.Position = ClampToArea(Area, Den);
	New.DenArea = Area;
	New.Den = New.Position;
	New.Goal = New.Position;
	New.GoalArea = Area;
	New.Random.Reseed(Seed, 9000u + static_cast<std::uint64_t>(New.Id));
	New.FoodSeen.assign(SnaggleAt(GetAreaCount()), 0.5); // It has not looked yet, so any place may have some.
	Snaggles.push_back(New);
	return New.Id;
}

int FWorld::GetSnaggleCount() const
{
	return bSnagglesOn ? static_cast<int>(Snaggles.size()) : 0;
}

const FSnaggle& FWorld::GetSnaggleAt(int Id) const
{
	return Snaggles[SnaggleAt(Id)];
}

const FSnaggle* FWorld::NearestSnaggle(FVec2 Position) const
{
	const FSnaggle* Nearest = nullptr;
	for (int Index = 0; Index < GetSnaggleCount(); ++Index)
	{
		const FSnaggle& S = Snaggles[SnaggleAt(Index)];
		if (Nearest == nullptr || SnaggleApart(S.Position, Position) < SnaggleApart(Nearest->Position, Position))
		{
			Nearest = &S;
		}
	}
	return Nearest;
}

void FWorld::SetSnagglesOn(bool bOn)
{
	bSnagglesOn = bOn;
}

void FWorld::SetSnagglesHarmless(bool bHarmless)
{
	bSnagglesHarmless = bHarmless;
}

void FWorld::SnaggleStrikes(FSnaggle& S, FWorldCreature& Body)
{
	FChemistry& Chemistry = Body.Creature.GetChemistry();
	Chemistry.Add(EChemical::Pain, StrikePain);
	Chemistry.Add(EChemical::Health, -StrikeHealth);
	Hurt(Body, EObjectKind::Critter);
	Body.Creature.HurtBy(EObjectKind::Critter, StrikeMemory);
	Body.Position = ClampToArea(Body.Area, FVec2{Body.Position.X + StrikeThrow * std::cos(S.Facing), Body.Position.Y + StrikeThrow * std::sin(S.Facing)});
	++S.TimesStruck;
	Note(EWorldEvent::SnaggleStruck, true, Body.Id, SimWorld::NoCreature, SimWorld::NoObject, Body.Area, Body.Position, Chemistry.Get(EChemical::Health));

	// That is that. It goes away, and has patience again.
	S.Temper = 0.0;
	S.TargetId = SimWorld::NoCreature;
	S.CalmUntilStep = StepCount + SnaggleSteps(CalmAfterStrikeSeconds);
	S.AwayFrom = Body.Position;
	SnaggleDo(S, ESnaggleDoing::Leaving, LeaveSeconds);
}

bool FWorld::ScratchSnaggle(int Id)
{
	if (Id < 0 || Id >= GetSnaggleCount())
	{
		return false;
	}
	FSnaggle& S = Snaggles[SnaggleAt(Id)];
	if (Hand.CarryingId != SimWorld::NoObject || !HandCanTouch(S.Area, S.Position)
		|| StepCount - S.HandTouchedAtStep < SnaggleSteps(Rules.HandTouchGapSeconds))
	{
		return false;
	}
	S.HandTouchedAtStep = StepCount;
	S.bLastTouchWasSlap = false;
	// One it does not know yet startles it, and wakes it. A gentle hand is still
	// remembered. In its sleep it does not mind one that it knows.
	if (S.Trust < HandWelcomeFrom)
	{
		S.Fear = Limit(S.Fear + 0.15);
		if (S.Doing == ESnaggleDoing::Sleeping)
		{
			SnaggleDo(S, ESnaggleDoing::Resting, 1.0);
		}
	}
	S.Trust = Limit(S.Trust + TrustPerScratch);
	return true;
}

bool FWorld::SlapSnaggle(int Id)
{
	if (Id < 0 || Id >= GetSnaggleCount())
	{
		return false;
	}
	FSnaggle& S = Snaggles[SnaggleAt(Id)];
	if (Hand.CarryingId != SimWorld::NoObject || !HandCanTouch(S.Area, S.Position)
		|| StepCount - S.HandTouchedAtStep < SnaggleSteps(Rules.HandTouchGapSeconds))
	{
		return false;
	}
	S.HandTouchedAtStep = StepCount;
	S.bLastTouchWasSlap = true;
	S.Trust = Limit(S.Trust + TrustPerSlap);
	S.Fear = Limit(S.Fear + 0.6);
	S.AwayFrom = Hand.Position;
	SnaggleDo(S, ESnaggleDoing::Leaving, LeaveSeconds);
	return true;
}

bool FWorld::SnaggleMayEnter(int Area) const
{
	const FAreaSetup& Setup = GetArea(Area).Setup;
	const bool bFlat = std::fabs(Setup.RiseEast) + std::fabs(Setup.RiseNorth) <= 0.0 && Setup.FloorHeight <= 0.0;
	return bFlat && !IsSealed(Area) && Setup.Lamp < LampTooBright;
}

bool FWorld::SnaggleRaids(const FSnaggle& S, int FoodId) const
{
	const FWorldObject* Food = FindObject(FoodId);
	if (Food == nullptr || S.Trust >= FriendFrom || !Types[SnaggleAt(Food->Type)].bLoose)
	{
		return false;
	}
	for (const FWorldCreature& Body : Creatures)
	{
		if (!Body.Creature.IsDead() && !Body.Creature.IsSleeping() && SnaggleApart(Body.Position, Food->Position) < GuardedWithin
			&& CanReach(Food->Area, Food->Position, Body.Area, Body.Position))
		{
			return true;
		}
	}
	return false;
}

int FWorld::GetScoldedId(const FWorldCreature& Body) const
{
	const FCreature& Creature = Body.Creature;
	const FChemistry& Chemistry = Creature.GetChemistry();
	if (GetSnaggleCount() == 0 || Creature.IsDead() || Creature.IsSleeping() || Creature.GetStage() != ELifeStage::Adult || Creature.IsLaying()
		|| Creature.GetWeakness() > 0.0 || Body.Danger > 0.0 || StepCount < Body.CalledUntilStep
		|| Chemistry.GetDrive(EDrive::Fear) >= 0.4 || Chemistry.GetDrive(EDrive::Pain) >= 0.3)
	{
		return -1;
	}
	const FSnaggle* S = NearestSnaggle(Body.Position);
	return (S->Doing == ESnaggleDoing::CarryingOff || S->Doing == ESnaggleDoing::CarryingEgg) && SnaggleApart(S->Position, Body.Position) < ScoldsWithin
		&& CanReach(Body.Area, Body.Position, S->Area, S->Position) ? S->Id : -1;
}

bool FWorld::Scold(FWorldCreature& Body)
{
	const int Id = GetScoldedId(Body);
	if (Id < 0)
	{
		return false;
	}
	if (Body.PlaysWithId != SimWorld::NoCreature)
	{
		EndPlay(Body);
	}
	FSnaggle& S = Snaggles[SnaggleAt(Id)];
	if (SnaggleApart(S.Position, Body.Position) > ScoldsFrom)
	{
		WalkToward(Body, S.Area, S.Position, ScoldsFrom);
	}
	Body.Facing = std::atan2(S.Position.Y - Body.Position.Y, S.Position.X - Body.Position.X);
	double Share = 1.0;
	for (const FWorldEgg& Egg : Eggs)
	{
		if (S.HasInMouth(Egg.ObjectId) && (Egg.MotherId == Body.Id || Egg.FatherId == Body.Id))
		{
			Share = ParentScolds;
		}
	}
	S.Fear = Limit(S.Fear + Share * ScoldFear * StepSeconds);
	S.AwayFrom = Body.Position;
	return true;
}

void FWorld::SnaggleTakes(FSnaggle& S, const FWorldObject& Food)
{
	int NearestId = SimWorld::NoCreature;
	double Nearest = GuardedWithin;
	for (FWorldCreature& Body : Creatures)
	{
		const double Far = SnaggleApart(Body.Position, S.Position);
		if (Body.Creature.IsDead() || Body.Creature.IsSleeping() || !CanReach(S.Area, S.Position, Body.Area, Body.Position))
		{
			continue;
		}
		if (Far < RaidFrightWithin)
		{
			Body.Creature.GetChemistry().Add(EChemical::Fear, RaidFright);
		}
		if (Far < Nearest)
		{
			Nearest = Far;
			NearestId = Body.Id;
		}
	}
	Note(EWorldEvent::SnaggleStole, false, NearestId, SimWorld::NoCreature, Food.Id, Food.Area, Food.Position, 0.0);
	S.GoalArea = S.DenArea;
	S.Goal = S.Den;
	SnaggleDo(S, ESnaggleDoing::CarryingOff, CarryOffAtMostSeconds);
}

bool FWorld::IsEggFree(const FSnaggle& S, const FWorldObject& Shell) const
{
	if (Shell.bRemoved || Shell.bInHand || Shell.CarriedById != SimWorld::NoCreature || !SnaggleMayEnter(Shell.Area)
		|| (Shell.Area == S.DenArea && SnaggleApart(Shell.Position, S.Den) < EggDenTaken))
	{
		return false;
	}
	if (Hand.bPresent && SnaggleApart(Hand.Position, Shell.Position) < EggGuardedWithin && CanReach(Shell.Area, Shell.Position, Hand.Area, Hand.Position))
	{
		return false;
	}
	for (const FWorldCreature& Body : Creatures)
	{
		if (!Body.Creature.IsDead() && !Body.Creature.IsSleeping() && Body.Creature.GetStage() != ELifeStage::Baby
			&& SnaggleApart(Body.Position, Shell.Position) < EggGuardedWithin && CanReach(Shell.Area, Shell.Position, Body.Area, Body.Position))
		{
			return false;
		}
	}
	return true;
}

int FWorld::FindFreeEgg(const FSnaggle& S) const
{
	int BestId = SimWorld::NoObject;
	double Nearest = SnaggleSightRange;
	for (const FWorldEgg& Egg : Eggs)
	{
		const FWorldObject* Shell = FindObject(Egg.ObjectId);
		if (Shell == nullptr || Shell->bRemoved)
		{
			continue;
		}
		if (Shell->Area == S.DenArea && SnaggleApart(Shell->Position, S.Den) < EggDenTaken)
		{
			return SimWorld::NoObject;
		}
		const double Far = SnaggleApart(S.Position, Shell->Position);
		if (Far < Nearest && CanReach(S.Area, S.Position, Shell->Area, Shell->Position) && IsEggFree(S, *Shell))
		{
			Nearest = Far;
			BestId = Shell->Id;
		}
	}
	return BestId;
}

int FWorld::FindBall(const FSnaggle& S) const
{
	int BestId = SimWorld::NoObject;
	double Nearest = SnaggleSightRange;
	for (const FWorldObject& Object : Objects)
	{
		const FObjectType& Type = Types[SnaggleAt(Object.Type)];
		const double Far = SnaggleApart(S.Position, Object.Position);
		if (Type.Kind != EObjectKind::Toy || !Type.bLoose || Object.bRemoved || Object.bInHand || Object.CarriedById != SimWorld::NoCreature
			|| Far >= Nearest || !SnaggleMayEnter(Object.Area) || !CanReach(S.Area, S.Position, Object.Area, Object.Position))
		{
			continue;
		}
		bool bTaken = false;
		for (const FWorldCreature& Body : Creatures)
		{
			bTaken = bTaken || (!Body.Creature.IsDead() && !Body.Creature.IsSleeping() && SnaggleApart(Body.Position, Object.Position) < BallTakenWithin);
		}
		if (!bTaken)
		{
			Nearest = Far;
			BestId = Object.Id;
		}
	}
	return BestId;
}

void FWorld::SnaggleBats(FSnaggle& S, FWorldObject& Ball)
{
	const auto Rolls = [&](double Angle)
	{
		return KeepOffWalls(Ball.Area, Ball.Position, FVec2{Ball.Position.X + BatMetres * std::cos(Angle), Ball.Position.Y + BatMetres * std::sin(Angle)}, BallOffWalls);
	};
	FVec2 To = Rolls(S.Facing + BatAside * (2.0 * S.Random.NextUnit() - 1.0));
	if (SnaggleApart(To, Ball.Position) < 0.5 * BatMetres)
	{
		// There is a wall. It rolls off along it, to the side with more room, and not back into the Snaggle.
		for (const double Aside : { 0.8, -0.8, 1.5, -1.5 })
		{
			const FVec2 Next = Rolls(S.Facing + Aside);
			To = SnaggleApart(Next, S.Position) > SnaggleApart(To, S.Position) ? Next : To;
		}
	}
	Ball.Position = To;
	Ball.MovedAtStep = StepCount;
}

FVec2 FWorld::EggPlace(const FSnaggle& S) const
{
	const FVec2 Middle = GetArea(S.DenArea).Setup.Centre;
	const double Far = SnaggleApart(Middle, S.Den);
	const double Share = Far > EggFromDen ? EggFromDen / Far : 1.0;
	return FVec2{S.Den.X + Share * (Middle.X - S.Den.X), S.Den.Y + Share * (Middle.Y - S.Den.Y)};
}

void FWorld::SnaggleTakesEgg(FSnaggle& S, const FWorldObject& Shell)
{
	int MotherId = SimWorld::NoCreature;
	for (const FWorldEgg& Egg : Eggs)
	{
		MotherId = Egg.ObjectId == Shell.Id ? Egg.MotherId : MotherId;
	}
	Note(EWorldEvent::SnaggleTookEgg, true, MotherId, SimWorld::NoCreature, Shell.Id, Shell.Area, Shell.Position, 0.0);
	++S.TimesTookEgg;
	S.NextEggStep = StepCount + SnaggleSteps(EggGapSeconds);
	S.GoalArea = S.DenArea;
	S.Goal = EggPlace(S);
	SnaggleDo(S, ESnaggleDoing::CarryingEgg, CarryEggSeconds);
}

void FWorld::SnaggleDo(FSnaggle& S, ESnaggleDoing Doing, double Seconds)
{
	if (S.Doing == ESnaggleDoing::Sleeping && Doing != ESnaggleDoing::Sleeping)
	{
		S.GetsUpUntilStep = StepCount + SnaggleSteps(GetUpAtOnceSeconds);
	}
	S.Doing = Doing;
	S.UntilStep = StepCount + SnaggleSteps(Seconds);
}

bool FWorld::SnaggleWalk(FSnaggle& S, double Speed, double StopWithin)
{
	if (S.Area == S.GoalArea && SnaggleApart(S.Position, S.Goal) <= StopWithin)
	{
		return true;
	}
	if (StepCount < S.GetsUpUntilStep)
	{
		return false;
	}
	FVec2 To = S.Goal;
	int Link = -1;
	if (S.Area != S.GoalArea)
	{
		Link = NextLinkToward(S.Area, S.GoalArea);
		if (Link < 0)
		{
			return true; // No way there, so this is as far as it goes.
		}
		To = CrossingPoint(Link, S.Position, S.Goal);
	}
	const double Far = SnaggleApart(S.Position, To);
	const double Move = Speed * StepSeconds;
	if (Far > 1e-9)
	{
		S.Facing = std::atan2(To.Y - S.Position.Y, To.X - S.Position.X);
		const double Share = Far <= Move ? 1.0 : Move / Far;
		S.Position.X += (To.X - S.Position.X) * Share;
		S.Position.Y += (To.Y - S.Position.Y) * Share;
		S.MetresWalked += Far * Share;
		S.bWalkedLastStep = true;
	}
	if (Link >= 0 && Far <= Move)
	{
		S.Area = OtherSide(Link, S.Area);
	}
	return false;
}

void FWorld::SnaggleThinks(FSnaggle& S)
{
	// What it sees here, it remembers. What it saw elsewhere fades into "perhaps".
	for (double& Seen : S.FoodSeen)
	{
		Seen += (0.5 - Seen) / ForgetSeconds;
	}
	int BestId = SimWorld::NoObject;
	double Nearest = SnaggleSightRange;
	int InSight = 0;
	for (const FWorldObject& Object : Objects)
	{
		if (Object.bRemoved || Object.bInHand || Object.BitesLeft <= 0 || Object.CarriedById != SimWorld::NoCreature || !SnaggleMayEnter(Object.Area))
		{
			continue;
		}
		const double Far = SnaggleApart(S.Position, Object.Position);
		if (Far > SnaggleSightRange || !CanReach(S.Area, S.Position, Object.Area, Object.Position))
		{
			continue;
		}
		++InSight;
		if (Far < Nearest)
		{
			Nearest = Far;
			BestId = Object.Id;
		}
	}
	const bool bLookedRound = SnaggleApart(S.Position, GetArea(S.Area).Setup.Centre) < 5.0;
	if (InSight > 0 || bLookedRound)
	{
		S.FoodSeen[SnaggleAt(S.Area)] = InSight >= 3 ? 1.0 : InSight / 3.0;
	}

	// Who is close?
	int Crowd = 0;
	double Closest = TooClose;
	FVec2 Stranger;
	bool bStranger = false;
	int StrangerId = SimWorld::NoCreature;
	for (const FWorldCreature& Body : Creatures)
	{
		if (Body.Creature.IsDead() || Body.Creature.IsSleeping())
		{
			continue;
		}
		const double Far = SnaggleApart(S.Position, Body.Position);
		if (Far > 4.0 || !CanReach(S.Area, S.Position, Body.Area, Body.Position))
		{
			continue;
		}
		++Crowd;
		if (Far < Closest)
		{
			Closest = Far;
			Stranger = Body.Position;
			StrangerId = Body.Id;
			bStranger = true;
		}
	}
	const bool bHandHere = Hand.bPresent && CanReach(S.Area, S.Position, Hand.Area, Hand.Position);
	const double HandFar = bHandHere ? SnaggleApart(S.Position, Hand.Position) : 1000.0;
	if (S.Trust < HandWelcomeFrom && HandFar < Closest)
	{
		Closest = HandFar;
		Stranger = Hand.Position;
		StrangerId = SimWorld::NoCreature;
		bStranger = true;
	}
	if (Crowd >= 4)
	{
		S.Fear = Limit(S.Fear + 0.06 * (Crowd - 3)); // A crowd is too much for it.
		S.AwayFrom = bStranger ? Stranger : S.Position;
	}

	if (S.Doing == ESnaggleDoing::Sleeping)
	{
		if (S.Tiredness > 0.0 && S.Fear < AfraidFrom && S.Hunger < 0.95)
		{
			return;
		}
		SnaggleDo(S, ESnaggleDoing::Resting, 3.0);
	}
	if (S.Doing == ESnaggleDoing::Charging)
	{
		return;
	}
	if ((S.Doing == ESnaggleDoing::SeekingEgg || S.Doing == ESnaggleDoing::CarryingEgg) && S.Fear < AfraidFrom)
	{
		return;
	}
	if ((S.Doing == ESnaggleDoing::Raiding || S.Doing == ESnaggleDoing::CarryingOff) && S.Fear < AfraidFrom)
	{
		// It has eyes for the food only.
		const bool bFarEnough = S.UntilStep - StepCount < SnaggleSteps(CarryOffAtMostSeconds - CarryOffSeconds) && Crowd == 0;
		if (S.Doing == ESnaggleDoing::CarryingOff && bFarEnough)
		{
			S.NextBiteStep = StepCount + SnaggleSteps(BiteSeconds);
			SnaggleDo(S, ESnaggleDoing::Eating, 60.0);
		}
		return;
	}
	if (S.Doing == ESnaggleDoing::Warning || S.Doing == ESnaggleDoing::Leaving)
	{
		if (StepCount < S.UntilStep)
		{
			return;
		}
		// It has said its piece. If nobody took the hint, it leaves, or it has had enough.
		if (S.Doing == ESnaggleDoing::Warning && bStranger)
		{
			S.Temper = Limit(S.Temper + TemperPerWarning * (1.0 - 0.5 * S.Trust));
			const FWorldCreature* Stayed = StrangerId != SimWorld::NoCreature ? FindCreature(StrangerId) : nullptr;
			const bool bGrown = Stayed != nullptr && (Stayed->Creature.GetStage() == ELifeStage::Adult || Stayed->Creature.GetStage() == ELifeStage::Old);
			if (bGrown && StrangerId == S.TargetId && !bSnagglesHarmless && S.Temper >= ChargeFrom)
			{
				++S.TimesCharged;
				SnaggleDo(S, ESnaggleDoing::Charging, ChargeSeconds);
				return;
			}
			S.AwayFrom = Stranger;
			SnaggleDo(S, ESnaggleDoing::Leaving, LeaveSeconds);
			return;
		}
		SnaggleDo(S, ESnaggleDoing::Resting, 1.0);
	}
	if (S.Fear >= AfraidFrom)
	{
		SnaggleDo(S, ESnaggleDoing::Leaving, LeaveSeconds);
		return;
	}
	if (bStranger && StepCount >= S.CalmUntilStep)
	{
		S.Facing = std::atan2(Stranger.Y - S.Position.Y, Stranger.X - S.Position.X);
		S.AwayFrom = Stranger;
		S.CalmUntilStep = StepCount + SnaggleSteps(WarnAgainSeconds);
		++S.TimesWarned;
		S.TargetId = StrangerId;
		if (FWorldCreature* Warned = FindCreature(StrangerId))
		{
			Warned->Creature.GetChemistry().Add(EChemical::Fear, WarningFright);
		}
		SnaggleDo(S, ESnaggleDoing::Warning, WarnSeconds);
		return;
	}
	if (S.Doing == ESnaggleDoing::Eating && FindObject(S.FoodId) != nullptr && S.Hunger > 0.05)
	{
		return;
	}

	if (S.Tiredness >= TiredFrom && S.Hunger < 0.8)
	{
		S.Goal = S.Den;
		S.GoalArea = S.DenArea;
		S.bToDen = true;
		SnaggleDo(S, ESnaggleDoing::Roaming, 600.0);
		return;
	}
	S.bToDen = false;

	if (S.Hunger >= HungryFrom)
	{
		S.FoodId = BestId;
		if (BestId != SimWorld::NoObject)
		{
			const FWorldObject* Food = FindObject(BestId);
			S.Goal = Food->Position;
			S.GoalArea = Food->Area;
			const bool bRaid = SnaggleRaids(S, BestId);
			SnaggleDo(S, bRaid ? ESnaggleDoing::Raiding : ESnaggleDoing::Seeking, bRaid ? RaidSeconds : 60.0);
			return;
		}
		if (S.Doing == ESnaggleDoing::Seeking && StepCount < S.UntilStep)
		{
			return; // Still on its way to a place it remembers.
		}
		// The place it thinks best of, a little less for being far away.
		int BestArea = S.Area;
		double Best = -1000.0;
		for (int Area = 0; Area < GetAreaCount(); ++Area)
		{
			if (Area == S.Area || !SnaggleMayEnter(Area) || (NextLinkToward(S.Area, Area) < 0))
			{
				continue;
			}
			const double Worth = S.FoodSeen[SnaggleAt(Area)] - 0.006 * SnaggleApart(S.Position, GetArea(Area).Setup.Centre) + 0.1 * S.Random.NextUnit();
			if (Worth > Best)
			{
				Best = Worth;
				BestArea = Area;
			}
		}
		S.GoalArea = BestArea;
		S.Goal = GetArea(BestArea).Setup.Centre;
		SnaggleDo(S, ESnaggleDoing::Seeking, 120.0);
		return;
	}

	// It likes round things. One that trusts the caretaker leaves the eggs alone.
	if (S.Trust < FriendFrom && StepCount >= S.NextEggStep)
	{
		const int EggId = FindFreeEgg(S);
		if (EggId != SimWorld::NoObject)
		{
			S.FoodId = EggId;
			SnaggleDo(S, ESnaggleDoing::SeekingEgg, SeekEggSeconds);
			return;
		}
	}

	// A friend comes to see what the hand is doing.
	if (S.Trust >= FriendFrom && bHandHere && HandFar < SnaggleSightRange && SnaggleMayEnter(Hand.Area))
	{
		S.Goal = Hand.Position;
		S.GoalArea = Hand.Area;
		SnaggleDo(S, ESnaggleDoing::Roaming, 5.0);
		return;
	}

	if (StepCount < S.UntilStep)
	{
		return;
	}
	if (S.Doing == ESnaggleDoing::Roaming || S.Doing == ESnaggleDoing::Playing || S.Random.NextChance(0.4))
	{
		SnaggleDo(S, ESnaggleDoing::Resting, 4.0 + 10.0 * S.Random.NextUnit());
		return;
	}
	const int BallId = FindBall(S);
	if (BallId != SimWorld::NoObject && S.Random.NextChance(PlayChance))
	{
		S.FoodId = BallId;
		SnaggleDo(S, ESnaggleDoing::Playing, PlayLeastSeconds + PlayMoreSeconds * S.Random.NextUnit());
		return;
	}
	// Somewhere here, or now and then in a place next door.
	int Area = S.Area;
	if (S.Random.NextChance(0.35) && GetLinkCount() > 0)
	{
		const int Pick = S.Random.NextInt(GetLinkCount());
		for (int Offset = 0; Offset < GetLinkCount(); ++Offset)
		{
			const int Link = (Pick + Offset) % GetLinkCount();
			const FAreaLink& Join = Links[SnaggleAt(Link)];
			if (!Join.bShut && (Join.AreaA == S.Area || Join.AreaB == S.Area) && SnaggleMayEnter(OtherSide(Link, S.Area)))
			{
				Area = OtherSide(Link, S.Area);
				break;
			}
		}
	}
	const FAreaSetup& Setup = GetArea(Area).Setup;
	S.GoalArea = Area;
	S.Goal = ClampToArea(Area, FVec2{Setup.Centre.X + (S.Random.NextUnit() * 1.8 - 0.9) * Setup.HalfSize.X,
		Setup.Centre.Y + (S.Random.NextUnit() * 1.8 - 0.9) * Setup.HalfSize.Y});
	SnaggleDo(S, ESnaggleDoing::Roaming, 60.0);
}

void FWorld::SnaggleKeepsOut(FSnaggle& S)
{
	const bool bForFood = S.Doing == ESnaggleDoing::Seeking || S.Doing == ESnaggleDoing::Raiding || S.Doing == ESnaggleDoing::SeekingEgg
		|| S.Doing == ESnaggleDoing::Playing;
	FVec2 To = S.Goal;
	if (S.Area != S.GoalArea)
	{
		const int Link = NextLinkToward(S.Area, S.GoalArea);
		To = Link >= 0 ? CrossingPoint(Link, S.Position, S.Goal) : S.Goal;
	}
	struct FInTheWay
	{
		FVec2 At;
		double Apart = 0.0;
		bool bMine = false; // In the group that it goes round now.
	};
	std::array<FInTheWay, 24> Near;
	std::size_t Count = 0;
	const auto Add = [&](const FVec2& At, double Apart, bool bBesideIsEnough)
	{
		// Its mouth is ahead of it, so it can get at food beside a thing. Anywhere else it has to get to the very place.
		if (Count < Near.size() && SnaggleApart(At, S.Position) < 3.5 && (bBesideIsEnough || SnaggleApart(To, At) >= Apart))
		{
			Near[Count++] = FInTheWay{At, Apart, SnaggleApart(At, S.Position) < Apart};
		}
	};
	for (const FWorldObject& Object : Objects)
	{
		if (Object.bRemoved || Object.Area != S.Area || Object.CarriedById != SimWorld::NoCreature || S.HasInMouth(Object.Id))
		{
			continue;
		}
		const FObjectType& Type = Types[static_cast<std::size_t>(Object.Type)];
		if (Type.Kind == EObjectKind::Plant || Type.Kind == EObjectKind::Toy || Type.Kind == EObjectKind::Machine
			|| Type.Kind == EObjectKind::Gadget || Type.Kind == EObjectKind::Egg)
		{
			Add(Object.Position, 0.8 * Type.Radius + BesideThing, bForFood && S.Area == S.GoalArea);
		}
	}
	for (const FWorldCreature& Body : Creatures)
	{
		if ((Body.Creature.IsDead() || Body.Creature.IsSleeping()) && Body.Area == S.Area)
		{
			Add(Body.Position, ShoveApart, false);
		}
	}
	// What stands so close together that it does not fit between is one group, and it goes round
	// all of it on one side. With a side for each it stood still between a plant and a sleeper.
	for (bool bMore = true; bMore;)
	{
		bMore = false;
		for (std::size_t One = 0; One < Count; ++One)
		{
			for (std::size_t Two = 0; Two < Count && !Near[One].bMine; ++Two)
			{
				if (Near[Two].bMine && SnaggleApart(Near[One].At, Near[Two].At) < Near[One].Apart + Near[Two].Apart)
				{
					Near[One].bMine = true;
					bMore = true;
				}
			}
		}
	}
	FVec2 Middle;
	int InGroup = 0;
	for (std::size_t One = 0; One < Count; ++One)
	{
		if (Near[One].bMine)
		{
			Middle.X += Near[One].At.X;
			Middle.Y += Near[One].At.Y;
			++InGroup;
		}
	}
	if (InGroup == 0)
	{
		return;
	}
	const double AlongX = std::cos(S.Facing);
	const double AlongY = std::sin(S.Facing);
	double Side = (S.Position.Y - Middle.Y / InGroup) * AlongX - (S.Position.X - Middle.X / InGroup) * AlongY >= 0.0 ? 1.0 : -1.0;
	// Not on a side where the group reaches the edge of the place, if the other side is open.
	const auto IsOpen = [&](double Way)
	{
		for (std::size_t One = 0; One < Count; ++One)
		{
			const FVec2 Past{Near[One].At.X - Way * AlongY * Near[One].Apart, Near[One].At.Y + Way * AlongX * Near[One].Apart};
			if (Near[One].bMine && SnaggleApart(ClampToArea(S.Area, Past), Past) > 0.01)
			{
				return false;
			}
		}
		return true;
	};
	if (!IsOpen(Side) && IsOpen(-Side))
	{
		Side = -Side;
	}
	for (std::size_t One = 0; One < Count; ++One)
	{
		const double Dx = S.Position.X - Near[One].At.X;
		const double Dy = S.Position.Y - Near[One].At.Y;
		const double Far = std::hypot(Dx, Dy);
		if (Far >= Near[One].Apart)
		{
			continue;
		}
		const double Ux = Far > 1e-6 ? Dx / Far : 1.0;
		const double Uy = Far > 1e-6 ? Dy / Far : 0.0;
		const double Out = std::fmin(Near[One].Apart - Far, RoundSpeed * StepSeconds);
		const double Round = Dx * AlongX + Dy * AlongY < 0.0 ? 0.5 * RoundSpeed * StepSeconds * Side : 0.0;
		S.Position = ClampToArea(S.Area, FVec2{S.Position.X + Out * Ux - Round * AlongY, S.Position.Y + Out * Uy + Round * AlongX});
	}
}

void FWorld::SnaggleShoves(FSnaggle& S)
{
	for (FWorldCreature& Body : Creatures)
	{
		const double Dx = Body.Position.X - S.Position.X;
		const double Dy = Body.Position.Y - S.Position.Y;
		const double Far = std::hypot(Dx, Dy);
		if (Far >= ShoveApart || !CanReach(S.Area, S.Position, Body.Area, Body.Position))
		{
			continue;
		}
		// To the side that it is on already, so that nobody is pushed along in front.
		const double SideX = -std::sin(S.Facing);
		const double SideY = std::cos(S.Facing);
		const double Way = Dx * SideX + Dy * SideY >= 0.0 ? 1.0 : -1.0;
		const double Move = std::fmin(ShoveApart - Far, ShoveSpeed * StepSeconds);
		if (!Body.Creature.IsDead() && !Body.Creature.IsSleeping())
		{
			Body.Position = ClampToArea(Body.Area, FVec2{Body.Position.X + Way * SideX * Move, Body.Position.Y + Way * SideY * Move});
		}
	}
}

void FWorld::StepSnaggle(FSnaggle& S)
{
	S.bWalkedLastStep = false;
	S.Hunger = Limit(S.Hunger + StepSeconds / HungerSeconds * (S.Doing == ESnaggleDoing::Sleeping ? 0.4 : 1.0));
	S.Fear = Limit(S.Fear - StepSeconds / CalmSeconds);
	S.Temper = Limit(S.Temper - StepSeconds / TemperSeconds);
	if (S.Doing == ESnaggleDoing::Sleeping)
	{
		S.Tiredness = Limit(S.Tiredness - StepSeconds / SleepSeconds);
	}
	else
	{
		S.Tiredness = Limit(S.Tiredness + StepSeconds / (TireByNightSeconds + (TireByDaySeconds - TireByNightSeconds) * Daylight));
	}

	if ((StepCount + S.Id * 7) % FSimClock::StepsPerSecond == 0)
	{
		SnaggleThinks(S);
	}

	switch (S.Doing)
	{
	case ESnaggleDoing::Resting:
	case ESnaggleDoing::Warning:
	case ESnaggleDoing::Sleeping:
		break;

	case ESnaggleDoing::Charging:
	{
		FWorldCreature* Target = FindCreature(S.TargetId);
		if (Target == nullptr || Target->Creature.IsDead() || bSnagglesHarmless || StepCount >= S.UntilStep || !SnaggleMayEnter(Target->Area))
		{
			S.AwayFrom = Target != nullptr ? Target->Position : S.Position;
			S.TargetId = SimWorld::NoCreature;
			SnaggleDo(S, ESnaggleDoing::Leaving, LeaveSeconds);
			break;
		}
		S.Goal = Target->Position;
		S.GoalArea = Target->Area;
		constexpr double Close = SimWorld::SnaggleRadius + StrikeWithin;
		SnaggleWalk(S, ChargeSpeed, Close);
		if (SnaggleApart(S.Position, Target->Position) <= Close && CanReach(S.Area, S.Position, Target->Area, Target->Position))
		{
			SnaggleStrikes(S, *Target);
		}
		break;
	}

	case ESnaggleDoing::Roaming:
		if (SnaggleWalk(S, RoamSpeed, S.bToDen ? 0.1 : 1.2))
		{
			SnaggleDo(S, S.bToDen ? ESnaggleDoing::Sleeping : ESnaggleDoing::Resting, 5.0);
		}
		break;

	case ESnaggleDoing::Seeking:
		if (SnaggleWalk(S, RoamSpeed, SnaggleReach + SimWorld::SnaggleRadius))
		{
			const bool bFood = S.FoodId != SimWorld::NoObject && FindObject(S.FoodId) != nullptr;
			SnaggleDo(S, bFood ? ESnaggleDoing::Eating : ESnaggleDoing::Resting, bFood ? 60.0 : 2.0);
			S.NextBiteStep = StepCount + SnaggleSteps(BiteSeconds);
		}
		break;

	case ESnaggleDoing::Raiding:
	case ESnaggleDoing::CarryingOff:
	{
		FWorldObject* Food = FindObjectMutable(S.FoodId);
		const bool bHasIt = S.Doing == ESnaggleDoing::CarryingOff;
		if (Food == nullptr || Food->bRemoved || Food->BitesLeft <= 0 || Food->bInHand || Food->CarriedById != SimWorld::NoCreature
			|| StepCount >= S.UntilStep || !SnaggleMayEnter(Food->Area))
		{
			S.FoodId = SimWorld::NoObject; // Somebody else has it, or it took too long.
			SnaggleDo(S, ESnaggleDoing::Resting, 2.0);
			break;
		}
		if (!bHasIt)
		{
			S.Goal = Food->Position;
			S.GoalArea = Food->Area;
			if (SnaggleWalk(S, RaidSpeed, MouthAhead) && SnaggleApart(S.Position, Food->Position) <= MouthAhead + 0.01)
			{
				SnaggleTakes(S, *Food);
			}
			break;
		}
		const bool bHome = SnaggleWalk(S, CarryOffSpeed, 0.3);
		Food->Area = S.Area;
		Food->Position = ClampToArea(S.Area, FVec2{S.Position.X + MouthAhead * std::cos(S.Facing), S.Position.Y + MouthAhead * std::sin(S.Facing)});
		Food->MovedAtStep = StepCount;
		if (bHome)
		{
			S.NextBiteStep = StepCount + SnaggleSteps(BiteSeconds);
			SnaggleDo(S, ESnaggleDoing::Eating, 60.0);
		}
		break;
	}

	case ESnaggleDoing::SeekingEgg:
	case ESnaggleDoing::CarryingEgg:
	{
		FWorldObject* Shell = FindObjectMutable(S.FoodId);
		if (S.Doing == ESnaggleDoing::SeekingEgg)
		{
			if (Shell == nullptr || StepCount >= S.UntilStep || !IsEggFree(S, *Shell))
			{
				S.FoodId = SimWorld::NoObject;
				S.NextEggStep = StepCount + SnaggleSteps(EggLostSeconds);
				SnaggleDo(S, ESnaggleDoing::Resting, 2.0);
				break;
			}
			S.Goal = Shell->Position;
			S.GoalArea = Shell->Area;
			if (SnaggleWalk(S, EggSpeed, MouthAhead) && SnaggleApart(S.Position, Shell->Position) <= MouthAhead + 0.01)
			{
				SnaggleTakesEgg(S, *Shell);
			}
			break;
		}
		if (Shell == nullptr || Shell->bRemoved || Shell->bInHand || Shell->CarriedById != SimWorld::NoCreature || StepCount >= S.UntilStep)
		{
			S.FoodId = SimWorld::NoObject; // The hand took it back, or there is no way home.
			SnaggleDo(S, ESnaggleDoing::Resting, 2.0);
			break;
		}
		const bool bHome = SnaggleWalk(S, CarryEggSpeed, MouthAhead);
		Shell->Area = S.Area;
		Shell->Position = ClampToArea(S.Area, FVec2{S.Position.X + MouthAhead * std::cos(S.Facing), S.Position.Y + MouthAhead * std::sin(S.Facing)});
		Shell->MovedAtStep = StepCount;
		if (bHome)
		{
			S.FoodId = SimWorld::NoObject;
			SnaggleDo(S, ESnaggleDoing::Resting, 6.0);
		}
		break;
	}

	case ESnaggleDoing::Playing:
	{
		FWorldObject* Ball = FindObjectMutable(S.FoodId);
		if (Ball == nullptr || Ball->bRemoved || Ball->bInHand || Ball->CarriedById != SimWorld::NoCreature || !SnaggleMayEnter(Ball->Area))
		{
			S.FoodId = SimWorld::NoObject; // Somebody else has it now.
			SnaggleDo(S, ESnaggleDoing::Resting, 2.0);
			break;
		}
		S.Goal = Ball->Position;
		S.GoalArea = Ball->Area;
		// The ball may lie just over the border of the next place.
		if (SnaggleApart(S.Position, Ball->Position) > CrouchFrom || !CanReach(S.Area, S.Position, Ball->Area, Ball->Position))
		{
			SnaggleWalk(S, PlayRunSpeed, 0.5 * CrouchFrom);
			break;
		}
		S.Facing = std::atan2(Ball->Position.Y - S.Position.Y, Ball->Position.X - S.Position.X);
		if (StepCount == S.NextBiteStep)
		{
			SnaggleBats(S, *Ball);
		}
		else if (StepCount > S.NextBiteStep)
		{
			S.NextBiteStep = StepCount + SnaggleSteps(PlayCrouchSeconds);
		}
		break;
	}

	case ESnaggleDoing::Eating:
	{
		FWorldObject* Food = FindObjectMutable(S.FoodId);
		if (Food == nullptr || Food->bRemoved || Food->BitesLeft <= 0 || Food->bInHand || Food->CarriedById != SimWorld::NoCreature
			|| SnaggleApart(Food->Position, S.Position) > SnaggleReach + SimWorld::SnaggleRadius + 0.3)
		{
			S.FoodId = SimWorld::NoObject;
			SnaggleDo(S, ESnaggleDoing::Resting, 1.0);
			break;
		}
		if (StepCount < S.NextBiteStep)
		{
			break;
		}
		S.NextBiteStep = StepCount + SnaggleSteps(BiteSeconds);
		--Food->BitesLeft;
		++S.BitesEaten;
		S.Hunger = Limit(S.Hunger - HungerPerBite);
		// Food that the hand has just laid down near it is a gift.
		const bool bGift = Hand.bPresent && SnaggleApart(Hand.Position, S.Position) <= GiverRange && Food->Id == Hand.LastPutDownId;
		if (bGift)
		{
			S.Trust = Limit(S.Trust + TrustPerGift);
		}
		if (Food->BitesLeft <= 0)
		{
			RemoveObject(*Food);
			S.FoodId = SimWorld::NoObject;
			SnaggleDo(S, ESnaggleDoing::Resting, 1.0);
		}
		break;
	}

	case ESnaggleDoing::Leaving:
	{
		// Straight away from it, and along the edge where there is no further to go.
		double Dx = S.Position.X - S.AwayFrom.X;
		double Dy = S.Position.Y - S.AwayFrom.Y;
		const double Far = std::hypot(Dx, Dy);
		if (Far < 1e-6)
		{
			Dx = std::cos(S.Facing);
			Dy = std::sin(S.Facing);
		}
		else
		{
			Dx /= Far;
			Dy /= Far;
		}
		// Into the next place if its way out lies that way, or else within this one.
		if (S.GoalArea == S.Area || StepCount >= S.PlanUntilStep)
		{
			S.PlanUntilStep = StepCount + SnaggleSteps(LeaveSeconds);
			S.GoalArea = S.Area;
			S.Goal = KeepOffWalls(S.Area, GetArea(S.Area).Setup.Centre, FVec2{S.Position.X + Dx * 8.0, S.Position.Y + Dy * 8.0}, OffWalls);
			double Best = 0.3;
			for (int Link = 0; Link < GetLinkCount(); ++Link)
			{
				const FAreaLink& Join = Links[SnaggleAt(Link)];
				if (Join.bShut || (Join.AreaA != S.Area && Join.AreaB != S.Area) || !SnaggleMayEnter(OtherSide(Link, S.Area)))
				{
					continue;
				}
				const FVec2 Middle = GetArea(OtherSide(Link, S.Area)).Setup.Centre;
				const double Away = SnaggleApart(Middle, S.Position);
				const double Fits = Away > 1e-6 ? ((Middle.X - S.Position.X) * Dx + (Middle.Y - S.Position.Y) * Dy) / Away : 0.0;
				if (Fits > Best)
				{
					Best = Fits;
					S.GoalArea = OtherSide(Link, S.Area);
					S.Goal = Middle;
				}
			}
		}
		SnaggleWalk(S, LeaveSpeed, 0.5);
		break;
	}
	}
	if (S.bWalkedLastStep && S.Doing != ESnaggleDoing::Charging)
	{
		SnaggleShoves(S);
		SnaggleKeepsOut(S);
		ComeOffWalls(S.Area, S.Position, OffWalls, RoundSpeed);
	}
}
