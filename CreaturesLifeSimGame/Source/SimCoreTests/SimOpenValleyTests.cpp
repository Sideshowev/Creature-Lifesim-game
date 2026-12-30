#include "SimClock.h"
#include "SimOpenValley.h"
#include "SimTest.h"

#include <array>
#include <cmath>
#include <memory>
#include <string>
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
	SIM_CHECK(World.GetAreaCount() == 13);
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

SIM_TEST(OpenValley_HasThreeCottagesATreeHouseFourteenPlantsAndOneHazard)
{
	FWorld World(1);
	const SimOpenValley::FOpenValley Valley = SimOpenValley::Build(World);
	int Cottages = 0;
	for (int Area = 0; Area < World.GetAreaCount(); ++Area)
	{
		Cottages += SimOpenValley::IsCottage(World, Area) ? 1 : 0;
	}
	SIM_CHECK(Cottages == 4);
	SIM_CHECK(SimOpenValley::IsCottage(World, Valley.Places.Cradle));
	SIM_CHECK(SimOpenValley::IsCottage(World, Valley.TreeHouse));
	SIM_CHECK(!SimOpenValley::IsCottage(World, Valley.Deck));
	SIM_CHECK(!SimOpenValley::IsCottage(World, Valley.Green));
	SIM_CHECK(!SimOpenValley::IsCottage(World, SimWorld::NoArea));
	SIM_CHECK(World.CountObjectsOfKind(EObjectKind::Plant) == 14);
	SIM_CHECK(World.CountObjectsOfKind(EObjectKind::Hazard) == 1);
	SIM_CHECK(World.CountObjectsOfKind(EObjectKind::Bed) == 6);
}

SIM_TEST(OpenValley_NoFloorHasAStepBetweenTwoPlaces)
{
	FWorld World(1);
	const SimOpenValley::FOpenValley Valley = SimOpenValley::Build(World);
	for (int Link = 0; Link < World.GetLinkCount(); ++Link)
	{
		const FAreaLink& Join = World.GetLink(Link);
		SIM_CHECK(std::fabs(World.GetFloorHeight(Join.AreaA, Join.Point) - World.GetFloorHeight(Join.AreaB, Join.Point)) < 1e-9);
	}
	SIM_CHECK(World.GetFloorHeight(Valley.TreeHouse, World.GetArea(Valley.TreeHouse).Setup.Centre) == SimOpenValley::TreeHouseHeight);
	SIM_CHECK(World.GetFloorHeight(Valley.Green, World.GetArea(Valley.Green).Setup.Centre) == 0.0);
	SIM_CHECK(World.GetFloorHeight(SimWorld::NoArea, FVec2{0.0, 0.0}) == 0.0);

	// Heights are saved with the world.
	std::vector<std::uint8_t> Bytes;
	World.Save(Bytes);
	FWorld Copy;
	SIM_CHECK(Copy.Load(Bytes.data(), Bytes.size()) == ELoadResult::Ok);
	const FVec2 HalfWay = World.GetArea(Valley.Ramp).Setup.Centre;
	SIM_CHECK(std::fabs(Copy.GetFloorHeight(Valley.Ramp, HalfWay) - SimOpenValley::TreeHouseHeight / 2) < 1e-9);
	SIM_CHECK(std::fabs(Copy.GetFloorHeight(Valley.Ramp, FVec2{HalfWay.X, HalfWay.Y + 1.0}) - World.GetFloorHeight(Valley.Ramp, FVec2{HalfWay.X, HalfWay.Y + 1.0})) < 1e-9);
}

