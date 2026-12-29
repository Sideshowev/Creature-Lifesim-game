#include "SimGenePage.h"
#include "SimInspect.h"
#include "SimWorld.h"

namespace
{
	FString Number(double Value)
	{
		return FString::Printf(TEXT("%.3g"), Value);
	}

	FString Lower(const char* Name)
	{
		return FString(UTF8_TO_TCHAR(Name)).ToLower();
	}

	FString KindName(int Kind)
	{
		if (Kind < 0)
		{
			return TEXT("anything");
		}
		const EObjectKind Which = static_cast<EObjectKind>(Kind);
		return Which == EObjectKind::Creature ? FString(TEXT("a wembit")) : Lower(SimTypes::NameOf(Which));
	}

	FString FeelingName(int Drive)
	{
		if (static_cast<EDrive>(Drive) == EDrive::UrgeToMate)
		{
			return TEXT("mating urge");
		}
		return Drive < 0 ? FString(TEXT("any feeling")) : Lower(SimTypes::NameOf(static_cast<EDrive>(Drive)));
	}

	FString WhatItSets(const FGeneLine& Line)
	{
		const FGene& Gene = Line.Gene;
		if (Gene.Type == EGeneType::Number)
		{
			return FString(UTF8_TO_TCHAR(Line.Name));
		}
		if (Gene.Type == EGeneType::Attention)
		{
			return FeelingName(Gene.Drive) + TEXT(" draws its eye to ") + KindName(Gene.Kind);
		}
		return FeelingName(Gene.Drive) + TEXT(", at ") + KindName(Gene.Kind) + TEXT(": ") + Lower(SimTypes::NameOf(Gene.Action)) + (Gene.bGood ? TEXT(" is good") : TEXT(" is bad"));
	}
}

TArray<FString> SimGenePage::ReadLines(const FWorld& World, int CreatureId)
{
	TArray<FGeneLine> Genes;
	Genes.SetNum(SimGenome::MaxGenes);
	const int Count = SimInspect::ReadGenome(World, CreatureId, Genes.GetData(), Genes.Num());
	TArray<FString> Lines;
	for (int Index = 0; Index < Count; ++Index)
	{
		const FGeneLine& Line = Genes[Index];
		FString Text = WhatItSets(Line) + TEXT(": ") + Number(Line.Gene.Value) + TEXT("  (") + Number(Line.Low) + TEXT(" to ") + Number(Line.High) + TEXT(")");
		if (Line.bHasMother)
		{
			Text += TEXT("   mother ") + Number(Line.Mother);
		}
		if (Line.bHasFather)
		{
			Text += TEXT("   father ") + Number(Line.Father);
		}
		if (Line.Gene.SwitchOn != ELifeStage::Baby)
		{
			Text += TEXT("   from ") + Lower(SimInspect::NameOf(Line.Gene.SwitchOn));
		}
		if (Line.Gene.Sex == EGeneSex::FemaleOnly)
		{
			Text += TEXT("   females");
		}
		else if (Line.Gene.Sex == EGeneSex::MaleOnly)
		{
			Text += TEXT("   males");
		}
		Lines.Add(Text);
	}
	if (Lines.Num() == 0)
	{
		Lines.Add(TEXT("It was made without genes."));
	}
	return Lines;
}
