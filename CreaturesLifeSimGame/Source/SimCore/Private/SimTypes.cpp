#include "SimTypes.h"

namespace
{
	const char* const ObjectKindNames[SimTypes::ObjectKindCount] =
	{
		"Self", "Hand", "Creature", "Egg", "Food", "Fruit", "Plant", "Toy", "Machine",
		"Switch", "Door", "Lift", "Bed", "Hazard", "Critter", "Gadget", "Something"
	};

	const char* const ActionNames[SimTypes::ActionCount] =
	{
		"Rest", "Come", "Run", "Wander", "Push", "Pull", "Eat", "Get", "Drop", "Hit", "Sleep", "Speak"
	};

	const char* const DriveNames[SimTypes::DriveCount] =
	{
		"Hunger", "Tiredness", "Pain", "Boredom", "Fear", "UrgeToMate"
	};

	const char* const ChemicalNames[SimTypes::ChemicalCount] =
	{
		"StoredFood", "Energy", "Health", "Age",
		"Hunger", "Tiredness", "Pain", "Boredom", "Fear", "UrgeToMate",
		"Reward", "Punishment"
	};

	const char* Lookup(const char* const* Names, int Count, int Index)
	{
		return (Index >= 0 && Index < Count) ? Names[Index] : "Invalid";
	}
}

const char* SimTypes::NameOf(EObjectKind Kind)
{
	return Lookup(ObjectKindNames, ObjectKindCount, static_cast<int>(Kind));
}

const char* SimTypes::NameOf(EAction Action)
{
	return Lookup(ActionNames, ActionCount, static_cast<int>(Action));
}

const char* SimTypes::NameOf(EDrive Drive)
{
	return Lookup(DriveNames, DriveCount, static_cast<int>(Drive));
}

const char* SimTypes::NameOf(EChemical Chemical)
{
	return Lookup(ChemicalNames, ChemicalCount, static_cast<int>(Chemical));
}
