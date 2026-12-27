// The shared lists from the scope doc (Step 2: Shared lists, Step 3: Biochemistry).
//
// Objects, the brain and language all use these same lists. The scope doc fixes
// them once creatures exist, because the brain has one input for each entry.
// Never reorder or remove an entry: saved worlds store these numbers. Add new
// entries only in the spare places.

#pragma once

#include "SimApi.h"

#include <cstdint>

// What a creature can notice. It attends to a kind of object, not to one object.
enum class EObjectKind : std::uint8_t
{
	Self,       // The creature itself
	Hand,       // The player's hand
	Creature,   // Another creature of its own kind
	Egg,        // A creature egg
	Food,       // Food that is made or dispensed
	Fruit,      // Food that grows on plants
	Plant,      // Growing things that are not food yet
	Toy,        // Things to play with
	Machine,    // Things that do something when worked
	Switch,     // Buttons and levers
	Door,       // Doors and doorways
	Lift,       // Lifts and anything else that carries a creature
	Bed,        // Places to rest and sleep
	Hazard,     // Things that hurt
	Critter,    // Small animals
	Gadget,     // Add-on objects that fit nowhere else
	Something,  // Anything the creature cannot place

	// Spare places 17 to 23 are kept for later kinds (seed, medicine, tool, vehicle, another species).
	Count = 17,
	CountWithSpares = 24
};

// What a creature can do. One action at a time, aimed at the thing in focus.
enum class EAction : std::uint8_t
{
	Rest,    // Stays where it is
	Come,    // Walks toward the thing
	Run,     // Moves away from the thing
	Wander,  // Walks off to explore
	Push,    // Works the thing one way
	Pull,    // Works the thing the other way
	Eat,     // Eats it
	Get,     // Picks it up
	Drop,    // Puts down what it is carrying
	Hit,     // Strikes it
	Sleep,   // Lies down and sleeps
	Speak,   // Says what it needs

	// Spare places 12 to 15 are kept for later actions (swim, climb).
	Count = 12,
	CountWithSpares = 16
};

// What a creature feels and wants to bring down.
enum class EDrive : std::uint8_t
{
	Hunger,
	Tiredness,
	Pain,
	Boredom,
	Fear,
	UrgeToMate,

	// Spare places 6 to 11 are kept for later drives (loneliness, crowding, heat, cold, anger).
	Count = 6,
	CountWithSpares = 12
};

// The 12 chemicals of a creature's body: 4 keep it alive, 6 are its drives,
// and 2 are reward and punishment. Every level runs from 0 (empty) to 1 (full).
enum class EChemical : std::uint8_t
{
	StoredFood,  // Food eaten and not yet used
	Energy,      // What the body runs on
	Health,      // How far the creature is from dying
	Age,         // The body's clock. 1 is the end of a full life.

	Hunger,
	Tiredness,
	Pain,
	Boredom,
	Fear,
	UrgeToMate,

	Reward,      // Tells the brain that what it just did was good
	Punishment,  // Tells the brain that what it just did was bad

	Count = 12
};

namespace SimTypes
{
	constexpr int ObjectKindCount = static_cast<int>(EObjectKind::Count);
	constexpr int ActionCount = static_cast<int>(EAction::Count);
	constexpr int DriveCount = static_cast<int>(EDrive::Count);
	constexpr int ChemicalCount = static_cast<int>(EChemical::Count);

	// The chemical that carries a drive. The six drives sit together, in the same order.
	constexpr EChemical ChemicalOfDrive(EDrive Drive)
	{
		return static_cast<EChemical>(static_cast<int>(EChemical::Hunger) + static_cast<int>(Drive));
	}

	// Our own labels, for logs and the inspection tools. These are not the words
	// a creature learns: the player can teach any word for each of them.
	SIMCORE_API const char* NameOf(EObjectKind Kind);
	SIMCORE_API const char* NameOf(EAction Action);
	SIMCORE_API const char* NameOf(EDrive Drive);
	SIMCORE_API const char* NameOf(EChemical Chemical);
}
