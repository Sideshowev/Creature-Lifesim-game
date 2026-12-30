#include "SimDeveloperPages.h"
#include "SimClock.h"
#include "SimInspect.h"
#include "SimWorld.h"

namespace
{
	FString AreaName(int Area)
	{
		switch (Area)
		{
		case SimWorld::NoArea: return TEXT("nowhere");
		case 0: return TEXT("the Cradle");
		case 1: return TEXT("the Terraces");
		case 2: return TEXT("the Works");
		case 3: return TEXT("the Tangle");
		default: break;
		}
		return FString::Printf(TEXT("hall %d"), Area - 3);
	}

	int Percent(double Share)
	{
		return FMath::RoundToInt(Share * 100.0);
	}

	FString WhoIs(const FWorld& World, int CreatureId)
	{
		const FLifeRecord* Record = World.FindRecord(CreatureId);
		if (Record != nullptr && Record->Name[0] != 0)
		{
			return FString(UTF8_TO_TCHAR(Record->Name.data()));
		}
		return FString::Printf(TEXT("Wembit %d"), CreatureId);
	}

	FString TimeOf(const FWorldEvent& Event)
	{
		const int Seconds = static_cast<int>(Event.Step / FSimClock::StepsPerSecond);
		return FString::Printf(TEXT("%d:%02d:%02d"), Seconds / 3600, Seconds / 60 % 60, Seconds % 60);
	}

	FString CauseOf(const FWorldEvent& Event)
	{
		switch (static_cast<ECauseOfDeath>(static_cast<int>(Event.Value)))
		{
		case ECauseOfDeath::Starved: return TEXT("starved");
		case ECauseOfDeath::Hurt: return TEXT("died of its wounds");
		case ECauseOfDeath::OldAge: return TEXT("died of old age");
		case ECauseOfDeath::Snaggle: return TEXT("was killed by a Snaggle");
		default: break;
		}
		return TEXT("died");
	}

	FString WhatHappened(const FWorld& World, const FWorldEvent& Event)
	{
		const FString Who = WhoIs(World, Event.CreatureId);
		const FString Word = UTF8_TO_TCHAR(Event.Word.data());
		const int Count = static_cast<int>(Event.Value);

		switch (Event.Type)
		{
		case EWorldEvent::Hatched: return Who + TEXT(" hatched");
		case EWorldEvent::EggLaid: return Who + TEXT(" laid an egg");
		case EWorldEvent::Mated: return Who + TEXT(" mated with ") + WhoIs(World, Event.OtherId);
		case EWorldEvent::Died: return Who + TEXT(" ") + CauseOf(Event);
		case EWorldEvent::InTrouble: return Who + FString::Printf(TEXT(" is in trouble, health %d%%"), Percent(Event.Value));
		case EWorldEvent::Recovered: return Who + TEXT(" is out of trouble");
		case EWorldEvent::Scratched: return Who + TEXT(" was scratched");
		case EWorldEvent::Slapped: return Who + TEXT(" was slapped");
		case EWorldEvent::HandSpoke: return FString::Printf(TEXT("You said %s, heard by %d"), *Word, Count);
		case EWorldEvent::Spoke: return Who + (Count == 1 ? TEXT(" babbled ") : TEXT(" said ")) + Word;
		case EWorldEvent::WordLearned: return Who + TEXT(" learned ") + Word;
		case EWorldEvent::ToolFound: return TEXT("You found the ") + FString(UTF8_TO_TCHAR(SimInspect::NameOf(static_cast<ETool>(Count)))).ToLower();
		case EWorldEvent::BeaconSounded: return FString::Printf(TEXT("You sounded the beacon, heard by %d"), Count);
		case EWorldEvent::GateOpened: return Who + TEXT(" opened a gate");
		case EWorldEvent::SnaggleStruck: return Who + FString::Printf(TEXT(" was charged by a Snaggle, health %d%%"), Percent(Event.Value));
		default: break;
		}
		return FString();
	}
}

TArray<FString> SimDeveloperPages::ReadAreas(const FWorld& World)
{
	TArray<FString> Lines;

	for (int Area = 0; Area < World.GetAreaCount(); ++Area)
	{
		FAreaView View;
		if (!SimInspect::ReadArea(World, Area, View))
		{
			continue;
		}

		FString Name = AreaName(Area);
		Name[0] = FChar::ToUpper(Name[0]);

		Lines.Add(FString::Printf(TEXT("%s%s: light %d%%, warmth %d%%, wembits %d, eggs %d, fruit %d, food %d"), *Name, World.IsSealed(Area) ? TEXT(" (shut)") : TEXT(""), Percent(View.Light), Percent(View.Warmth), View.Creatures, View.Eggs, View.Fruit, View.Food));
		Lines.Add(FString::Printf(TEXT("      Smells: food %d%%, fruit %d%%, wembits %d%%, danger %d%%"), Percent(View.Smell[static_cast<int>(ESmell::Food)]), Percent(View.Smell[static_cast<int>(ESmell::Fruit)]), Percent(View.Smell[static_cast<int>(ESmell::Creature)]), Percent(View.Smell[static_cast<int>(ESmell::Hazard)])));
	}

	return Lines;
}

TArray<FString> SimDeveloperPages::ReadEvents(const FWorld& World)
{
	TArray<FString> Lines;

	for (int Index = World.GetEventCount() - 1; Index >= 0 && Lines.Num() < MostEvents; --Index)
	{
		const FWorldEvent& Event = World.GetEventAt(Index);
		FString Line = TimeOf(Event) + TEXT("   ") + WhatHappened(World, Event);

		if (Event.Area != SimWorld::NoArea)
		{
			Line += TEXT(", ") + AreaName(Event.Area);
		}

		Lines.Add(Line);
	}

	if (Lines.Num() == 0)
	{
		Lines.Add(TEXT("Nothing has happened yet."));
	}

	return Lines;
}
