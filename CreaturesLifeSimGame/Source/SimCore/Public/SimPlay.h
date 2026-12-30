// One sitting at the game: what stands between the player's mouse and
// keyboard and the world (scope doc, Step 10: The hand, teaching and player
// screens).
//
// The view, in Unreal, works out what is under the mouse and calls
// MovePointer, Press and Release. It calls Advance once a frame, and draws
// things where GetCreaturePose and GetObjectPose say. Everything else happens here, so it can be tested
// without Unreal: rubbing scratches, tapping slaps, pressing on a loose thing
// carries it, holding the hand still at a thing points at it. The creature
// list, the notices and following a creature are here too.
//
// Nothing here is saved with the world. A new session starts fresh.

#pragma once

#include "SimApi.h"
#include "SimClock.h"
#include "SimWorld.h"

#include <cstdint>
#include <vector>

struct FPlayRules
{
	double TapSeconds = 0.25;       // A press on a creature let go within this, without rubbing, is a slap.
	double RubMetres = 0.4;         // Moving this far over a creature while pressing is one scratch.
	double PointAfterSeconds = 0.5; // The hand held still at a thing this long points at it.
	double StillMetres = 0.1;       // Moving less than this counts as still.
	double PickMetres = 0.6;        // How close the mouse must be to a thing to be at it.
	int NoticesKept = 32;
	double SaveEverySeconds = 300.0;   // The world saves by itself after this much play.
};

// What the view finds under the mouse. At most one of the three ids is set.
struct FPlayPointer
{
	bool bOverWorld = false;                 // False over a screen, or the sky.
	int Area = SimWorld::NoArea;
	FVec2 Position;
	int CreatureId = SimWorld::NoCreature;
	int ObjectId = SimWorld::NoObject;
	int SnaggleId = -1;
};

// What the hand did last, for the view to show and sound.
enum class EHandDeed : std::uint8_t
{
	None,
	Scratched,
	Slapped,
	PickedUp,
	PutDown,
	FoundTool
};

struct FPlaySpot
{
	int Area = SimWorld::NoArea;
	FVec2 Position;
	double Facing = 0.0;
};

// One line of the creature list: a living creature or an egg.
struct FRosterLine
{
	bool bEgg = false;
	int Id = SimWorld::NoCreature;           // The creature's id, or the egg object's.
	std::array<char, 24> Name{};             // Empty until the player names it. An egg has none.
	ELifeStage Stage = ELifeStage::Baby;     // Means nothing for an egg.
	FPlaySpot Where;
};

struct FPlayNotice
{
	FWorldEvent Event;
	bool bSeen = false;
};

class SIMCORE_API FPlaySession
{
public:
	// The world must outlive the session. Nobody else may step it meanwhile.
	explicit FPlaySession(FWorld& InWorld, const FPlayRules& InRules = FPlayRules());

	// Time. Advance runs the world for this much real time and returns how
	// many steps it took. A plain pause stops everything, and nothing can be
	// done to the world while it lasts: the hand stays where it was, and
	// presses and typed words do nothing.
	int Advance(double RealSeconds);

	// Saving. The game saves by itself at intervals and on quitting, and
	// there is no other way to save (scope doc, Step 1). When IsSaveDue is
	// true the game puts the world on its shelf and calls NoteSaved.
	bool IsSaveDue() const;
	void NoteSaved();
	void SetPaused(bool bInPaused);
	bool IsPaused() const;

	// What is under the mouse, given where the mouse meets the ground: the
	// nearest creature within PickMetres, or else the nearest object. A dead
	// creature counts. What the hand carries does not.
	FPlayPointer PickAt(FVec2 Ground) const;

	// The hand. The view calls MovePointer once a frame, before Advance,
	// since a creature can walk out from under a mouse that lies still. It
	// calls Press and Release for the button. While the mouse is over a
	// screen the hand waits where it was.
	void MovePointer(const FPlayPointer& Pointer);
	void Press();
	void Release();
	bool IsHandBlocked() const;              // The mouse is over a place the hand cannot go: a sealed hall.
	EHandDeed TakeDeed();                    // What the hand did since the last call. None if nothing.

