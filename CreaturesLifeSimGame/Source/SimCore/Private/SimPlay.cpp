#include "SimPlay.h"

#include "SimGenome.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace
{
	constexpr double Pi = 3.14159265358979323846;

	// Further than this in one step is not walking: it was carried or put somewhere.
	constexpr double JumpMetres = 2.0;

	double Apart(FVec2 A, FVec2 B)
	{
		return std::hypot(A.X - B.X, A.Y - B.Y);
	}

	// Part of the way from one angle to another, the short way round.
	double TurnBetween(double From, double To, double Share)
	{
		const double Turn = std::remainder(To - From, 2.0 * Pi);
		return From + Turn * Share;
	}

	bool IsLooseOrTool(const FWorld& World, int ObjectId)
	{
		const FWorldObject* Object = World.FindObject(ObjectId);
		if (Object == nullptr || Object->bRemoved)
		{
			return false;
		}
		const FObjectType& Type = World.GetObjectType(Object->Type);
		return Type.bLoose || Type.Tool != ETool::None;
	}
}

FPlaySession::FPlaySession(FWorld& InWorld, const FPlayRules& InRules)
	: World(InWorld)
	, Rules(InRules)
{
	Clock.RestoreStepCount(World.GetStepCount());
	LastSerial = World.GetLastEventSerial();
	// The world may have been saved with the button held down. Nobody holds it now.
	World.PutDown();
	World.StopPointing();
	RememberPoses();
}

int FPlaySession::Advance(double RealSeconds)
{
	if (Clock.IsPaused())
	{
		return 0;
	}
	if (bReleasedWhilePaused)
	{
		// The button was let go during the pause. What the hand carried is put down now.
		bReleasedWhilePaused = false;
		if (World.PutDown())
		{
			Deed = EHandDeed::PutDown;
		}
	}
	PlaceHand();

	const double Seconds = RealSeconds > 0.0 ? RealSeconds : 0.0;
	UnsavedSeconds += Seconds;
	if (bPressed)
	{
		PressedSeconds += Seconds;
	}

	// The hand held still at a thing points at it.
	const bool bAtThing = Pointer.bOverWorld && !bBlocked && !bPressed
		&& (Pointer.CreatureId != SimWorld::NoCreature || Pointer.ObjectId != SimWorld::NoObject);
	StillSeconds = bAtThing ? StillSeconds + Seconds : 0.0;
	if (bAtThing && StillSeconds >= Rules.PointAfterSeconds)
	{
		const FWorldHand& Hand = World.GetHand();
		if (Pointer.CreatureId != SimWorld::NoCreature)
		{
			if (Hand.PointingAtCreatureId != Pointer.CreatureId)
			{
				World.PointAtCreature(Pointer.CreatureId);
			}
		}
		else if (Hand.PointingAtObjectId != Pointer.ObjectId)
		{
			World.PointAtObject(Pointer.ObjectId);
		}
	}

	const int Steps = Clock.Advance(RealSeconds);
	for (int Step = 0; Step < Steps; ++Step)
	{
		RememberPoses();
		World.Step();
	}
	if (Steps > 0)
	{
		GatherNotices();
		if (FollowedId != SimWorld::NoCreature && World.FindCreature(FollowedId) == nullptr)
		{
			FollowedId = SimWorld::NoCreature;
		}
	}
	return Steps;
}

bool FPlaySession::IsSaveDue() const
{
	return UnsavedSeconds >= Rules.SaveEverySeconds;
}

void FPlaySession::NoteSaved()
{
	UnsavedSeconds = 0.0;
}

void FPlaySession::SetPaused(bool bInPaused)
{
	if (bInPaused && !Clock.IsPaused())
	{
		// A half-made scratch or slap is forgotten. What the hand carries it keeps.
		PressedCreatureId = SimWorld::NoCreature;
	}
	Clock.SetPaused(bInPaused);
}

bool FPlaySession::IsPaused() const
{
	return Clock.IsPaused();
}

void FPlaySession::PlaceHand()
{
	if (!Pointer.bOverWorld)
	{
		bBlocked = false;
		return;
	}
	bBlocked = !World.MoveHand(Pointer.Area, Pointer.Position);
}

