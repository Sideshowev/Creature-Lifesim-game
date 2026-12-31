// The world creatures live in (scope doc, Step 9: World and ecology, and
// Step 4: Senses and attention).
//
// The world is made of areas, each about the size of a room, joined by open
// ground or by doorways. Objects and creatures stand on flat ground inside
// an area. Every area is simulated all the time, watched or not.
//
// Each step the world tells every creature what it can sense, lets the
// creature's own brain choose an action, and then carries that action out:
// it moves the creature's body and applies what the action does. The world
// never chooses for a creature.
//
// This is the simulation's own simple picture of the world: flat rectangles,
// no heights. The real layout is drawn later, with the art, and the game will
// place things by these positions.
//
// Distances are in metres, times in seconds of play, angles in radians.
// The numbers in FWorldRules and FObjectType are starting values for tuning.

#pragma once

#include "SimApi.h"
#include "SimCreature.h"
#include "SimGenome.h"
#include "SimRandom.h"
#include "SimTypes.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

struct FVec2
{
	double X = 0.0;
	double Y = 0.0;
};

// What an area can smell of. Smell spreads from area to area, so it reaches round corners.
enum class ESmell : std::uint8_t
{
	Food,
	Fruit,
	Creature,
	Hazard,

	Count = 4
};

namespace SimWorld
{
	constexpr int SmellCount = static_cast<int>(ESmell::Count);
	constexpr int NoObject = -1;
	constexpr int NoCreature = -1;
	constexpr int NoArea = -1;
	constexpr int NoType = -1;

	// The smell an object of this kind gives off, or -1 if it has none.
	SIMCORE_API int SmellOfKind(EObjectKind Kind);
}

// One area: a rectangle of flat ground.
struct FAreaSetup
{
	FVec2 Centre;
	FVec2 HalfSize{5.0, 5.0};
	double Openness = 1.0;   // How much daylight reaches it: 1 under open sky, 0 deep in a cave.
	double Warmth = 0.7;     // 0 to 1.
	double Lamp = 0.0;       // Light of its own, day and night. 0 to 1.

	// A hall the Sennow shut. The caretaker's hand cannot go in until a gate
	// into it has been opened, so what lies inside has to be reached by
	// teaching a creature to open the gate.
	bool bSealed = false;

	// How high its floor is. Creatures walk, see and reach as they do on the
	// flat: this is for showing the world, and for the hand to find a floor.
	double FloorHeight = 0.0;   // Metres above the open ground, at its centre.
	double RiseEast = 0.0;      // Metres higher for each metre further east. A ramp.
	double RiseNorth = 0.0;     // And for each metre further north.
};

struct FArea
{
	FAreaSetup Setup;
	double Light = 0.0;      // Now. 0 dark, 1 full daylight.
	std::array<double, SimWorld::SmellCount> Smell{};   // Now. 0 to 1 each.
	bool bUnsealed = false;  // A gate into it has been opened.
};

// Where two areas join. A creature crosses at Point, and can see and walk
// through an opening this wide to each side of it.
struct FAreaLink
{
	int AreaA = SimWorld::NoArea;
	int AreaB = SimWorld::NoArea;
	FVec2 Point;
	double HalfWidth = 1.0;
	bool bDoorway = false;   // A doorway in a wall, or open ground.
	bool bAlongY = false;    // The opening runs north to south (worked out when the areas are joined).
	bool bShut = false;      // A gate stands shut in it. Nothing is seen, smelled, reached or walked to through it.
};

// The caretaker's tools (scope doc, Step 10). Each is something the Sennow
// left behind, lying somewhere in the world. Picking one up puts it in the
// caretaker's kit for good. A tool lets the caretaker see more or care
// better. None of them controls a creature.
enum class ETool : std::uint8_t
{
	None,
	HealthScanner,   // A creature's health and age.
	DriveScanner,    // Its six drives.
	WordLog,         // The words it knows and what each means to it.
	FamilyLog,       // Its parents and children.
	Beacon,          // A sound that carries further than typed words.
	ChemScanner,     // Its chemicals over time.
	BrainScanner     // What it attends to and why it chose what it did.
};

namespace SimWorld
{
	constexpr int ToolCount = 8;     // Counting None.
	constexpr double SnaggleRadius = 0.6;   // Metres. How big a Snaggle is.

	// What the beacon sounds like to a creature: a word like any other, which
	// it can learn the meaning of.
	constexpr const char* BeaconWord = "beacon";
}

// Everything that objects of one type share. Each object sets its own effects
// (scope doc, Step 3): these are the dials. A type uses only the parts that
// fit it and leaves the rest at zero.
struct FObjectType
{
	EObjectKind Kind = EObjectKind::Something;
	double Radius = 0.2;             // How big it is.
	bool bLoose = false;             // Can be picked up and carried.

	// Food and fruit.
	int Bites = 0;                   // Bites in a fresh one. 0 if it cannot be eaten.
	double FoodPerBite = 0.0;        // Stored food each bite gives.
	double RotSeconds = 0.0;         // It rots away after this long. 0 for never.

	// Toys. Pushing or pulling one lowers boredom by the creature's own
	// PlayBoredomRelief times this.
	double PlayValue = 0.0;

	// Hazards. While a creature touches it:
	double TouchPainPerSecond = 0.0;
	double TouchHealthPerSecond = 0.0;   // Health lost.
	double DangerRange = 0.0;            // A creature this close starts to fear it.

	// Plants. A plant bears fruit of BearsType at intervals while it has light
	// and warmth, up to MaxFruit at a time, dropped within DropRadius.
	int BearsType = SimWorld::NoType;
	double BearSeconds = 0.0;        // Time for one fruit in full light and warmth.
	int MaxFruit = 0;
	double DropRadius = 1.0;

