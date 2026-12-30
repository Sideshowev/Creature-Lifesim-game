#include "SimClock.h"
#include "SimWorld.h"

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
	// One it does not know yet startles it. A gentle hand is still remembered.
	if (S.Trust < HandWelcomeFrom)
	{
		S.Fear = Limit(S.Fear + 0.15);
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

void FWorld::SnaggleDo(FSnaggle& S, ESnaggleDoing Doing, double Seconds)
{
	S.Doing = Doing;
	S.UntilStep = StepCount + SnaggleSteps(Seconds);
}

bool FWorld::SnaggleWalk(FSnaggle& S, double Speed, double StopWithin)
{
	if (S.Area == S.GoalArea && SnaggleApart(S.Position, S.Goal) <= StopWithin)
	{
		return true;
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
			bStranger = true;
		}
	}
	const bool bHandHere = Hand.bPresent && CanReach(S.Area, S.Position, Hand.Area, Hand.Position);
	const double HandFar = bHandHere ? SnaggleApart(S.Position, Hand.Position) : 1000.0;
	if (S.Trust < HandWelcomeFrom && HandFar < Closest)
	{
		Closest = HandFar;
		Stranger = Hand.Position;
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
	if (S.Doing == ESnaggleDoing::Warning || S.Doing == ESnaggleDoing::Leaving)
	{
		if (StepCount < S.UntilStep)
		{
			return;
		}
		// It has said its piece. If nobody took the hint, it leaves.
		if (S.Doing == ESnaggleDoing::Warning && bStranger)
		{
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
			SnaggleDo(S, ESnaggleDoing::Seeking, 60.0);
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
	if (S.Doing == ESnaggleDoing::Roaming || S.Random.NextChance(0.4))
	{
		SnaggleDo(S, ESnaggleDoing::Resting, 4.0 + 10.0 * S.Random.NextUnit());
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

void FWorld::StepSnaggle(FSnaggle& S)
{
	S.bWalkedLastStep = false;
	S.Hunger = Limit(S.Hunger + StepSeconds / HungerSeconds * (S.Doing == ESnaggleDoing::Sleeping ? 0.4 : 1.0));
	S.Fear = Limit(S.Fear - StepSeconds / CalmSeconds);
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
			S.Goal = ClampToArea(S.Area, FVec2{S.Position.X + Dx * 8.0, S.Position.Y + Dy * 8.0});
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
}
