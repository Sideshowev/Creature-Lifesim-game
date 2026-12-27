#include "SimCreatureGenes.h"

#include <cstddef>

bool FInstinctSet::Add(const FInstinct& Instinct)
{
	if (InstinctCount >= SimBrain::MaxInstincts)
	{
		return false;
	}
	Instincts[static_cast<std::size_t>(InstinctCount)] = Instinct;
	++InstinctCount;
	return true;
}

bool FInstinctSet::Add(const FAttentionInstinct& Pull)
{
	if (AttentionPullCount >= MaxAttentionPulls)
	{
		return false;
	}
	AttentionPulls[static_cast<std::size_t>(AttentionPullCount)] = Pull;
	++AttentionPullCount;
	return true;
}