	// Machines. Pushing it gives one object of DispensesType. Then it needs RefillSeconds.
	int DispensesType = SimWorld::NoType;
	double RefillSeconds = 0.0;
	int GivesAtMost = 0;             // How many it gives in all. 0 for no limit.

	// A stiff lever: it gives only at the last of this many pushes, each
	// within PushesWithinSeconds of the one before. The pushes before the
	// last do nothing, which disappoints like any act that fails, so
	// working it takes a creature that means to.
	int PushesNeeded = 1;
	double PushesWithinSeconds = 20.0;

	// It works only while the caretaker's hand is at it. The hand cannot work
	// it and a creature alone cannot either: it takes the two together.
	// Without this, creatures left to themselves opened a case sooner or
	// later, however stiff its lever, because one that falls into the habit
	// of pushing a thing keeps at it.
	bool bNeedsHand = false;

	// A gate. Pushed, it opens the join between two areas it stands in, and
	// it stays open. It keeps the three rules above: how many pushes, how
	// close together, and whether the hand must be at it.
	bool bGate = false;

	// A caretaker's tool. The hand can pick it up, and keeps it. A creature
	// cannot move it, so it waits where the Sennow left it.
	ETool Tool = ETool::None;
};

struct FWorldObject
{
	int Id = SimWorld::NoObject;     // Never reused in one world.
	int Type = SimWorld::NoType;
	int Area = SimWorld::NoArea;
	FVec2 Position;
	int BitesLeft = 0;
	double AgeSeconds = 0.0;
	double TimerSeconds = 0.0;       // A plant's growth toward its next fruit, or a machine's wait until it is full again.
	int LiveFruit = 0;               // A plant's fruit that have not been eaten or rotted yet.
	int TimesGiven = 0;              // What a machine has given so far.
	int GateLink = -1;               // The join a gate stands in.
	int PushesSoFar = 0;             // Pushes in a row on a stiff lever.
	std::int64_t LastPushStep = -1;
	int ParentId = SimWorld::NoObject;   // The plant a fruit came from.
	int CarriedById = SimWorld::NoCreature;
	std::int64_t MovedAtStep = -1;   // The last step it moved, for attention.
	bool bInHand = false;            // The caretaker's hand is holding it.
	bool bRemoved = false;
};

// An egg waiting to hatch (scope doc, Step 8). The egg itself is a loose
// object of kind Egg, so the hand can move it somewhere safe. This is what is
// inside it.
struct FWorldEgg
{
	int ObjectId = SimWorld::NoObject;
	FGenome Genome;
	ESex Sex = ESex::Female;
	int MotherId = SimWorld::NoCreature;
	int FatherId = SimWorld::NoCreature;
	double SecondsLeft = 0.0;        // Until it hatches. At 0 it hatches as soon as there is room.
};

// How a life ended.
enum class ECauseOfDeath : std::uint8_t
{
	None,      // Still alive.
	Starved,   // Its energy ran out and its health followed.
	Hurt,      // A hazard wore its health away.
	OldAge,
	Snaggle    // A Snaggle's charge took the last of its health.
};

// The record of one creature that has lived in this world: its name, parents,
// age and how it died (scope doc, Step 8). Records are kept for ever.
struct FLifeRecord
{
	int Id = SimWorld::NoCreature;
	int MotherId = SimWorld::NoCreature;     // NoCreature for a creature that was put into the world.
	int FatherId = SimWorld::NoCreature;
	ESex Sex = ESex::Female;
	double HatchedAtSeconds = 0.0;           // World time when it hatched or was put in.
	int Children = 0;                        // Its young that have hatched.
	bool bDead = false;
	double DiedAtSeconds = 0.0;
	double AgeHours = 0.0;                   // Its age when it died, in hours of play.
	ECauseOfDeath Cause = ECauseOfDeath::None;
	std::array<char, 24> Name{};             // Given by the player. Empty until then.
};

// Something said aloud: by a creature, or typed by the caretaker. The game
// shows the words above the speaker for a moment (scope doc, Step 7).
struct FUtterance
{
	int SpeakerId = SimWorld::NoCreature;    // NoCreature for the hand.
	int Area = SimWorld::NoArea;
	FVec2 Position;
	std::array<FWordText, SimWords::MaxWordsSaidAtOnce> Words{};
	int WordCount = 0;
	bool bBabble = false;                    // A creature with a need and no word for it.
	bool bSaidBack = false;                  // A creature saying a word back, the first time it ties firmly.
	bool bCall = false;                      // A weak creature calling out its hunger or its pain.
	bool bBeacon = false;                    // The caretaker's beacon, not typed words.
	bool bCaretakerHeard = false;            // Said within the caretaker's hearing.
	std::int64_t Step = 0;
	int Heard = 0;                           // How many creatures heard it.
};

// What a creature senses of one kind of object right now.
struct FSensedKind
{
	double Nearness = 0.0;           // 0 not sensed, up to 1 right beside it.
	int ObjectId = SimWorld::NoObject;       // The nearest object of this kind it senses, if it is an object.
	int CreatureId = SimWorld::NoCreature;   // Or the nearest other creature.
	bool bSmellOnly = false;         // It smells it but cannot see or touch one.
	bool bTouching = false;          // Within reach.
	bool bHand = false;              // It is the caretaker's hand.
	FVec2 Position;                  // Where that nearest one is.
};

