#include "SimScanMemory.h"
#include "SimViews.h"

void FScanMemory::Clear()
{
	Samples.Empty();
	NextSampleAt = 0.0;
	Decisions.Empty();
	WatchedId = SimWorld::NoCreature;
}

const TArray<FChemSample>& FScanMemory::GetSamples(int CreatureId) const
{
	const TArray<FChemSample>* Found = Samples.Find(CreatureId);
	if (Found != nullptr)
	{
		return *Found;
	}
	return NoSamples;
}

void FScanMemory::TakeSamples(const FWorld& World, bool bEverything)
{
	if (!SimViews::CanUse(World, ETool::ChemScanner, bEverything) || World.GetSeconds() < NextSampleAt)
	{
		return;
	}
	NextSampleAt = World.GetSeconds() + SecondsBetweenSamples;

	for (auto It = Samples.CreateIterator(); It; ++It)
	{
		if (World.FindCreature(It.Key()) == nullptr)
		{
			It.RemoveCurrent();
		}
	}

	for (int Index = 0; Index < World.GetCreatureCount(); ++Index)
	{
		const FWorldCreature& Body = World.GetCreatureAt(Index);
		if (Body.Creature.IsDead())
		{
			continue;
		}

		FChemSample Sample;
		for (int Chemical = 0; Chemical < SimTypes::ChemicalCount; ++Chemical)
		{
			Sample.Level[Chemical] = static_cast<float>(SimViews::ReadChemical(World, Body.Id, bEverything, static_cast<EChemical>(Chemical)));
		}

		TArray<FChemSample>& Kept = Samples.FindOrAdd(Body.Id);
		Kept.Add(Sample);
		if (Kept.Num() > MostSamples)
		{
			Kept.RemoveAt(0);
		}
	}
}

void FScanMemory::WatchDecisions(const FWorld& World, int ChosenId, bool bEverything)
{
	if (ChosenId != WatchedId)
	{
		Decisions.Empty();
		WatchedId = ChosenId;
	}

	const FWorldCreature* Body = World.FindCreature(ChosenId);
	FDecisionLine Now;
	if (Body == nullptr || Body->Creature.IsDead() || !SimViews::ReadDecision(World, ChosenId, bEverything, Now))
	{
		return;
	}

	const bool bSame = !Decisions.IsEmpty() && Decisions.Last().Action == Now.Action
		&& Decisions.Last().FocusKind == Now.FocusKind && Decisions.Last().bRandomTry == Now.bRandomTry;
	if (bSame)
	{
		Decisions.Last() = Now; // The same choice again, with newer numbers.
		return;
	}
	Decisions.Add(Now);
	if (Decisions.Num() > MostDecisions)
	{
		Decisions.RemoveAt(0);
	}
}

void FScanMemory::Update(const FWorld& World, int ChosenId, bool bEverything)
{
	TakeSamples(World, bEverything);
	WatchDecisions(World, ChosenId, bEverything);
}