FPlayPointer FPlaySession::PickAt(FVec2 Ground) const
{
	FPlayPointer Found;
	for (int Area = 0; Area < World.GetAreaCount() && !Found.bOverWorld; ++Area)
	{
		const FAreaSetup& Setup = World.GetArea(Area).Setup;
		if (std::fabs(Ground.X - Setup.Centre.X) <= Setup.HalfSize.X && std::fabs(Ground.Y - Setup.Centre.Y) <= Setup.HalfSize.Y)
		{
			Found.bOverWorld = true;
			Found.Area = Area;
			Found.Position = Ground;
		}
	}
	if (!Found.bOverWorld)
	{
		return Found;
	}

	double Nearest = Rules.PickMetres;
	for (int Index = 0; Index < World.GetCreatureCount(); ++Index)
	{
		const FWorldCreature& Body = World.GetCreatureAt(Index);
		const double Away = Apart(Body.Position, Ground);
		if (Away <= Nearest)
		{
			Nearest = Away;
			Found.CreatureId = Body.Id;
		}
	}
	if (Found.CreatureId != SimWorld::NoCreature)
	{
		return Found;
	}
	for (int Id = 0; Id < World.GetSnaggleCount(); ++Id)
	{
		// It is big, so anywhere on it will do.
		if (Apart(World.GetSnaggleAt(Id).Position, Ground) <= SimWorld::SnaggleRadius)
		{
			Found.SnaggleId = Id;
			return Found;
		}
	}
	for (int Index = 0; Index < World.GetObjectCount(); ++Index)
	{
		const FWorldObject& Object = World.GetObjectAt(Index);
		const double Away = Apart(Object.Position, Ground);
		if (!Object.bRemoved && Object.Id != World.GetHand().CarryingId && Away <= Nearest)
		{
			Nearest = Away;
			Found.ObjectId = Object.Id;
		}
	}
	return Found;
}

void FPlaySession::MovePointer(const FPlayPointer& NewPointer)
{
	const FPlayPointer Before = Pointer;
	Pointer = NewPointer;
	if (Clock.IsPaused())
	{
		return;
	}
	PlaceHand();

	const bool bSameThing = Before.CreatureId == Pointer.CreatureId && Before.ObjectId == Pointer.ObjectId && Before.SnaggleId == Pointer.SnaggleId;
	if (!bSameThing || Apart(StillAt, Pointer.Position) >= Rules.StillMetres)
	{
		StillAt = Pointer.Position;
		StillSeconds = 0.0;
		World.StopPointing();
	}

	if (!bPressed || (PressedCreatureId == SimWorld::NoCreature && PressedSnaggleId < 0))
	{
		return;
	}
	if (Pointer.CreatureId != PressedCreatureId || Pointer.SnaggleId != PressedSnaggleId)
	{
		// The hand slid off, or the creature walked away. That is neither a scratch nor a slap.
		PressedCreatureId = SimWorld::NoCreature;
		PressedSnaggleId = -1;
		return;
	}
	RubbedMetres += Apart(Before.Position, Pointer.Position);
	if (RubbedMetres >= Rules.RubMetres)
	{
		RubbedMetres = 0.0;
		bRubbed = true;
		if (PressedSnaggleId >= 0 ? World.ScratchSnaggle(PressedSnaggleId) : World.Scratch(PressedCreatureId))
		{
			Deed = EHandDeed::Scratched;
		}
	}
}

void FPlaySession::Press()
{
	if (Clock.IsPaused() || !Pointer.bOverWorld || bPressed)
	{
		return;
	}
	PlaceHand();
	if (bBlocked)
	{
		return;
	}
	bPressed = true;
	bRubbed = false;
	PressedSeconds = 0.0;
	RubbedMetres = 0.0;
	PressedCreatureId = Pointer.CreatureId;
	PressedSnaggleId = Pointer.SnaggleId;
	World.StopPointing();
	if (PressedCreatureId == SimWorld::NoCreature && IsLooseOrTool(World, Pointer.ObjectId))
	{
		const FWorldObject* Object = World.FindObject(Pointer.ObjectId);
		const bool bTool = World.GetObjectType(Object->Type).Tool != ETool::None;
		if (World.PickUp(Pointer.ObjectId))
		{
			Deed = bTool ? EHandDeed::FoundTool : EHandDeed::PickedUp;
		}
	}
}

void FPlaySession::Release()
{
	if (!bPressed)
	{
		return;
	}
	bPressed = false;
	const int Creature = PressedCreatureId;
	const int Snaggle = PressedSnaggleId;
	PressedCreatureId = SimWorld::NoCreature;
	PressedSnaggleId = -1;
	if (Clock.IsPaused())
	{
		bReleasedWhilePaused = World.GetHand().CarryingId != SimWorld::NoObject;
		return;
	}
	if (World.PutDown())
	{
		Deed = EHandDeed::PutDown;
		return;
	}
	const bool bTap = !bRubbed && PressedSeconds <= Rules.TapSeconds;
	if (bTap && ((Creature != SimWorld::NoCreature && World.Slap(Creature)) || (Snaggle >= 0 && World.SlapSnaggle(Snaggle))))
	{
		Deed = EHandDeed::Slapped;
	}
}