// The caretaker's hand (scope doc, Step 10). The player is a hand with no
// body. It rewards by scratching, punishes by slapping, carries loose things,
// points and calls. It cannot push, block, steer or pick up a creature, and
// it cannot work a switch or a machine. It does one thing at a time.
struct FWorldHand
{
	bool bPresent = false;           // False while the hand is not in the world at all.
	int Area = SimWorld::NoArea;
	FVec2 Position;
	int CarryingId = SimWorld::NoObject;
	int PointingAtObjectId = SimWorld::NoObject;
	int PointingAtCreatureId = SimWorld::NoCreature;
	std::int64_t MovedAtStep = -1;
	std::uint32_t Kit = 0;           // The tools found so far: one bit for each ETool.
	int LastPutDownId = SimWorld::NoObject;   // What it laid down last. Food may be a gift.
};

struct FWorldCreature
{
	int Id = SimWorld::NoCreature;   // Never reused in one world.
	FCreature Creature;
	int Area = SimWorld::NoArea;
	FVec2 Position;
	double Facing = 0.0;             // The way it looks, as an angle.
	int CarryingId = SimWorld::NoObject;
	bool bWalkedLastStep = false;
	double DeadSeconds = 0.0;        // How long it has been dead. The body stays a short while.

	// What it senses now, for each kind of object.
	std::array<FSensedKind, SimTypes::ObjectKindCount> Sensed{};

	// Counted by the world, for tests and the inspection tools.
	int BitesEaten = 0;
	double MetresWalked = 0.0;
	int EggsLaid = 0;

	// The hand.
	int TimesScratched = 0;
	int TimesSlapped = 0;
	std::int64_t HandTouchedAtStep = -1000000000;   // The last scratch or slap that counted.
	bool bLastTouchWasSlap = false;
	int SpeakWaitSteps = 0;                         // Steps until it can speak again.

	// Trouble: long without energy, or low in health.
	int SecondsWithoutEnergy = 0;
	bool bInTrouble = false;

	// Weakness (scope doc, Step 8). The game shows a creature that is
	// catching its breath as stopped and panting.
	int WalkedStepsSinceBreath = 0;                 // Steps it has walked since it last stopped for breath.
	int BreathStepsLeft = 0;                        // Above zero while it stands and catches its breath.
	int StepsSinceCall = 0;                         // Steps it has been weak since it last called out.
	int TimesCalled = 0;
	int TimesSpoken = 0;
	std::int64_t CalledUntilStep = -1;              // It was called by name and knows where the hand is until then.
	std::int64_t BeaconUntilStep = -1;              // It heard the beacon, knows what it is, and knows where the hand is until then.
	int PointedKind = -1;                           // The kind of thing the hand is showing it now, or -1.

	// Breeding. A ready male and a ready female who each come to the other
	// and stay close for a moment have mated.
	int MatePartnerId = SimWorld::NoCreature;    // Kept on the female: who she is close to now.
	int MateSteps = 0;                           // And for how long.
	int EggFatherId = SimWorld::NoCreature;      // The father of the egg she carries.

	// Working state.
	FVec2 FleeFrom;                  // The place it is running from.
	int FleeKind = -1;               // The kind of thing that was there.
	std::int64_t FleeUntilStep = -1; // It keeps running from that place until then, even with its back to it.

	double Danger = 0.0;             // 0 when no hazard is close, up to 1 when it touches one.
	double TouchPainPerSecond = 0.0; // From the hazards it touches now.
	double TouchHealthPerSecond = 0.0;
	bool bHasCompany = false;        // Another living creature is close.
	int ActWaitSteps = 0;            // Steps until it can bite, push or hit again.
	bool bHasWanderGoal = false;
	int WanderArea = SimWorld::NoArea;
	FVec2 WanderGoal;
	std::array<std::int64_t, SimTypes::ObjectKindCount> LastSensedStep{};
	std::array<std::int64_t, SimTypes::ObjectKindCount> NewUntilStep{};
	std::array<std::int64_t, SimTypes::ObjectKindCount> HurtUntilStep{};

	// A game of tag. One runs, the other chases, and when it is caught they change over.
	std::int64_t PlayUntilStep = -1;
	std::int64_t PlayWaitUntilStep = -1;         // It stands and hops until then: at the start, and once it was caught.
	std::int64_t PlayAgainStep = -1;             // Not before then.
	int PlaysWithId = SimWorld::NoCreature;
	int TimesPlayed = 0;
	int TimesCaught = 0;
	bool bChases = false;

	double NearestCame = 1000.0;      // How near it came to the loose thing it is about to eat or pick up.
	std::int64_t UpAtStep = -1;      // After a sleep it gets up and stretches until then, and does not walk.
	std::int64_t BedUntilStep = -1;  // It has set its mind on a bed: until then the wish to walk about does not call it away.

	int PartnerId = SimWorld::NoCreature;  // The one it stays with for life. It may be dead: ask FWorld::GetPartner.
	int LonelySteps = 0;                   // A male: how long it has been ready to mate and found nobody.
	std::int64_t NoUrgeUntilStep = -1;     // It has given up looking, until then.

	FWorldCreature(int InId, const FCreature& InCreature);
};

enum class ESnaggleDoing : std::uint8_t
{
	Resting,    // Stands and looks about.
	Roaming,    // On its way to somewhere.
	Seeking,    // Hungry, and on its way to food or to where it remembers some.
	Eating,
	Warning,    // Faces somebody who came too close: bristles and stamps.
	Leaving,    // Walks away from what frightened or annoyed it.
	Sleeping,   // In its den.
	Charging,   // Runs at one that would not take its warnings.
	Raiding,    // Runs in to snatch food from under the noses of wembits.
	CarryingOff, // Has it in its mouth, and makes for its den.
	SeekingEgg,  // Walks up to an egg that nobody guards.
	CarryingEgg, // Takes it to its den, and lays it down there whole.
	Playing      // Bats a ball about and runs after it.
};

