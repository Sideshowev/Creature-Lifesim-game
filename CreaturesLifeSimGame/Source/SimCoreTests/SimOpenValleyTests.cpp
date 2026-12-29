#include "SimOpenValley.h"
#include "SimTest.h"

#include <cmath>
#include <memory>
#include <vector>

SIM_TEST(OpenValley_EveryPlaceCanBeWalkedTo)
{
	FWorld World(1);
	const SimOpenValley::FOpenValley Valley = SimOpenValley::Build(World);
	std::vector<bool> bReached(static_cast<std::size_t>(World.GetAreaCount()), false);
	bReached[static_cast<std::size_t>(Valley.Places.Cradle)] = true;
	for (int Round = 0; Round < World.GetAreaCount(); ++Round)
	{
		for (int Link = 0; Link < World.GetLinkCount(); ++Link)
		{
			const FAreaLink& Join = World.GetLink(Link);
			const std::size_t A = static_cast<std::size_t>(Join.AreaA);
			const std::size_t B = static_cast<std::size_t>(Join.AreaB);
			const bool bEither = bReached[A] || bReached[B];
			bReached[A] = bEither;
			bReached[B] = bEither;
		}
	}
	SIM_CHECK(World.GetAreaCount() == 10);
	for (const bool bOne : bReached)
	{
		SIM_CHECK(bOne);
	}
}

SIM_TEST(OpenValley_NoTwoPlacesOverlapAndEveryWayLiesOnBothBorders)
{
	FWorld World(1);
	SimOpenValley::Build(World);
	for (int A = 0; A < World.GetAreaCount(); ++A)
	{
		for (int B = A + 1; B < World.GetAreaCount(); ++B)
		{
			const FAreaSetup& One = World.GetArea(A).Setup;
			const FAreaSetup& Two = World.GetArea(B).Setup;
			const bool bApart = std::fabs(One.Centre.X - Two.Centre.X) >= One.HalfSize.X + Two.HalfSize.X - 1e-6
				|| std::fabs(One.Centre.Y - Two.Centre.Y) >= One.HalfSize.Y + Two.HalfSize.Y - 1e-6;
			SIM_CHECK(bApart);
		}
	}
	for (int Link = 0; Link < World.GetLinkCount(); ++Link)
	{
		const FAreaLink& Join = World.GetLink(Link);
		for (const int Area : {Join.AreaA, Join.AreaB})
		{
			const FAreaSetup& Setup = World.GetArea(Area).Setup;
			const double OutX = std::fabs(Join.Point.X - Setup.Centre.X) - Setup.HalfSize.X;
			const double OutY = std::fabs(Join.Point.Y - Setup.Centre.Y) - Setup.HalfSize.Y;
			SIM_CHECK(OutX < 1e-6 && OutY < 1e-6);
			SIM_CHECK(std::fabs(OutX) < 1e-6 || std::fabs(OutY) < 1e-6);
		}
	}
}

SIM_TEST(OpenValley_HasThreeCottagesFourteenPlantsAndOneHazard)
{
	FWorld World(1);
	const SimOpenValley::FOpenValley Valley = SimOpenValley::Build(World);
	int Cottages = 0;
	for (int Area = 0; Area < World.GetAreaCount(); ++Area)
	{
		Cottages += SimOpenValley::IsCottage(World, Area) ? 1 : 0;
	}
	SIM_CHECK(Cottages == 3);
	SIM_CHECK(SimOpenValley::IsCottage(World, Valley.Places.Cradle));
	SIM_CHECK(!SimOpenValley::IsCottage(World, Valley.Green));
	SIM_CHECK(!SimOpenValley::IsCottage(World, SimWorld::NoArea));
	SIM_CHECK(World.CountObjectsOfKind(EObjectKind::Plant) == 14);
	SIM_CHECK(World.CountObjectsOfKind(EObjectKind::Hazard) == 1);
	SIM_CHECK(World.CountObjectsOfKind(EObjectKind::Bed) == 5);
}

SIM_TEST(OpenValley_TakesTheToolsInsideItsPlaces)
{
	FWorld World(1);
	const SimOpenValley::FOpenValley Valley = SimOpenValley::Build(World);
	SimWorldKit::PlaceTools(World, Valley.Places, SimWorldKit::AddToolTypes(World));
	SIM_CHECK(World.CountObjectsOfKind(EObjectKind::Gadget) == 6);
	for (int Index = 0; Index < World.GetObjectCount(); ++Index)
	{
		const FWorldObject& Object = World.GetObjectAt(Index);
		const FAreaSetup& Setup = World.GetArea(Object.Area).Setup;
		SIM_CHECK(std::fabs(Object.Position.X - Setup.Centre.X) <= Setup.HalfSize.X + 1e-6);
		SIM_CHECK(std::fabs(Object.Position.Y - Setup.Centre.Y) <= Setup.HalfSize.Y + 1e-6);
	}
}

SIM_TEST(OpenValley_AFamilyFeedsItselfForSixHours)
{
	const std::unique_ptr<FWorld> World = std::make_unique<FWorld>(3);
	const SimOpenValley::FOpenValley Valley = SimOpenValley::Build(*World);
	for (int Index = 0; Index < 6; ++Index)
	{
		World->AddCreature(SimGenome::MakeStarter(Index), Index % 2 == 0 ? ESex::Female : ESex::Male, Valley.Places.Cradle,
			FVec2{-2.0 + Index * 0.8, 0.0});
	}
	for (int Step = 0; Step < 6 * 3600 * 20; ++Step)
	{
		World->Step();
	}
	SIM_CHECK(World->GetLivingCreatureCount() == 6);
	for (int Index = 0; Index < World->GetCreatureCount(); ++Index)
	{
		SIM_CHECK(World->GetCreatureAt(Index).Creature.GetChemistry().Get(EChemical::Health) > 0.8);
	}
}
