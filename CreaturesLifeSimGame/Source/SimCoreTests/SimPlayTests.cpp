// One sitting at the game: mouse, keyboard, pause, the creature list and the
// notices (scope doc, Step 10: The hand, teaching and player screens).

#include "SimTest.h"
#include "SimPlay.h"
#include "SimWorldKit.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace
{
	constexpr double Frame = 1.0 / 60.0;

	// A room with a toy, a fruit plant and one grown creature that stands still.
	struct FPlayRoom
	{
		FWorld World{91};
		SimWorldKit::FStandardTypes Types;
		int Room = 0;
		int Toy = 0;
		int Plant = 0;
		int Wembit = 0;

		FPlayRoom()
		{
			Types = SimWorldKit::AddStandardTypes(World);
			FAreaSetup Setup;
			Setup.HalfSize = FVec2{10.0, 10.0};
			Room = World.AddArea(Setup);
			Toy = World.AddObject(Types.Toy, Room, FVec2{-5.0, 0.0});
			Plant = World.AddObject(Types.FruitPlant, Room, FVec2{-5.0, 5.0});
			FCreatureGenes Genes;
			Genes.Brain.ExploreBase = 0.0;
			Genes.Brain.ExploreWhenBored = 0.0;
			Genes.Brain.ExploreWhenYoung = 0.0;
			Genes.Brain.ScoreNoise = 0.0;
			Wembit = World.AddCreature(FCreature(Genes, 91, 5), Room, FVec2{0.0, 0.0});
		}

		FPlayPointer At(FVec2 Position, int CreatureId = SimWorld::NoCreature, int ObjectId = SimWorld::NoObject) const
		{
			FPlayPointer Pointer;
			Pointer.bOverWorld = true;
			Pointer.Area = Room;
			Pointer.Position = Position;
			Pointer.CreatureId = CreatureId;
			Pointer.ObjectId = ObjectId;
			return Pointer;
		}

		FPlayPointer OnWembit(double Aside = 0.2) const
		{
			const FVec2 Where = World.FindCreature(Wembit)->Position;
			return At(FVec2{Where.X + Aside, Where.Y}, Wembit);
		}

		int Scratches() const { return World.FindCreature(Wembit)->TimesScratched; }
		int Slaps() const { return World.FindCreature(Wembit)->TimesSlapped; }
	};

	void Frames(FPlaySession& Session, double Seconds)
	{
		for (double Gone = 0.0; Gone < Seconds; Gone += Frame)
		{
			Session.Advance(Frame);
		}
	}
}

SIM_TEST(Play_ATapSlapsAndARubScratches)
{
	FPlayRoom Room;
	FPlaySession Session(Room.World);
	Session.MovePointer(Room.OnWembit());

	// Quickly down and up: a slap.
	Session.Press();
	Frames(Session, 0.1);
	Session.Release();
	SIM_CHECK(Session.TakeDeed() == EHandDeed::Slapped);
	SIM_CHECK(Session.TakeDeed() == EHandDeed::None);
	SIM_CHECK(Room.Slaps() == 1);
	SIM_CHECK(Room.Scratches() == 0);
	Frames(Session, 3.0);

	// Down, and back and forth over it: scratches, and no slap at the end.
	Session.Press();
	for (int Move = 0; Move < 120; ++Move)
	{
		Session.MovePointer(Room.OnWembit(Move % 2 == 0 ? 0.25 : -0.05));
		Session.Advance(Frame);
	}
	Session.Release();
	SIM_CHECK(Session.TakeDeed() == EHandDeed::Scratched);
	SIM_CHECK(Room.Scratches() >= 1);
	SIM_CHECK(Room.Slaps() == 1);
	Frames(Session, 3.0);

	// Held down and let go without moving: a change of mind. Nothing happens.
	const int ScratchesBefore = Room.Scratches();
	Session.MovePointer(Room.OnWembit());
	Session.Press();
	Frames(Session, 1.0);
	Session.Release();
	SIM_CHECK(Session.TakeDeed() == EHandDeed::None);
	SIM_CHECK(Room.Slaps() == 1);
	SIM_CHECK(Room.Scratches() == ScratchesBefore);

	// A press that slides off the creature is no slap either.
	Session.Press();
	Session.MovePointer(Room.At(FVec2{3.0, 3.0}));
	Session.Release();
	SIM_CHECK(Room.Slaps() == 1);
}