// A Snaggle: a big, shaggy, grumpy animal that shares the valley with the
// wembits and is not one of them. It has a small mind of its own: hunger,
// tiredness and fear, a memory of where it saw food, and a trust in the
// caretaker that grows slowly. It keeps out of lamplight, so it does not
// come into a cottage. To a wembit it is a Critter.
//
// To one that comes too close it turns, bristles and stamps, and then it walks
// off. Each warning that is not taken makes it crosser. When it has had
// enough, it charges the grown wembit that stayed, and that can injure or
// even kill. It never charges without warning first, and never charges the
// young or the caretaker's hand.
//
// A hungry one also raids: it runs in among wembits, takes one piece of food
// and carries it off to eat in peace. Two or more wembits that scold it, a crowd
// or a slap make it drop the food.
// One that is the caretaker's friend does not raid.
struct FSnaggle
{
	int Id = 0;                      // Its place in the list. It does not change.
	int Area = SimWorld::NoArea;
	FVec2 Position;
	double Facing = 0.0;
	ESnaggleDoing Doing = ESnaggleDoing::Resting;
	bool bWalkedLastStep = false;

	// 0 to 1 each.
	double Hunger = 0.3;
	double Tiredness = 0.2;
	double Fear = 0.0;
	double Trust = 0.0;              // In the caretaker's hand.

	int DenArea = SimWorld::NoArea;
	FVec2 Den;
	std::vector<double> FoodSeen;    // For each area, how much food it expects there. 0 none, 1 plenty, 0.5 it does not know.

	std::int64_t HandTouchedAtStep = -1000000000;
	bool bLastTouchWasSlap = false;

	// Counted for tests and the inspection tools.
	int BitesEaten = 0;
	int TimesWarned = 0;
	double MetresWalked = 0.0;

	// Working state.
	int GoalArea = SimWorld::NoArea;
	FVec2 Goal;
	bool bToDen = false;
	int FoodId = SimWorld::NoObject;
	FVec2 AwayFrom;                  // The place it is leaving.
	std::int64_t UntilStep = 0;      // It goes on with what it is doing until then.
	std::int64_t CalmUntilStep = 0;  // It does not warn again before then.
	std::int64_t PlanUntilStep = 0;  // Leaving: it keeps to its way out until then.
	std::int64_t NextBiteStep = 0;
	double Temper = 0.0;             // 0 to 1. How cross the warnings that nobody took have made it.
	int TargetId = SimWorld::NoCreature;     // The one it warns or charges.
	int TimesCharged = 0;
	int TimesStruck = 0;
	int TimesTookEgg = 0;
	std::int64_t NextEggStep = 0;    // It leaves eggs alone until then.
	std::int64_t GetsUpUntilStep = 0;    // It has just woken, and stays where it is until then.
	FSimRandom Random;               // Its own chance, so that it does not change the luck of anybody else.

	bool HasInMouth(int ObjectId) const { return FoodId == ObjectId && (Doing == ESnaggleDoing::CarryingOff || Doing == ESnaggleDoing::CarryingEgg); }
};

// Something that happened, with its time (scope doc, Step 11: event log).
// The ones marked as notices are the big moments a caretaker who is not
// watching should be told of: an egg laid, a hatching, a creature in
// trouble, a death (Step 10).
enum class EWorldEvent : std::uint8_t
{
	Hatched,       // Creature: the hatchling. Other: its mother. Notice.
	EggLaid,       // Creature: the mother. Object: the egg. Notice.
	Mated,         // Creature: the female. Other: the male.
	Died,          // Creature. Value: the ECauseOfDeath. Notice.
	InTrouble,     // Creature: long without energy, or its health is low. Value: its health. Notice.
	Recovered,     // Creature: out of trouble again.
	Scratched,     // Creature.
	Slapped,       // Creature.
	HandSpoke,     // Word: the first word typed. Value: how many creatures heard.
	Spoke,         // Creature. Word: the first word it said. Value: 1 for a babble.
	WordLearned,   // Creature: a word tied firmly for the first time. Word: the word.
	ToolFound,     // The caretaker picked up a tool. Value: the ETool.
	BeaconSounded, // Value: how many creatures heard.
	GateOpened,    // Creature: the one that opened it. Object: the gate. Value: the join.
	SnaggleStruck, // Creature: the one it ran into. Value: its health after. Notice.
	SnaggleStole,  // Creature: the nearest wembit. Object: the food.
	SnaggleTookEgg // Creature: the mother, if it has one. Object: the egg. Notice.
};

struct FWorldEvent
{
	std::int64_t Serial = 0;         // Counts up for ever, so the game can ask for what is new.
	std::int64_t Step = 0;
	EWorldEvent Type = EWorldEvent::Hatched;
	bool bNotice = false;
	int CreatureId = SimWorld::NoCreature;
	int OtherId = SimWorld::NoCreature;
	int ObjectId = SimWorld::NoObject;
	int Area = SimWorld::NoArea;
	FVec2 Position;                  // Where it happened, so that picking a notice can jump there.
	double Value = 0.0;
	FWordText Word{};
};

// The world at the end of one hour of play, for the world graphs (Step 11).
struct FWorldHourSample
{
	int Hour = 0;                    // Hours of play since the world began.
	int Living = 0;
	int Babies = 0;
	int Children = 0;
	int Adults = 0;
	int Old = 0;
	int Eggs = 0;
	int Food = 0;                    // Fruit and food lying about.
	int Hatched = 0;                 // During the hour.
	int Starved = 0;
	int Hurt = 0;
	int DiedOld = 0;
	double MeanEnergy = 0.0;         // Of the living.
	double MeanHealth = 0.0;
};