bool FPlaySession::IsHandBlocked() const
{
	return bBlocked;
}

EHandDeed FPlaySession::TakeDeed()
{
	const EHandDeed Taken = Deed;
	Deed = EHandDeed::None;
	return Taken;
}

int FPlaySession::Type(const char* Text)
{
	return Clock.IsPaused() || Text == nullptr ? -1 : World.Say(Text);
}

bool FPlaySession::NameCreature(int CreatureId, const char* Name)
{
	return !Clock.IsPaused() && Name != nullptr && World.SetName(CreatureId, Name);
}

int FPlaySession::ReadRoster(FRosterLine* Out, int Max) const
{
	int Written = 0;
	for (int Index = 0; Index < World.GetCreatureCount() && Written < Max; ++Index)
	{
		const FWorldCreature& Body = World.GetCreatureAt(Index);
		if (Body.Creature.IsDead())
		{
			continue;
		}
		FRosterLine Line;
		Line.Id = Body.Id;
		Line.Stage = Body.Creature.GetStage();
		Line.Where = FPlaySpot{Body.Area, Body.Position, Body.Facing};
		if (const FLifeRecord* Record = World.FindRecord(Body.Id))
		{
			Line.Name = Record->Name;
		}
		Out[Written++] = Line;
	}
	for (int Index = 0; Index < World.GetEggCount() && Written < Max; ++Index)
	{
		FRosterLine Line;
		Line.bEgg = true;
		Line.Id = World.GetEggAt(Index).ObjectId;
		if (FindObjectSpot(Line.Id, Line.Where))
		{
			Out[Written++] = Line;
		}
	}
	return Written;
}

bool FPlaySession::FindCreatureSpot(int CreatureId, FPlaySpot& Out) const
{
	const FWorldCreature* Body = static_cast<const FWorld&>(World).FindCreature(CreatureId);
	if (Body == nullptr)
	{
		return false;
	}
	Out = FPlaySpot{Body->Area, Body->Position, Body->Facing};
	return true;
}

bool FPlaySession::FindObjectSpot(int ObjectId, FPlaySpot& Out) const
{
	const FWorldObject* Object = World.FindObject(ObjectId);
	if (Object == nullptr || Object->bRemoved)
	{
		return false;
	}
	Out = FPlaySpot{Object->Area, Object->Position, 0.0};
	return true;
}

bool FPlaySession::Follow(int CreatureId)
{
	if (static_cast<const FWorld&>(World).FindCreature(CreatureId) == nullptr)
	{
		return false;
	}
	FollowedId = CreatureId;
	return true;
}

void FPlaySession::StopFollowing()
{
	FollowedId = SimWorld::NoCreature;
}

int FPlaySession::GetFollowed() const
{
	return FollowedId;
}

void FPlaySession::SetWatching(int Area, FVec2 Position, double Range)
{
	WatchedArea = Area;
	WatchedPosition = Position;
	WatchedRange = Range;
}

bool FPlaySession::IsWatched(const FWorldEvent& Event) const
{
	if (FollowedId != SimWorld::NoCreature && Event.CreatureId == FollowedId)
	{
		return true;
	}
	return WatchedArea != SimWorld::NoArea && Event.Area == WatchedArea && Apart(Event.Position, WatchedPosition) <= WatchedRange;
}

void FPlaySession::GatherNotices()
{
	for (int Index = World.FirstEventAfter(LastSerial); Index < World.GetEventCount(); ++Index)
	{
		const FWorldEvent& Event = World.GetEventAt(Index);
		LastSerial = Event.Serial;
		if (Event.bNotice && !IsWatched(Event))
		{
			FPlayNotice Notice;
			Notice.Event = Event;
			Notices.push_back(Notice);
		}
	}
	const int TooMany = static_cast<int>(Notices.size()) - std::max(0, Rules.NoticesKept);
	if (TooMany > 0)
	{
		Notices.erase(Notices.begin(), Notices.begin() + TooMany);
	}
}

int FPlaySession::GetNoticeCount() const
{
	return static_cast<int>(Notices.size());
}

const FPlayNotice& FPlaySession::GetNoticeAt(int Index) const
{
	static const FPlayNotice Blank;
	return Index >= 0 && Index < GetNoticeCount() ? Notices[static_cast<std::size_t>(Index)] : Blank;
}

int FPlaySession::CountUnseenNotices() const
{
	return static_cast<int>(std::count_if(Notices.begin(), Notices.end(), [](const FPlayNotice& Notice) { return !Notice.bSeen; }));
}