SIM_TEST(Play_PressingOnALooseThingCarriesIt)
{
	FPlayRoom Room;
	FPlaySession Session(Room.World);

	// A plant is fixed. Pressing on it does nothing.
	Session.MovePointer(Room.At(FVec2{-5.0, 5.0}, SimWorld::NoCreature, Room.Plant));
	Session.Press();
	SIM_CHECK(Room.World.GetHand().CarryingId == SimWorld::NoObject);
	Session.Release();
	SIM_CHECK(Session.TakeDeed() == EHandDeed::None);

	Session.MovePointer(Room.At(FVec2{-5.0, 0.0}, SimWorld::NoCreature, Room.Toy));
	Session.Press();
	SIM_CHECK(Session.TakeDeed() == EHandDeed::PickedUp);
	SIM_CHECK(Room.World.GetHand().CarryingId == Room.Toy);
	Frames(Session, 0.5);

	// It goes with the mouse, and is drawn right at it.
	Session.MovePointer(Room.At(FVec2{2.0, -3.0}));
	FPlaySpot Drawn;
	SIM_CHECK(Session.GetObjectPose(Room.Toy, Drawn));
	SIM_CHECK(Drawn.Position.X == 2.0 && Drawn.Position.Y == -3.0);
	Session.Release();
	SIM_CHECK(Session.TakeDeed() == EHandDeed::PutDown);
	SIM_CHECK(Room.World.GetHand().CarryingId == SimWorld::NoObject);
	SIM_CHECK(Room.World.FindObject(Room.Toy)->Position.X == 2.0);
	SIM_CHECK(Room.Slaps() == 0);
}

SIM_TEST(Play_AStillHandPoints)
{
	FPlayRoom Room;
	FPlaySession Session(Room.World);
	const FPlayPointer OnToy = Room.At(FVec2{-5.0, 0.0}, SimWorld::NoCreature, Room.Toy);
	for (double Gone = 0.0; Gone < 0.4; Gone += Frame)
	{
		Session.MovePointer(OnToy);
		Session.Advance(Frame);
	}
	SIM_CHECK(Room.World.GetHand().PointingAtObjectId == SimWorld::NoObject);
	for (double Gone = 0.0; Gone < 0.3; Gone += Frame)
	{
		Session.MovePointer(OnToy);
		Session.Advance(Frame);
	}
	SIM_CHECK(Room.World.GetHand().PointingAtObjectId == Room.Toy);

	// Moving away stops it at once.
	Session.MovePointer(Room.At(FVec2{-3.0, 0.0}));
	SIM_CHECK(Room.World.GetHand().PointingAtObjectId == SimWorld::NoObject);
}

SIM_TEST(Play_FindsWhatIsUnderTheMouse)
{
	FPlayRoom Room;
	FPlaySession Session(Room.World);
	FPlayPointer Found = Session.PickAt(FVec2{0.3, 0.3});
	SIM_CHECK(Found.bOverWorld && Found.Area == Room.Room);
	SIM_CHECK(Found.CreatureId == Room.Wembit && Found.ObjectId == SimWorld::NoObject);
	Found = Session.PickAt(FVec2{-5.2, 0.1});
	SIM_CHECK(Found.ObjectId == Room.Toy && Found.CreatureId == SimWorld::NoCreature);
	Found = Session.PickAt(FVec2{3.0, 3.0});
	SIM_CHECK(Found.bOverWorld && Found.ObjectId == SimWorld::NoObject && Found.CreatureId == SimWorld::NoCreature);
	SIM_CHECK(!Session.PickAt(FVec2{50.0, 0.0}).bOverWorld);

	// With a toy in hand the mouse finds what is under the toy.
	Session.MovePointer(Session.PickAt(FVec2{-5.0, 0.0}));
	Session.Press();
	SIM_CHECK(Room.World.GetHand().CarryingId == Room.Toy);
	SIM_CHECK(Session.PickAt(FVec2{-5.0, 0.0}).ObjectId == SimWorld::NoObject);
}