// What came of reading a saved world.
enum class ELoadResult : std::uint8_t
{
	Ok,
	NotASave,       // These bytes are not a saved world.
	WrongVersion,   // Saved in a format this build does not read.
	WrongBuild,     // Saved by a later build, with things in it that this one does not know.
	Damaged         // Cut short, or changed since it was saved.
};

// The world's own numbers.
struct FWorldRules
{
	// Day and night. A day lasts about an hour of play, and a world starts at dawn.
	double DayLengthSeconds = 3600.0;

	// Smell. Each second every source adds to its area, each area passes some
	// on to the areas it joins, and all of it fades.
	double SmellPerSourcePerSecond = 0.05;
	double SmellSpreadPerSecond = 0.1;
	double SmellFadePerSecond = 0.1;
	double SmellNearness = 0.3;      // Nearness of a thing that is only smelled = this x the smell.

	// How long one act takes before the creature can act again.
	double PlayNeedsBoredom = 0.02;  // With less boredom than this, playing with a toy is no fun.
	double IdlePlayShare = 0.2;      // Such play is this share of the disappointment of an act that fails.
	double BiteSeconds = 2.0;
	double PushSeconds = 1.5;
	double HitSeconds = 1.5;

	// Attention.
	double MovingPull = 0.15;        // Extra pull of a kind that is moving.
	double NewPull = 0.3;            // Extra pull of a kind that has just come into its senses.
	double NewAfterSeconds = 30.0;   // A kind is new again after this long unsensed.
	double NewLastsSeconds = 3.0;
	double HurtPull = 1.0;           // Whatever just hurt it takes its attention at once.
	double HurtLastsSeconds = 2.0;
	double DangerPull = 1.0;         // Extra pull of a hazard it is right beside, falling to nothing at the edge of its danger range.

	// Other creatures.
	double CompanyRange = 3.0;       // Another creature this close is company.

	// Wandering.
	double WanderLeaveChance = 0.3;  // Chance that the next wander goal is in a neighbouring area.
	double TurnPerSecond = 1.5;      // How fast it turns to look round for something it only smells.

	double FleeSeconds = 8.0;        // A creature running from a thing keeps going this long after it last saw it.

	// A body stays this long after death, then fades.
	double BodyStaysSeconds = 300.0;

	// Breeding.
	double MateSeconds = 3.0;        // How long a ready pair must stay close.

	// The hand.
	double HandReach = 1.5;          // How close the hand must be to touch, pick up or point at a thing.
	double HandTouchGapSeconds = 2.0;   // A second scratch or slap sooner than this adds nothing.
	double PointPull = 0.5;          // Extra pull of the kind of thing the hand points at, for creatures that see the hand.
	double CallPull = 1.0;           // Extra pull of the hand for a creature called by name.
	double CallLastsSeconds = 4.0;

	// Notices and logs.
	double TroubleAfterSecondsWithoutEnergy = 300.0;   // A creature this long without energy is in trouble.
	double TroubleBelowHealth = 0.5;                   // So is one whose health is this low.
	int EventsKept = 2000;                             // The event log keeps this many of the newest events.
	int HoursKept = 2000;                              // And this many hours of world graphs.

	// Words.
	double HandVoiceRange = 8.0;     // Typed words reach only the creatures this near the hand.
	double HandHearsRange = 12.0;    // The caretaker hears what a creature says this near the hand.
	double BeaconRange = 40.0;       // The beacon reaches creatures this near the hand, through walls.
	double BeaconLastsSeconds = 15.0;   // A creature that knows the sound well knows where the hand is this long after it.
	double PraiseWindowSeconds = 2.0;   // A word heard this soon after a scratch or a slap is tied to it.
	double SpeakSeconds = 3.0;       // The least time between two things one creature says.
	double UtteranceStaysSeconds = 5.0;   // How long the world remembers what was said, for the game to show it.

	// The most living creatures the world holds, or 0 for no limit. This is
	// the player's own setting. At the limit, eggs wait to hatch until there is room.
	int MaxCreatures = 0;

	// A hatchling's sex is chance, and the chance leans toward whichever sex
	// is rarer among those that can still have young. In a small valley pure
	// chance now and then leaves only one sex, and the valley dies out. At
	// 0.4, when no male is left nine hatchlings in ten are male, and when the
	// two are even it is even. 0 is pure chance.
	double RarerSexLean = 0.4;
};

struct FSaveFields;

class SIMCORE_API FWorld
{
public:
	explicit FWorld(std::uint64_t InSeed = 0, const FWorldRules& InRules = FWorldRules());

	// Building the world. Each returns the new thing's index or id, or -1 if it could not be added.
	int AddArea(const FAreaSetup& Setup);
	int LinkAreas(int AreaA, int AreaB, FVec2 Point, double HalfWidth, bool bDoorway);

	// Shuts a join with a gate of this type. The gate has a face on each side,
	// so a creature on either side can work it. Returns the object that is
	// the face in the join's first area, or NoObject if the type is not a
	// gate or the join already has one.
	int AddGate(int Type, int Link);
	int AddObjectType(const FObjectType& Type);
	int AddObject(int Type, int Area, FVec2 Position);                      // Returns its id.
	int AddCreature(const FGenome& Genome, ESex Sex, int Area, FVec2 Position);   // A hatchling. Returns its id.
	int AddCreature(const FCreature& Creature, int Area, FVec2 Position);   // Any creature. Returns its id.

