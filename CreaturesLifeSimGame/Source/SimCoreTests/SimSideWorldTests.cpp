#include "SimTest.h"
#include "SimSideWorld.h"

#include <array>
#include <cmath>
#include <memory>
#include <vector>

SIM_TEST(SideWorld_EveryPlaceCanBeReachedAndHasItsName)
{
	FWorld World(1);
	SimSideWorld::Build(World);
	std::vector<bool> bReached(static_cast<std::size_t>(World.GetAreaCount()), false);
	bReached[0] = true;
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
	std::array<int, static_cast<std::size_t>(SimSideWorld::EPlace::Count)> Areas{};
	for (int Area = 0; Area < World.GetAreaCount(); ++Area)
	{
		SIM_CHECK(bReached[static_cast<std::size_t>(Area)]);
		const SimSideWorld::EPlace Place = SimSideWorld::PlaceOf(Area);
		SIM_CHECK(Place != SimSideWorld::EPlace::Count);
		if (Place != SimSideWorld::EPlace::Count)
		{
			++Areas[static_cast<std::size_t>(Place)];
		}
	}
	for (const int Count : Areas)
	{
		SIM_CHECK(Count > 0);
	}
	SIM_CHECK(SimSideWorld::PlaceOf(World.GetAreaCount()) == SimSideWorld::EPlace::Count);
	SIM_CHECK(SimSideWorld::PlaceOf(SimWorld::NoArea) == SimSideWorld::EPlace::Count);
}

SIM_TEST(SideWorld_NoTwoPlacesOverlapOnTheFlatMap)
{
	FWorld World(1);
	SimSideWorld::Build(World);
	for (int A = 0; A < World.GetAreaCount(); ++A)
	{
		for (int B = A + 1; B < World.GetAreaCount(); ++B)
		{
			const FAreaSetup& One = World.GetArea(A).Setup;
			const FAreaSetup& Two = World.GetArea(B).Setup;
			SIM_CHECK(std::fabs(One.Centre.X - Two.Centre.X) >= One.HalfSize.X + Two.HalfSize.X - 1e-6
				|| std::fabs(One.Centre.Y - Two.Centre.Y) >= One.HalfSize.Y + Two.HalfSize.Y - 1e-6);
		}
	}
}

SIM_TEST(SideWorld_EveryWayLiesOnBothBordersAndHasNoStep)
{
	FWorld World(1);
	SimSideWorld::Build(World);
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
		SIM_CHECK(std::fabs(World.GetFloorHeight(Join.AreaA, Join.Point) - World.GetFloorHeight(Join.AreaB, Join.Point)) < 1e-6);
	}
}

SIM_TEST(SideWorld_EachLevelLiesAtItsHeightAndThingsStandInside)
{
	FWorld World(1);
	const SimSideWorld::FSideWorld Side = SimSideWorld::Build(World);
	const auto HeightOf = [&World](int Area) { return World.GetFloorHeight(Area, World.GetArea(Area).Setup.Centre); };
	SIM_CHECK(HeightOf(Side.Green) == 0.0);
	SIM_CHECK(HeightOf(Side.HomeCottage) == 0.0);
	SIM_CHECK(HeightOf(Side.Cradle) == SimSideWorld::BelowHeight);
	SIM_CHECK(HeightOf(Side.Den) == SimSideWorld::BelowHeight);
	SIM_CHECK(HeightOf(Side.Treetops) == SimSideWorld::TreetopHeight);
	for (int Index = 0; Index < World.GetObjectCount(); ++Index)
	{
		const FWorldObject& Object = World.GetObjectAt(Index);
		const FAreaSetup& Setup = World.GetArea(Object.Area).Setup;
		SIM_CHECK(std::fabs(Object.Position.X - Setup.Centre.X) < Setup.HalfSize.X);
		SIM_CHECK(std::fabs(Object.Position.Y - Setup.Centre.Y) < Setup.HalfSize.Y);
	}
}

SIM_TEST(SideWorld_AWembitGoesUpToTheTreesAndBelowGroundAndComesHome)
{
	bool bHome = false;
	for (std::uint64_t Seed = 1; Seed < 4 && !bHome; ++Seed)
	{
		const std::unique_ptr<FWorld> World = std::make_unique<FWorld>(Seed);
		const SimSideWorld::FSideWorld Side = SimSideWorld::Build(*World);
		SimSideWorld::AddSnaggle(*World, Side);
		for (int Index = 0; Index < 4; ++Index)
		{
			World->AddCreature(SimGenome::MakeStarter(Index), Index % 2 == 0 ? ESex::Female : ESex::Male, Side.Green,
				World->GetArea(Side.Green).Setup.Centre);
		}
		std::array<bool, 4> bUp{};
		std::array<bool, 4> bDown{};
		for (int Step = 0; Step < 12 * 3600 * 20 && !bHome; ++Step)
		{
			World->Step();
			for (std::size_t Id = 0; Id < bUp.size(); ++Id)
			{
				const FWorldCreature* Body = World->FindCreature(static_cast<int>(Id));
				if (Body == nullptr)
				{
					continue;
				}
				const SimSideWorld::EPlace Place = SimSideWorld::PlaceOf(Body->Area);
				bUp[Id] = bUp[Id] || Place == SimSideWorld::EPlace::Treetops;
				bDown[Id] = bDown[Id] || Place == SimSideWorld::EPlace::Works || Place == SimSideWorld::EPlace::Cradle;
				bHome = bHome || (bUp[Id] && bDown[Id] && Place == SimSideWorld::EPlace::Green);
			}
		}
	}
	SIM_CHECK(bHome);
}
