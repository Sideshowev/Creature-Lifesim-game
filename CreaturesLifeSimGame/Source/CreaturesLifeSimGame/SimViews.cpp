#include "SimViews.h"
#include "SimWorld.h"

bool SimViews::CanUse(const FWorld& World, ETool Tool, bool bEverything)
{
	return bEverything || World.HasTool(Tool);
}

bool SimViews::ReadCard(const FWorld& World, int CreatureId, bool bEverything, FCaretakerCard& Out)
{
	FCaretakerCard Card;
	if (!SimInspect::ReadCaretakerCard(World, CreatureId, Card))
	{
		return false;
	}
	if (bEverything)
	{
		FCreatureCard Full;
		if (SimInspect::ReadCard(World, CreatureId, Full))
		{
			Card.bHasHealth = true;
			Card.Health = Full.Health;
			Card.bHasDrives = true;
			Card.Drives = Full.Drives;
			Card.bHasFamily = true;
			Card.AgeHours = Full.AgeHours;
			Card.MotherId = Full.MotherId;
			Card.FatherId = Full.FatherId;
			Card.Children = Full.Children;
			Card.bHasWords = true;
			Card.WordsKnown = Full.WordsKnown;
		}
	}
	Out = Card;
	return true;
}

bool SimViews::ReadDecision(const FWorld& World, int CreatureId, bool bEverything, FDecisionLine& Out)
{
	return bEverything ? SimInspect::ReadDecision(World, CreatureId, Out) : SimInspect::ReadCaretakerDecision(World, CreatureId, Out);
}

int SimViews::ReadWords(const FWorld& World, int CreatureId, bool bEverything, FWordLine* Out, int Max)
{
	return bEverything ? SimInspect::ReadWords(World, CreatureId, Out, Max) : SimInspect::ReadCaretakerWords(World, CreatureId, Out, Max);
}

double SimViews::ReadChemical(const FWorld& World, int CreatureId, bool bEverything, EChemical Chemical)
{
	return bEverything ? SimInspect::ReadChemical(World, CreatureId, Chemical) : SimInspect::ReadCaretakerChemical(World, CreatureId, Chemical);
}