	// An egg. Returns the id of the egg object. SecondsToHatch below 0 uses
	// the hatching time in the child's own genes.
	int AddEgg(const FGenome& Genome, ESex Sex, int Area, FVec2 Position, double SecondsToHatch = -1.0,
		int MotherId = SimWorld::NoCreature, int FatherId = SimWorld::NoCreature);

	// Runs one simulation step for everything in the world.
	void Step();

	// Reading the world.
	std::uint64_t GetSeed() const;
	std::int64_t GetStepCount() const;
	double GetSeconds() const;
	double GetDaylight() const;      // 0 at night, 1 in full day.
	const FWorldRules& GetRules() const;

	int GetAreaCount() const;
	const FArea& GetArea(int Area) const;

	// How high the floor of this area is here, in metres. A place outside it
	// counts as the nearest place inside. 0 if there is no such area.
	double GetFloorHeight(int Area, FVec2 Position) const;
	int GetLinkCount() const;
	const FAreaLink& GetLink(int Link) const;
	bool IsSealed(int Area) const;   // The hand cannot go in yet.
	int GetObjectTypeCount() const;
	const FObjectType& GetObjectType(int Type) const;

	// Objects and creatures are listed in the order they were added. A place in
	// the list can change when something is removed, so keep ids, not places.
	int GetObjectCount() const;
	const FWorldObject& GetObjectAt(int Index) const;
	const FWorldObject* FindObject(int Id) const;
	int CountObjectsOfKind(EObjectKind Kind) const;

	int GetCreatureCount() const;                 // Living, and dead ones whose body is still there.
	int GetLivingCreatureCount() const;
	const FWorldCreature& GetCreatureAt(int Index) const;
	FWorldCreature* FindCreature(int Id);
	const FWorldCreature* FindCreature(int Id) const;

	// The nearest body of one that died within so many seconds, if this creature is
	// close to it with no wall between. Its parents, young, brothers and sisters count for longer.
	const FWorldCreature* FindDeathNear(const FWorldCreature& Body, double Seconds, double KinSeconds) const;
	bool AreKin(int IdA, int IdB) const;

	// The one it likes to be near when it has nothing better to do: for a baby its
	// mother, or else its father, and for a parent its nearest egg.
	struct FDearOne
	{
		int Area = SimWorld::NoArea;
		FVec2 Position;
		int CreatureId = SimWorld::NoCreature;   // NoCreature for an egg.
	};
	bool FindDearOne(const FWorldCreature& Body, FDearOne& Out) const;

	// The living one that it has mated with and stays with, or null.
	const FWorldCreature* GetPartner(const FWorldCreature& Body) const;

	// The partner that it has its arms round now, or NoCreature.
	int GetEmbracedId(const FWorldCreature& Body) const;
	bool FindWhomToFollow(const FWorldCreature& Body, FDearOne& Out) const;   // The same, or for a baby without parents the next older one like it.
	const FWorldCreature* FindCompany(const FWorldCreature& Body) const;      // For a child, the old one it visits now. For an old one, the child that comes.
	bool FindSleepPlace(const FWorldCreature& Body, FDearOne& Out, double& OutFacing) const;     // Where a tired one goes to sleep: a bed with room, or at night beside another sleeper. False if it may as well sleep where it is.
	int FindGameToWatch(const FWorldCreature& Body) const;                    // The Snaggle that plays with a ball where it can see it, not too close, or -1.
	bool FindKnownFood(const FWorldCreature& Body, FDearOne& Out) const;      // Where an old one that is hungry knows food lies. No creature and no egg is in it.
	bool FindFriend(const FWorldCreature& Body, FDearOne& Out) const;         // The nearest other young one that is awake and can be reached.

	// A frightened or hurt baby and the parent that comforts it: the other one of the
	// two while they hold each other, or NoCreature.
	int GetHeldId(const FWorldCreature& Body) const;

	// The Snaggle that this one scolds for making off with food, or -1.
	int GetScoldedId(const FWorldCreature& Body) const;

	// The caretaker's hand. Each of these returns false, and does nothing, if
	// the hand cannot do it: it is not in the world, too far away, already
	// busy, or the thing is not one the hand may touch.
	bool MoveHand(int Area, FVec2 Position);     // Puts the hand in the world, or moves it. What it carries goes with it. Not into a sealed hall.
	void HideHand();                             // Takes the hand out of the world. It puts down what it carries.
	const FWorldHand& GetHand() const;
	bool Scratch(int CreatureId);                // Reward. Also lowers boredom a little.
	bool Slap(int CreatureId);                   // Punishment, with a little pain. Fear follows the pain.
	bool PickUp(int ObjectId);                   // Loose things and tools only, and nothing a creature is holding.
	bool PutDown();
	bool PointAtObject(int ObjectId);            // Until the hand moves away or StopPointing().
	bool PointAtCreature(int CreatureId);
	void StopPointing();
	bool Call(int CreatureId);                   // A creature that hears its name knows where the hand is for a moment.

	// The caretaker types a word or two. Only the creatures near the hand
	// hear. A word that is a creature's name calls that creature, as far as
	// it has learned its name. Returns how many creatures heard, or -1 if
	// the hand is not in the world or nothing typed was a word.
	int Say(const char* Text);

	// The caretaker's kit. A tool is found by picking it up with PickUp:
	// the tool leaves the world and stays in the kit. GiveTool puts one in
	// the kit directly, for tests and for a developer mode.
	bool HasTool(ETool Tool) const;
	void GiveTool(ETool Tool);
	int CountTools() const;