	// The keyboard. Returns how many creatures heard, or -1 if none could:
	// paused, no hand in the world, or nothing typed was a word.
	int Type(const char* Text);

	// Names a creature. The name is also the word it learns as its own.
	// Returns false while paused.
	bool NameCreature(int CreatureId, const char* Name);

	// The creature list: the living first, in the order they arrived, then
	// the eggs. Returns how many were written, at most Max.
	int ReadRoster(FRosterLine* Out, int Max) const;

	// Where to look to see this creature or egg now. False if there is none.
	bool FindCreatureSpot(int CreatureId, FPlaySpot& Out) const;
	bool FindObjectSpot(int ObjectId, FPlaySpot& Out) const;

	// Follow mode keeps one creature in view. It ends by itself when the
	// creature's body is gone. Returns false if there is no such creature.
	bool Follow(int CreatureId);
	void StopFollowing();
	int GetFollowed() const;
	const FWorld& GetWorld() const { return World; }

	// Tells the session what the player can see, so that it gives no notice
	// of a thing they just watched happen. Area NoArea: nothing is in view.
	void SetWatching(int Area, FVec2 Position, double Range);

	// Quiet notices of big moments the player was not watching, oldest
	// first. Picking one marks it seen and says where to jump: to the
	// creature or the egg if it is still there, or else to where it happened.
	int GetNoticeCount() const;
	const FPlayNotice& GetNoticeAt(int Index) const;
	int CountUnseenNotices() const;
	bool PickNotice(int Index, FPlaySpot& Out);

	// Where to draw a creature or an object this frame. The world moves
	// twenty times a second, so this is part of the way from where it was a
	// step ago to where it is now. False if there is no such thing.
	bool GetCreaturePose(int CreatureId, FPlaySpot& Out) const;
	bool GetObjectPose(int ObjectId, FPlaySpot& Out) const;
	bool GetSnagglePose(int SnaggleId, FPlaySpot& Out) const;

private:
	struct FOldPose
	{
		int Id = 0;
		FPlaySpot Spot;
	};

	void PlaceHand();
	void RememberPoses();
	void GatherNotices();
	bool IsWatched(const FWorldEvent& Event) const;
	FPlaySpot Between(const std::vector<FOldPose>& Old, int Id, const FPlaySpot& Now) const;

	FWorld& World;
	FPlayRules Rules;
	double UnsavedSeconds = 0.0;
	FSimClock Clock;

	FPlayPointer Pointer;
	bool bPressed = false;
	bool bReleasedWhilePaused = false;
	bool bBlocked = false;
	int PressedCreatureId = SimWorld::NoCreature;    // The creature this press began on.
	int PressedSnaggleId = -1;                       // Or the Snaggle.
	bool bRubbed = false;
	double PressedSeconds = 0.0;
	double RubbedMetres = 0.0;
	double StillSeconds = 0.0;
	FVec2 StillAt;
	EHandDeed Deed = EHandDeed::None;

	int FollowedId = SimWorld::NoCreature;
	int WatchedArea = SimWorld::NoArea;
	FVec2 WatchedPosition;
	double WatchedRange = 0.0;

	std::vector<FPlayNotice> Notices;
	std::int64_t LastSerial = 0;

	std::vector<FOldPose> OldCreatures;
	std::vector<FOldPose> OldObjects;
	std::vector<FOldPose> OldSnaggles;
};

namespace SimPlay
{
	// A new world starts with the player choosing starter genomes for the
	// first eggs. Lays one egg for each, round Centre. They take turns,
	// female then male, so any two are a pair, and hatch one after another
	// from a minute in. Returns how many were laid.
	SIMCORE_API int LayFirstEggs(FWorld& World, int Area, FVec2 Centre, const int* Starters, int Count);
}