SIM_TEST(Play_NothingCanBeDoneWhilePaused)
{
	FPlayRoom Room;
	FPlaySession Session(Room.World);
	Session.MovePointer(Room.OnWembit());
	Session.Advance(0.05);
	const std::int64_t Steps = Room.World.GetStepCount();
	const FVec2 HandAt = Room.World.GetHand().Position;

	Session.SetPaused(true);
	SIM_CHECK(Session.Advance(10.0) == 0);
	Session.Press();
	Session.Release();
	Session.MovePointer(Room.At(FVec2{4.0, 4.0}));
	SIM_CHECK(Session.Type("toy") == -1);
	SIM_CHECK(!Session.NameCreature(Room.Wembit, "Bramble"));
	SIM_CHECK(Room.World.GetStepCount() == Steps);
	SIM_CHECK(Room.Slaps() == 0);
	SIM_CHECK(Room.World.GetHand().Position.X == HandAt.X && Room.World.GetHand().Position.Y == HandAt.Y);

	// The hand goes to the mouse when play goes on, with no jump in time.
	Session.SetPaused(false);
	SIM_CHECK(Session.Advance(0.05) == 1);
	SIM_CHECK(Room.World.GetHand().Position.X == 4.0);
	SIM_CHECK(Session.Type("toy") >= 0);
	SIM_CHECK(Session.NameCreature(Room.Wembit, "Bramble"));

	// Letting go of the button during a pause puts the toy down once play goes on.
	Session.MovePointer(Room.At(FVec2{-5.0, 0.0}, SimWorld::NoCreature, Room.Toy));
	Session.Press();
	SIM_CHECK(Room.World.GetHand().CarryingId == Room.Toy);
	Session.SetPaused(true);
	Session.Release();
	SIM_CHECK(Room.World.GetHand().CarryingId == Room.Toy);
	Session.SetPaused(false);
	Session.Advance(0.05);
	SIM_CHECK(Room.World.GetHand().CarryingId == SimWorld::NoObject);

	// A pause in the middle of a tap forgets the tap.
	Session.MovePointer(Room.OnWembit());
	Session.Press();
	Session.SetPaused(true);
	Session.SetPaused(false);
	Session.Release();
	SIM_CHECK(Room.Slaps() == 0);
}

SIM_TEST(Play_TheListHoldsTheLivingAndTheEggs)
{
	FPlayRoom Room;
	const int Starters[3] = {0, 1, 2};
	SIM_CHECK(SimPlay::LayFirstEggs(Room.World, Room.Room, FVec2{5.0, 5.0}, Starters, 3) == 3);
	FPlaySession Session(Room.World);
	SIM_CHECK(Session.NameCreature(Room.Wembit, "Bramble"));

	FRosterLine Lines[8];
	SIM_CHECK(Session.ReadRoster(Lines, 8) == 4);
	SIM_CHECK(!Lines[0].bEgg && Lines[0].Id == Room.Wembit && std::string(Lines[0].Name.data()) == "Bramble");
	SIM_CHECK(Lines[1].bEgg && Lines[2].bEgg && Lines[3].bEgg);
	SIM_CHECK(std::hypot(Lines[1].Where.Position.X - 5.0, Lines[1].Where.Position.Y - 5.0) < 2.0);
	SIM_CHECK(Session.ReadRoster(Lines, 2) == 2);

	// They hatch one after another, from a minute in, and any two are a pair.
	Frames(Session, 61.0);
	SIM_CHECK(Room.World.GetEggCount() == 2);
	Frames(Session, 31.0);
	SIM_CHECK(Room.World.GetEggCount() == 1);
	SIM_CHECK(Room.World.GetCreatureCount() == 3);
	SIM_CHECK(Room.World.GetCreatureAt(1).Creature.GetSex() == ESex::Female);
	SIM_CHECK(Room.World.GetCreatureAt(2).Creature.GetSex() == ESex::Male);
}