	// Sounds the beacon, if the caretaker has found it. Every waking
	// creature within BeaconRange hears it, wherever it is looking. To a
	// creature it is a word like any other, learned by hearing it while it
	// looks at the hand. One that has learned it knows for a while where the
	// hand is, and turns to it. Returns how many heard, or -1 if there is no
	// beacon or no hand.
	int SoundBeacon();

	// What has been said in the last few seconds, oldest first.
	int GetUtteranceCount() const;
	const FUtterance& GetUtteranceAt(int Index) const;

	// Snaggles. The switch is the player's own setting and is saved with the
	// world. While it is off they are not in the world: they do nothing, and
	// nobody senses them. Scratch and slap work as they do on a creature.
	int AddSnaggle(int Area, FVec2 Den);         // Returns its id, or -1.
	int GetSnaggleCount() const;                 // 0 while they are off.
	const FSnaggle& GetSnaggleAt(int Id) const;
	void SetSnagglesOn(bool bOn);
	bool AreSnagglesOn() const { return bSnagglesOn; }
	void SetSnagglesHarmless(bool bHarmless);    // They warn, but never charge.
	bool AreSnagglesHarmless() const { return bSnagglesHarmless; }
	bool HasSnaggles() const { return !Snaggles.empty(); }   // On or off.
	bool ScratchSnaggle(int Id);
	bool SlapSnaggle(int Id);

	int GetEggCount() const;
	const FWorldEgg& GetEggAt(int Index) const;
	double ChanceOfADaughter() const;                 // For a child conceived now. See FWorldRules::RarerSexLean.

	// Every creature that has lived here, in the order they arrived.
	int GetRecordCount() const;
	const FLifeRecord& GetRecordAt(int Index) const;
	const FLifeRecord* FindRecord(int CreatureId) const;
	// The player's own limit on living creatures, or 0 for none. It harms
	// nobody: at the limit, eggs wait to hatch until there is room.
	void SetMaxCreatures(int Max);

	bool SetName(int CreatureId, const char* Name);   // Cut to fit if it is too long.

	// The event log: what has happened, oldest first. Each event has a serial
	// number that only rises. To follow along, remember the last serial seen
	// and ask for the events after it.
	int GetEventCount() const;
	const FWorldEvent& GetEventAt(int Index) const;
	std::int64_t GetLastEventSerial() const;
	int FirstEventAfter(std::int64_t Serial) const;   // The place of the first event newer than Serial. GetEventCount() if none is.

	// The world graphs: one sample for each hour of play.
	int GetHourSampleCount() const;
	const FWorldHourSample& GetHourSampleAt(int Index) const;

	// Saving (scope doc, Step 1: one save per world, and no going back).
	// Save writes everything the world is into Out. A world read back with
	// Load carries on exactly as the saved one would have: every creature,
	// what it has learned, every egg, every record, the same chance to come.
	// Load changes nothing unless it returns Ok. Writing the bytes to a file,
	// and keeping only one save per world, is the shelf's part: see SimShelf.h.
	void Save(std::vector<std::uint8_t>& Out) const;
	ELoadResult Load(const std::uint8_t* Data, std::size_t Size);

	// Can a creature standing at From, in FromArea, looking along Facing, see the point To in ToArea?
	bool CanSee(int FromArea, FVec2 From, double Facing, int ToArea, FVec2 To, double Range, double HalfAngle) const;

private:
	friend struct FSaveFields;             // Lists every field for the save file.

