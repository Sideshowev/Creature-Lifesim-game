#include "SimWorldGraphs.h"
#include "SimWorld.h"

TArray<FWorldGraph> SimWorldGraphs::ReadGraphs(const FWorld& World)
{
	TArray<FWorldGraph> Graphs;
	const int Count = World.GetHourSampleCount();
	const int First = FMath::Max(Count - MostHours, 0);

	if (Count == 0)
	{
		return Graphs;
	}

	const auto AddGraph = [&](const TCHAR* Name, int FWorldHourSample::* Field)
	{
		FWorldGraph Graph;
		Graph.Name = Name;
		for (int Index = First; Index < Count; ++Index)
		{
			const double Level = World.GetHourSampleAt(Index).*Field;
			Graph.Levels.Add(Level);
			Graph.Highest = FMath::Max(Graph.Highest, Level);
		}
		Graphs.Add(Graph);
	};

	AddGraph(TEXT("Living"), &FWorldHourSample::Living);
	AddGraph(TEXT("Eggs"), &FWorldHourSample::Eggs);
	AddGraph(TEXT("Food lying about"), &FWorldHourSample::Food);
	AddGraph(TEXT("Hatched"), &FWorldHourSample::Hatched);
	AddGraph(TEXT("Starved"), &FWorldHourSample::Starved);
	AddGraph(TEXT("Died of wounds"), &FWorldHourSample::Hurt);
	AddGraph(TEXT("Died of old age"), &FWorldHourSample::DiedOld);

	return Graphs;
}