SIM_TEST(Play_NoticesOnlyWhatThePlayerWasNotWatching)
{
	FPlayRoom Room;
	const int Starters[2] = {0, 1};
	SimPlay::LayFirstEggs(Room.World, Room.Room, FVec2{5.0, 5.0}, Starters, 2);
	FPlaySession Session(Room.World);

	// Looking the other way when the first one hatches.
	Session.SetWatching(Room.Room, FVec2{-8.0, -8.0}, 3.0);
	Frames(Session, 61.0);
	SIM_CHECK(Session.GetNoticeCount() == 1);
	SIM_CHECK(Session.CountUnseenNotices() == 1);
	SIM_CHECK(Session.GetNoticeAt(0).Event.Type == EWorldEvent::Hatched);

	// Picking it jumps to where the hatchling is now, and marks it seen.
	const int Hatchling = Session.GetNoticeAt(0).Event.CreatureId;
	FPlaySpot Jump;
	SIM_CHECK(Session.PickNotice(0, Jump));
	SIM_CHECK(Jump.Position.X == Room.World.FindCreature(Hatchling)->Position.X);
	SIM_CHECK(Session.CountUnseenNotices() == 0);
	SIM_CHECK(!Session.PickNotice(1, Jump));

	// Watching the eggs when the second one does.
	Session.SetWatching(Room.Room, FVec2{5.0, 5.0}, 3.0);
	Frames(Session, 31.0);
	SIM_CHECK(Room.World.GetEggCount() == 0);
	SIM_CHECK(Session.GetNoticeCount() == 1);
}

SIM_TEST(Play_FollowingEndsWhenTheBodyIsGone)
{
	FPlayRoom Room;
	FPlaySession Session(Room.World);
	SIM_CHECK(!Session.Follow(999));
	SIM_CHECK(Session.Follow(Room.Wembit));
	Room.World.FindCreature(Room.Wembit)->Creature.GetChemistry().Set(EChemical::Health, 0.0);
	Frames(Session, 1.0);
	SIM_CHECK(Room.World.FindCreature(Room.Wembit)->Creature.IsDead());
	SIM_CHECK(Session.GetFollowed() == Room.Wembit);   // The body is still there to see.
	SIM_CHECK(Session.GetNoticeCount() == 0);          // They watched it happen.
	Frames(Session, Room.World.GetRules().BodyStaysSeconds + 1.0);
	SIM_CHECK(Session.GetFollowed() == SimWorld::NoCreature);
}

