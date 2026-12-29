#pragma once

#include "CoreMinimal.h"
#include "SimInspect.h"

// The readings the screens show. Without bEverything they are the caretaker's,
// and each needs its tool. With it, in developer mode, they need none. The kit
// is only looked at, never changed.
namespace SimViews
{
	bool CanUse(const FWorld& World, ETool Tool, bool bEverything);

	bool ReadCard(const FWorld& World, int CreatureId, bool bEverything, FCaretakerCard& Out);
	bool ReadDecision(const FWorld& World, int CreatureId, bool bEverything, FDecisionLine& Out);
	int ReadWords(const FWorld& World, int CreatureId, bool bEverything, FWordLine* Out, int Max);
	double ReadChemical(const FWorld& World, int CreatureId, bool bEverything, EChemical Chemical);
}