SIM_TEST(OpenValley_AWembitWalksUpToTheTreeHouseAndDownAgain)
{
	bool bUp = false;
	bool bDown = false;
	// In 1 valley of 24 nobody went up in twelve hours, so it gets three tries.
	for (std::uint64_t Seed = 5; Seed < 8 && !bDown; ++Seed)
	{
		bUp = false;
		const std::unique_ptr<FWorld> World = std::make_unique<FWorld>(Seed);
		const SimOpenValley::FOpenValley Valley = SimOpenValley::Build(*World);
		for (int Index = 0; Index < 4; ++Index)
		{
			World->AddCreature(SimGenome::MakeStarter(Index), Index % 2 == 0 ? ESex::Female : ESex::Male, Valley.SouthMeadow,
				World->GetArea(Valley.SouthMeadow).Setup.Centre);
		}
		// Any of the four, but the one that comes down is one that went up. When
		// the first goes is chance, and has been as late as six hours.
		std::array<bool, 4> WentUp{};
		for (int Step = 0; Step < 12 * 3600 * 20 && !bDown; ++Step)
		{
			World->Step();
			for (std::size_t Id = 0; Id < WentUp.size(); ++Id)
			{
				const FWorldCreature* Body = World->FindCreature(static_cast<int>(Id));
				if (Body == nullptr)
				{
					continue;
				}
				WentUp[Id] = WentUp[Id] || Body->Area == Valley.TreeHouse;
				bUp = bUp || WentUp[Id];
				bDown = bDown || (WentUp[Id] && Body->Area == Valley.SouthMeadow);
			}
		}
	}
	SIM_CHECK(bUp);
	SIM_CHECK(bDown);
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

SIM_TEST(OpenValley_EveryPlaceHasItsOwnName)
{
	const auto IsCalled = [](const FWorld& World, int Area, const char* Name)
	{
		return std::string(SimOpenValley::NameOfPlace(World, Area)) == Name;
	};
	FWorld World(1);
	const SimOpenValley::FOpenValley Valley = SimOpenValley::Build(World);
	SIM_CHECK(IsCalled(World, Valley.Places.Cradle, "the Cradle"));
	SIM_CHECK(IsCalled(World, Valley.Green, "the Green"));
	SIM_CHECK(IsCalled(World, Valley.Places.Works, "the Works"));
	SIM_CHECK(IsCalled(World, Valley.SouthMeadow, "the south meadow"));
	SIM_CHECK(IsCalled(World, Valley.RestCottage, "the rest cottage"));
	SIM_CHECK(IsCalled(World, Valley.Places.Terraces, "the Terraces"));
	SIM_CHECK(IsCalled(World, Valley.EastMeadow, "the east meadow"));
	SIM_CHECK(IsCalled(World, Valley.NorthMeadow, "the north meadow"));
	SIM_CHECK(IsCalled(World, Valley.Places.Tangle, "the Tangle"));
	SIM_CHECK(IsCalled(World, Valley.FarMeadow, "the far meadow"));
	SIM_CHECK(IsCalled(World, Valley.Ramp, "the ramp"));
	SIM_CHECK(IsCalled(World, Valley.Deck, "the deck"));
	SIM_CHECK(IsCalled(World, Valley.TreeHouse, "the tree house"));
	SIM_CHECK(IsCalled(World, SimWorld::NoArea, "nowhere"));
	SIM_CHECK(IsCalled(World, World.GetAreaCount(), "nowhere"));

	FWorld Old(1);
	const SimWorldKit::FTestValley Places = SimWorldKit::BuildTestValley(Old);
	SIM_CHECK(IsCalled(Old, Places.Cradle, "the Cradle"));
	SIM_CHECK(IsCalled(Old, Places.Terraces, "the Terraces"));
	SIM_CHECK(IsCalled(Old, Places.Works, "the Works"));
	SIM_CHECK(IsCalled(Old, Places.Tangle, "the Tangle"));
	SIM_CHECK(IsCalled(Old, Old.GetAreaCount(), "nowhere"));
}

SIM_TEST(OpenValley_NobodyWalksIntoAWall)
{
	FWorld World(5);
	const SimOpenValley::FOpenValley Valley = SimOpenValley::Build(World);
	for (int Id = 0; Id < 8; ++Id)
	{
		const int Area = Id % 2 == 0 ? Valley.Places.Cradle : Valley.TreeHouse;
		World.AddCreature(SimGenome::MakeStarter(Id % 3), Id % 4 < 2 ? ESex::Female : ESex::Male, Area, World.GetArea(Area).Setup.Centre);
	}
	// How far from the nearest edge that has no opening there.
	const auto FromWall = [&World](const FWorldCreature& Body)
	{
		const FAreaSetup& Setup = World.GetArea(Body.Area).Setup;
		double Least = 100.0;
		for (int Side = 0; Side < 4; ++Side)
		{
			const bool bAlongY = Side < 2;
			const double Edge = (bAlongY ? Setup.Centre.X : Setup.Centre.Y) + (Side % 2 == 0 ? -1.0 : 1.0) * (bAlongY ? Setup.HalfSize.X : Setup.HalfSize.Y);
			bool bOpen = false;
			for (int Link = 0; Link < World.GetLinkCount(); ++Link)
			{
				const FAreaLink& Join = World.GetLink(Link);
				bOpen = bOpen || ((Join.AreaA == Body.Area || Join.AreaB == Body.Area) && Join.bAlongY == bAlongY
					&& std::fabs((bAlongY ? Join.Point.X : Join.Point.Y) - Edge) < 0.01
					&& std::fabs(bAlongY ? Body.Position.Y - Join.Point.Y : Body.Position.X - Join.Point.X) <= Join.HalfWidth);
			}
			if (!bOpen)
			{
				Least = std::fmin(Least, std::fabs((bAlongY ? Body.Position.X : Body.Position.Y) - Edge));
			}
		}
		return Least;
	};
	int Steps = 0;
	int InWall = 0;
	int Places = 0;
	std::vector<bool> bSeen(static_cast<std::size_t>(World.GetAreaCount()), false);
	for (int Step = 0; Step < 60 * 60 * FSimClock::StepsPerSecond; ++Step)
	{
		World.Step();
		for (int Index = 0; Index < World.GetCreatureCount(); ++Index)
		{
			const FWorldCreature& Body = World.GetCreatureAt(Index);
			if (!Body.Creature.IsDead() && !Body.Creature.IsSleeping())
			{
				++Steps;
				InWall += FromWall(Body) < 0.2 ? 1 : 0;
				Places += bSeen[static_cast<std::size_t>(Body.Area)] ? 0 : 1;
				bSeen[static_cast<std::size_t>(Body.Area)] = true;
			}
		}
	}
	SIM_CHECK(Steps > 100000);
	SIM_CHECK(InWall * 1000 < Steps); // A moment beside a door post, or when one is shoved.
	SIM_CHECK(Places > 5);            // They still get through the doorways.
}