SIM_TEST(Play_MovementIsDrawnSmoothly)
{
	// Six creatures in a valley, drawn at 60 frames a second while the world
	// moves at 20. No creature may jump between frames.
	FWorld World(92);
	const SimWorldKit::FTestValley Valley = SimWorldKit::BuildTestValley(World);
	for (int Index = 0; Index < 6; ++Index)
	{
		World.AddCreature(SimGenome::MakeStarter(Index % 5), Index % 2 == 0 ? ESex::Female : ESex::Male, Valley.Cradle,
			FVec2{-2.5 + Index, 0.0});
	}
	FPlaySession Session(World);
	double Furthest = 0.0;
	double FurthestStep = 0.0;
	double Walked = 0.0;
	std::vector<FPlaySpot> Before(6);
	std::vector<FVec2> BeforeStep(6);
	for (int Shown = 0; Shown < 60 * 120; ++Shown)
	{
		const int Steps = Session.Advance(Frame);
		for (int Index = 0; Index < 6; ++Index)
		{
			FPlaySpot Now;
			SIM_CHECK(Session.GetCreaturePose(World.GetCreatureAt(Index).Id, Now));
			const FVec2 True = World.GetCreatureAt(Index).Position;
			if (Shown > 0)
			{
				const std::size_t At = static_cast<std::size_t>(Index);
				const double Moved = std::hypot(Now.Position.X - Before[At].Position.X, Now.Position.Y - Before[At].Position.Y);
				Furthest = Moved > Furthest ? Moved : Furthest;
				Walked += Moved;
				if (Steps > 0)
				{
					FurthestStep = std::max(FurthestStep, std::hypot(True.X - BeforeStep[At].X, True.Y - BeforeStep[At].Y));
				}
			}
			Before[static_cast<std::size_t>(Index)] = Now;
			BeforeStep[static_cast<std::size_t>(Index)] = True;
		}
	}
	SIM_CHECK(Walked > 10.0);
	SIM_CHECK(Furthest < 0.4 * FurthestStep);   // A third of a step at 60 frames a second.
}

SIM_TEST(Play_AMouseAndAKeyboardAreEnoughToTeachAWord)
{
	// The whole way from the mouse to a word said back. The player holds the
	// mouse at a toy until the hand points, waits for the pupil to look, and
	// types the word. A lesson every forty seconds or so.
	FWorld World(94);
	const SimWorldKit::FTestValley Valley = SimWorldKit::BuildTestValley(World);
	const int Pupil = World.AddCreature(SimGenome::MakeStarter(1), ESex::Female, Valley.Cradle, FVec2{0.0, 0.0});
	FPlaySession Session(World);
	const auto Show = [&](FVec2 Mouse)
	{
		Session.MovePointer(Session.PickAt(Mouse));
		Session.Advance(Frame);
	};
	int Lessons = 0;
	bool bSaidBack = false;
	for (int Try = 0; Try < 60 && !bSaidBack; ++Try)
	{
		// The toy nearest to the pupil.
		const FWorldCreature& Body = World.GetCreatureAt(0);
		int Toy = SimWorld::NoObject;
		double Nearest = 6.0;
		for (int Index = 0; Index < World.GetObjectCount(); ++Index)
		{
			const FWorldObject& Object = World.GetObjectAt(Index);
			const double Away = std::hypot(Object.Position.X - Body.Position.X, Object.Position.Y - Body.Position.Y);
			if (!Object.bRemoved && World.GetObjectType(Object.Type).Kind == EObjectKind::Toy && Away < Nearest)
			{
				Nearest = Away;
				Toy = Object.Id;
			}
		}
		FPlaySpot Spot;
		bool bLooked = false;
		for (int Shown = 0; Shown < 12 * 60 && !bLooked && Session.FindObjectSpot(Toy, Spot); ++Shown)
		{
			Show(Spot.Position);
			bLooked = World.GetHand().PointingAtObjectId == Toy && !Body.Creature.IsSleeping()
				&& Body.Creature.GetFocusKind() == static_cast<int>(EObjectKind::Toy);
		}
		if (bLooked && Session.Type("toy") > 0)
		{
			++Lessons;
		}
		for (int Shown = 0; Shown < 40 * 60; ++Shown)
		{
			Show(World.GetHand().Position);
			for (int Index = 0; Index < World.GetUtteranceCount(); ++Index)
			{
				const FUtterance& Said = World.GetUtteranceAt(Index);
				bSaidBack = bSaidBack || (Said.SpeakerId == Pupil && Said.bSaidBack && std::string(Said.Words[0].data()) == "toy");
			}
		}
	}
	SIM_CHECK(bSaidBack);
	SIM_CHECK(Lessons >= 4 && Lessons <= 14);
}