bool FPlaySession::PickNotice(int Index, FPlaySpot& Out)
{
	if (Index < 0 || Index >= GetNoticeCount())
	{
		return false;
	}
	FPlayNotice& Notice = Notices[static_cast<std::size_t>(Index)];
	Notice.bSeen = true;
	const FWorldEvent& Event = Notice.Event;
	const bool bEgg = Event.Type == EWorldEvent::EggLaid || Event.Type == EWorldEvent::SnaggleTookEgg; // To where it is now.
	if (bEgg && FindObjectSpot(Event.ObjectId, Out))
	{
		return true;
	}
	if (!bEgg && FindCreatureSpot(Event.CreatureId, Out))
	{
		return true;
	}
	Out = FPlaySpot{Event.Area, Event.Position, 0.0};
	return true;
}

void FPlaySession::RememberPoses()
{
	OldCreatures.clear();
	for (int Index = 0; Index < World.GetCreatureCount(); ++Index)
	{
		const FWorldCreature& Body = World.GetCreatureAt(Index);
		OldCreatures.push_back(FOldPose{Body.Id, FPlaySpot{Body.Area, Body.Position, Body.Facing}});
	}
	OldSnaggles.clear();
	for (int Id = 0; Id < World.GetSnaggleCount(); ++Id)
	{
		const FSnaggle& Snaggle = World.GetSnaggleAt(Id);
		OldSnaggles.push_back(FOldPose{Id, FPlaySpot{Snaggle.Area, Snaggle.Position, Snaggle.Facing}});
	}
	OldObjects.clear();
	for (int Index = 0; Index < World.GetObjectCount(); ++Index)
	{
		const FWorldObject& Object = World.GetObjectAt(Index);
		OldObjects.push_back(FOldPose{Object.Id, FPlaySpot{Object.Area, Object.Position, 0.0}});
	}
}

FPlaySpot FPlaySession::Between(const std::vector<FOldPose>& Old, int Id, const FPlaySpot& Now) const
{
	const auto Found = std::find_if(Old.begin(), Old.end(), [Id](const FOldPose& Pose) { return Pose.Id == Id; });
	if (Found == Old.end() || Apart(Found->Spot.Position, Now.Position) > JumpMetres)
	{
		return Now;
	}
	const double Share = Clock.GetPartStep();
	FPlaySpot Spot = Now;
	Spot.Position.X = Found->Spot.Position.X + (Now.Position.X - Found->Spot.Position.X) * Share;
	Spot.Position.Y = Found->Spot.Position.Y + (Now.Position.Y - Found->Spot.Position.Y) * Share;
	Spot.Facing = TurnBetween(Found->Spot.Facing, Now.Facing, Share);
	return Spot;
}

bool FPlaySession::GetCreaturePose(int CreatureId, FPlaySpot& Out) const
{
	FPlaySpot Now;
	if (!FindCreatureSpot(CreatureId, Now))
	{
		return false;
	}
	Out = Between(OldCreatures, CreatureId, Now);
	return true;
}

bool FPlaySession::GetObjectPose(int ObjectId, FPlaySpot& Out) const
{
	FPlaySpot Now;
	if (!FindObjectSpot(ObjectId, Now))
	{
		return false;
	}
	// What the hand carries is drawn at the hand, with no lag behind the mouse.
	Out = World.GetHand().CarryingId == ObjectId ? Now : Between(OldObjects, ObjectId, Now);
	return true;
}

bool FPlaySession::GetSnagglePose(int SnaggleId, FPlaySpot& Out) const
{
	if (SnaggleId < 0 || SnaggleId >= World.GetSnaggleCount())
	{
		return false;
	}
	const FSnaggle& Snaggle = World.GetSnaggleAt(SnaggleId);
	Out = Between(OldSnaggles, SnaggleId, FPlaySpot{Snaggle.Area, Snaggle.Position, Snaggle.Facing});
	return true;
}

int SimPlay::LayFirstEggs(FWorld& World, int Area, FVec2 Centre, const int* Starters, int Count)
{
	constexpr double FirstHatchSeconds = 60.0;
	constexpr double SecondsBetween = 30.0;
	constexpr double RingMetres = 1.5;
	int Laid = 0;
	for (int Index = 0; Index < Count; ++Index)
	{
		const double Turn = 2.0 * Pi * Index / Count;
		const FVec2 Where{Centre.X + RingMetres * std::cos(Turn), Centre.Y + RingMetres * std::sin(Turn)};
		const int Egg = World.AddEgg(SimGenome::MakeStarter(Starters[Index]), Index % 2 == 0 ? ESex::Female : ESex::Male,
			Area, Where, FirstHatchSeconds + SecondsBetween * Index);
		Laid += Egg != SimWorld::NoObject ? 1 : 0;
	}
	return Laid;
}