	void UpdateLight();
	void UpdateSmells();
	void UpdateObjectsOneSecond();
	void UpdateSenses(FWorldCreature& Body);
	void StepCreature(FWorldCreature& Body);
	void CarryOutAction(FWorldCreature& Body);
	bool WalkToward(FWorldCreature& Body, int GoalArea, FVec2 Goal, double StopWithin);
	bool WalkStraight(FWorldCreature& Body, FVec2 Goal, double StopWithin);
	void WalkAwayFrom(FWorldCreature& Body, FVec2 Danger);
	void KeepApart();                        // Nobody stands inside another,
	bool IsWedged(const FWorldCreature& Body, const FVec2& Thing) const; // Between it and another, on its way to where it wanders.
	void KeepOutOfThings(FWorldCreature& Body);   // nor inside a plant, a toy or a machine.
	int ComforterOf(const FWorldCreature& Baby) const;       // The parent that an upset baby can go to, or NoCreature.
	const FWorldCreature* UpsetBabyOf(const FWorldCreature& Parent) const;
	bool Comfort(FWorldCreature& Body);      // True while it seeks or gives comfort, and then it does nothing else.
	bool Scold(FWorldCreature& Body);        // True while it scolds, and then it does nothing else.
	bool WaitsForBaby(FWorldCreature& Body) const;
	bool MayPlay(const FWorldCreature& Body) const;
	void BeginPlay(FWorldCreature& Body);    // Looks for one to play with, once a second.
	void EndPlay(FWorldCreature& Body);
	bool Play(FWorldCreature& Body);         // True while it plays, and then it does nothing else.
	void FollowParent(FWorldCreature& Body);   // A baby that has nothing in hand trots after its mother.
	bool Wander(FWorldCreature& Body);   // True when it has just reached the place it set out for.
	void FollowSmell(FWorldCreature& Body, ESmell Smell);
	void ActOnObject(FWorldCreature& Body, EAction Action, FWorldObject& Object);
	void ActOnCreature(FWorldCreature& Body, EAction Action, FWorldCreature& Other);
	void Hurt(FWorldCreature& Body, EObjectKind ByKind);
	void NothingHappened(FWorldCreature& Body);
	void RemoveObject(FWorldObject& Object);
	void SweepRemoved();
	void RebuildRoutes();
	void SpawnLater(int Type, int Area, FVec2 Position, int ParentId);
	void LetGo(FWorldCreature& Body);
	void UpdateHand();
	void CreatureSpeaks(FWorldCreature& Body, bool bCall = false);
	void UpdateWeakness(FWorldCreature& Body);
	bool CanWalk(FWorldCreature& Body);
	void OpenGate(FWorldCreature& Body, const FWorldObject& Gate);
	void CreatureHears(FWorldCreature& Listener, const FWordText& Word, bool bFromHand, bool bBeacon = false);
	void ForgetOldUtterances();
	bool HandCanTouch(int Area, FVec2 Position) const;
	void StepSnaggle(FSnaggle& S);
	void SnaggleThinks(FSnaggle& S);             // Once a second.
	void SnaggleStrikes(FSnaggle& S, FWorldCreature& Body);
	void SnaggleDo(FSnaggle& S, ESnaggleDoing Doing, double Seconds);
	bool SnaggleWalk(FSnaggle& S, double Speed, double StopWithin);   // True when it is there, or there is no way.
	bool SnaggleMayEnter(int Area) const;
	bool IsEggFree(const FSnaggle& S, const FWorldObject& Shell) const; // It may take it: nobody guards it.
	int FindFreeEgg(const FSnaggle& S) const;
	int FindBall(const FSnaggle& S) const;       // One to play with, that no wembit is at.
	void SnaggleBats(FSnaggle& S, FWorldObject& Ball);
	FVec2 EggPlace(const FSnaggle& S) const;                            // Beside its den.
	void SnaggleTakesEgg(FSnaggle& S, const FWorldObject& Shell);
	bool SnaggleRaids(const FSnaggle& S, int FoodId) const;   // Is this food it would have to snatch?
	void SnaggleTakes(FSnaggle& S, const FWorldObject& Food);
	void SnaggleKeepsOut(FSnaggle& S);           // It goes round plants and other things.
	void SnaggleShoves(FSnaggle& S);             // Those in its way go to the side. It goes round one that lies there.
	const FSnaggle* NearestSnaggle(FVec2 Position) const;
	void UpdateBreeding();
	void UpdateTroubleOneSecond();
	void SampleHour();
	void Note(EWorldEvent Type, bool bNotice, int CreatureId, int OtherId, int ObjectId, int Area, FVec2 Position, double Value,
		const FWordText* Word = nullptr);
	void UpdateEggsOneSecond();
	void NoteDeaths();
	bool WantsToMate(const FWorldCreature& Body) const;
	bool IsFreeFor(const FWorldCreature& Body, const FWorldCreature& Other) const;
	void GiveUpLooking(FWorldCreature& Body);
	const FWorldCreature* WhomToEmbrace(const FWorldCreature& Body) const;
	bool Embrace(FWorldCreature& Body);
	int EggType();
	FLifeRecord* FindRecordMutable(int CreatureId);
	FVec2 CrossingPoint(int Link, FVec2 From, FVec2 To) const;
	bool PassesThrough(int Link, FVec2 From, FVec2 To) const;

	int FindLink(int FromArea, int ToArea) const;         // A link that joins the two, or -1.
	bool CanReach(int FromArea, FVec2 From, int ToArea, FVec2 To) const;   // No wall between two points close together.
	int NextLinkToward(int FromArea, int ToArea) const;   // The first link on the shortest way, or -1.
	int OtherSide(int Link, int Area) const;
	FVec2 ClampToArea(int Area, FVec2 Position) const;
	// The same, but this far from every edge without an opening there: a wall, a railing, the end of the valley.
	// One that starts nearer than that comes no nearer, and is not moved out.
	FVec2 KeepOffWalls(int Area, FVec2 From, FVec2 To, double Metres) const;
	void ComeOffWalls(int Area, FVec2& Position, double Metres, double Speed) const; // Moves one out that is too near.
	FVec2 RandomPointIn(int Area);
	FWorldObject* FindObjectMutable(int Id);

	std::uint64_t Seed = 0;
	FWorldRules Rules;
	FSimRandom Random;               // The world's own chance. Each creature has its own.
	std::int64_t StepCount = 0;
	double Daylight = 0.0;
	int NextObjectId = 0;
	int NextCreatureId = 0;
	int StepsUntilSecond = 0;

	std::vector<FArea> Areas;
	std::vector<FAreaLink> Links;
	std::vector<FObjectType> Types;
	std::vector<FWorldObject> Objects;
	std::vector<FWorldObject> NewObjects;      // Made during a step, added at its end.
	std::vector<FWorldCreature> Creatures;
	FWorldHand Hand;
	std::vector<FUtterance> Utterances;
	std::vector<FUtterance> SaidBack;          // Made while creatures listen, added once they are done.
	std::vector<FWorldEvent> Events;
	std::int64_t NextEventSerial = 1;
	std::vector<FWorldHourSample> HourSamples;
	FWorldHourSample ThisHour;                 // Counts gathered since the last sample.
	int SecondsThisHour = 0;
	std::vector<FWorldEgg> Eggs;
	std::vector<FLifeRecord> Records;
	int EggTypeIndex = SimWorld::NoType;
	std::vector<FSnaggle> Snaggles;
	bool bSnagglesOn = true;
	bool bSnagglesHarmless = false;

	// For every pair of areas, the first link on the shortest way from one to the other. -1 if there is no way.
	std::vector<int> Routes;
	bool bRoutesStale = true;
	std::vector<double> SmellScratch;
};
