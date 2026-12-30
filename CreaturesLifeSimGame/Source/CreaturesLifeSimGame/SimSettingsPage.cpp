#include "SimSettingsPage.h"
#include "SimWorld.h"

TArray<FString> SimSettingsPage::ReadLines(const FWorld& World, bool bDeveloperMode)
{
	const int Limit = World.GetRules().MaxCreatures;
	TArray<FString> Lines;

	if (Limit <= 0)
	{
		Lines.Add(TEXT("Most wembits at once: no limit   At a limit, eggs wait to hatch until there is room."));
	}
	else
	{
		Lines.Add(FString::Printf(TEXT("Most wembits at once: %d   At the limit, eggs wait to hatch until there is room."), Limit));
	}

	if (!World.HasSnaggles())
	{
		Lines.Add(TEXT("Snaggles: this world has none"));
	}
	else
	{
		Lines.Add(World.AreSnagglesOn() ? TEXT("Snaggles: on   Grumpy, and cannot hurt anybody yet.") : TEXT("Snaggles: off"));
	}
	Lines.Add(bDeveloperMode ? TEXT("Developer mode: on   V: areas   H: event log   J: graphs   X: genes   T, C, M, G: as with the tools") : TEXT("Developer mode: off"));
	Lines.Add(FString());
	Lines.Add(TEXT("W, A, S, D: fly   E, Q: up and down"));
	Lines.Add(TEXT("Right mouse button, held: look round"));
	Lines.Add(TEXT("Mouse: move the hand   Hold it still at a thing: point"));
	Lines.Add(TEXT("Left button, rubbing a wembit: scratch it"));
	Lines.Add(TEXT("Left button, a quick tap on a wembit: slap it"));
	Lines.Add(TEXT("Left button, held on a loose thing: carry it"));
	Lines.Add(TEXT("Middle button: choose the wembit under the hand   Tab: the next one"));
	Lines.Add(TEXT("F: follow the chosen wembit   N: go to the oldest notice"));
	Lines.Add(TEXT("Enter: speak   Typing name and then a word names the chosen wembit"));
	Lines.Add(TEXT("L: wembits and eggs   R: records   K: your tools, and the key of each"));
	Lines.Add(TEXT("P: pause   F5: worlds   O: this page"));

	return Lines;
}

void SimSettingsPage::ChangeLimit(FWorld& World, bool bUp)
{
	const int Limit = World.GetRules().MaxCreatures;

	if (bUp)
	{
		World.SetMaxCreatures(FMath::Min((Limit / LimitStep + 1) * LimitStep, HighestLimit));
	}
	else
	{
		if (Limit > 0)
		{
			World.SetMaxCreatures((Limit - 1) / LimitStep * LimitStep);
		}
	}
}
