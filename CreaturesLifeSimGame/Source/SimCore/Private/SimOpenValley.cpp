#include "SimOpenValley.h"

namespace
{
	int AddMeadow(FWorld& World, FVec2 Centre, FVec2 HalfSize, double Openness, double Warmth)
	{
		FAreaSetup Meadow;
		Meadow.Centre = Centre;
		Meadow.HalfSize = HalfSize;
		Meadow.Openness = Openness;
		Meadow.Warmth = Warmth;
		return World.AddArea(Meadow);
	}

	int AddCottage(FWorld& World, FVec2 Centre)
	{
		// Dim by day, and lit by its own lamps at night.
		FAreaSetup Cottage;
		Cottage.Centre = Centre;
		Cottage.HalfSize = FVec2{4.5, 4.0};
		Cottage.Openness = 0.3;
		Cottage.Warmth = 0.8;
		Cottage.Lamp = 0.4;
		return World.AddArea(Cottage);
	}
}

SimOpenValley::FOpenValley SimOpenValley::Build(FWorld& World)
{
	FOpenValley V;
	V.Places.Types = SimWorldKit::AddStandardTypes(World);
	const SimWorldKit::FStandardTypes& T = V.Places.Types;
	const double X = 10.0;
	const double Y = 8.0;
	const FVec2 Half{X, Y};

	// The middles of the three columns of meadows, west to east.
	const double X1 = 4.5 + X;
	const double X2 = X1 + 2 * X;
	const double X3 = X2 + 2 * X;

	V.Places.Cradle = AddCottage(World, FVec2{0.0, 0.0});
	V.Green = AddMeadow(World, FVec2{X1, 0.0}, Half, 1.0, 0.8);
	V.Places.Works = AddCottage(World, FVec2{X1, Y + 4.0});
	V.SouthMeadow = AddMeadow(World, FVec2{X1, -2 * Y}, Half, 1.0, 0.8);
	V.RestCottage = AddCottage(World, FVec2{0.0, -2 * Y});
	V.Places.Terraces = AddMeadow(World, FVec2{X2, 0.0}, Half, 1.0, 0.8);
	V.EastMeadow = AddMeadow(World, FVec2{X2, -2 * Y}, Half, 1.0, 0.8);
	V.NorthMeadow = AddMeadow(World, FVec2{X2, 2 * Y}, Half, 1.0, 0.8);
	V.Places.Tangle = AddMeadow(World, FVec2{X3, 0.0}, Half, 0.9, 0.6);
	V.FarMeadow = AddMeadow(World, FVec2{X3, -2 * Y}, Half, 1.0, 0.7);

	// The tree house, south of the south meadow: a ramp, a deck and a room.
	// The south meadow is the busiest. Beside the quiet north meadow, no
	// creature found its way up in 24 hours of play.
	const double South = -3 * Y;
	const double RampLength = 9.0;
	FAreaSetup Up;
	Up.Centre = FVec2{X1, South - RampLength / 2};
	Up.HalfSize = FVec2{1.25, RampLength / 2};
	Up.Warmth = 0.8;
	Up.FloorHeight = TreeHouseHeight / 2;
	Up.RiseNorth = -TreeHouseHeight / RampLength;
	V.Ramp = World.AddArea(Up);
	FAreaSetup Deck;
	Deck.Centre = FVec2{X1, South - RampLength - 2.0};
	Deck.HalfSize = FVec2{3.2, 2.0};
	Deck.Openness = 0.9;   // Under the leaves.
	Deck.Warmth = 0.8;
	Deck.FloorHeight = TreeHouseHeight;
	V.Deck = World.AddArea(Deck);
	FAreaSetup Room;
	Room.Centre = FVec2{X1, South - RampLength - 7.0};
	Room.HalfSize = FVec2{3.2, 3.0};
	Room.Openness = 0.3;
	Room.Warmth = 0.8;
	Room.Lamp = 0.4;
	Room.FloorHeight = TreeHouseHeight;
	V.TreeHouse = World.AddArea(Room);
	World.LinkAreas(V.SouthMeadow, V.Ramp, FVec2{X1, South}, 1.25, false);
	World.LinkAreas(V.Ramp, V.Deck, FVec2{X1, South - RampLength}, 1.25, false);
	World.LinkAreas(V.TreeHouse, V.Deck, FVec2{X1, South - RampLength - 4.0}, 1.0, true);

	// A doorway into each cottage, and open ground everywhere else.
	World.LinkAreas(V.Places.Cradle, V.Green, FVec2{4.5, 0.0}, 1.0, true);
	World.LinkAreas(V.Places.Works, V.Green, FVec2{X1, Y}, 1.0, true);
	World.LinkAreas(V.RestCottage, V.SouthMeadow, FVec2{4.5, -2 * Y}, 1.0, true);
	World.LinkAreas(V.Green, V.Places.Terraces, FVec2{X1 + X, 0.0}, Y, false);
	World.LinkAreas(V.Places.Terraces, V.Places.Tangle, FVec2{X2 + X, 0.0}, Y, false);
	World.LinkAreas(V.SouthMeadow, V.EastMeadow, FVec2{X1 + X, -2 * Y}, Y, false);
	World.LinkAreas(V.EastMeadow, V.FarMeadow, FVec2{X2 + X, -2 * Y}, Y, false);
	World.LinkAreas(V.Green, V.SouthMeadow, FVec2{X1, -Y}, X, false);
	World.LinkAreas(V.Places.Terraces, V.EastMeadow, FVec2{X2, -Y}, X, false);
	World.LinkAreas(V.Places.Terraces, V.NorthMeadow, FVec2{X2, Y}, X, false);
	World.LinkAreas(V.Places.Tangle, V.FarMeadow, FVec2{X3, -Y}, X, false);

	// Where things stand, from the middle of their area.
	const auto Put = [&World](int Type, int Area, double OffX, double OffY)
	{
		const FVec2 C = World.GetArea(Area).Setup.Centre;
		World.AddObject(Type, Area, FVec2{C.X + OffX, C.Y + OffY});
	};
	const int P = T.FruitPlant;
	Put(P, V.Green, -5.5, 5.0);
	Put(P, V.Green, 4.5, -4.5);
	Put(P, V.Deck, 2.3, 0.0);   // Its smell leads them up the ramp.
	Put(P, V.SouthMeadow, 6.0, 3.0);
	Put(P, V.Places.Terraces, -6.5, 4.5);
	Put(P, V.Places.Terraces, -1.5, -4.0);
	Put(P, V.Places.Terraces, 3.0, 5.0);
	Put(P, V.Places.Terraces, 7.0, -2.5);
	Put(P, V.EastMeadow, -5.0, -3.5);
	Put(P, V.EastMeadow, 4.5, 3.0);
	Put(P, V.NorthMeadow, -3.5, 3.0);
	Put(P, V.NorthMeadow, 5.0, -3.0);
	Put(P, V.Places.Tangle, -3.5, -4.5);
	Put(P, V.FarMeadow, 3.0, -2.0);
	Put(T.Fruit, V.Places.Cradle, 2.5, 2.5);
	Put(T.Fruit, V.Places.Cradle, 3.0, -2.0);
	Put(T.Bed, V.Places.Cradle, -3.0, -2.5);
	Put(T.Bed, V.Places.Works, -3.0, 2.0);
	Put(T.Bed, V.RestCottage, -3.0, -2.0);
	Put(T.Bed, V.RestCottage, -3.0, 2.0);
	Put(T.Bed, V.EastMeadow, 0.0, 0.0);
	Put(T.Bed, V.TreeHouse, -1.8, 1.2);
	Put(T.Toy, V.TreeHouse, 1.6, 0.8);
	Put(T.Toy, V.Places.Cradle, 1.0, -3.0);
	Put(T.Toy, V.Green, -0.5, -2.0);
	Put(T.Toy, V.RestCottage, 1.0, -1.5);
	Put(T.Toy, V.NorthMeadow, 0.5, 0.0);
	Put(T.Toy, V.FarMeadow, -3.5, 2.0);
	Put(T.FoodMachine, V.Places.Works, 0.0, 3.0);

	// Well away from the ways in.
	Put(T.Hazard, V.Places.Tangle, 5.5, 4.0);

	return V;
}

int SimOpenValley::AddSnaggle(FWorld& World, const FOpenValley& Valley)
{
	const FVec2 Middle = World.GetArea(Valley.Places.Tangle).Setup.Centre;
	return World.AddSnaggle(Valley.Places.Tangle, FVec2{Middle.X + 7.0, Middle.Y - 5.0});
}

bool SimOpenValley::IsCottage(const FWorld& World, int Area)
{
	if (Area < 0 || Area >= World.GetAreaCount() || World.GetArea(Area).Setup.Openness > 0.5)
	{
		return false;
	}
	for (int Link = 0; Link < World.GetLinkCount(); ++Link)
	{
		const FAreaLink& Join = World.GetLink(Link);
		if (Join.bDoorway && (Join.AreaA == Area || Join.AreaB == Area))
		{
			return true;
		}
	}
	return false;
}

const char* SimOpenValley::NameOfPlace(const FWorld& World, int Area)
{
	// In the order that Build adds them. The first open valleys ended before the ramp.
	static constexpr const char* Open[] = { "the Cradle", "the Green", "the Works", "the south meadow", "the rest cottage", "the Terraces",
		"the east meadow", "the north meadow", "the Tangle", "the far meadow", "the ramp", "the deck", "the tree house" };
	static constexpr const char* Old[] = { "the Cradle", "the Terraces", "the Works", "the Tangle" };
	constexpr int OpenCount = static_cast<int>(sizeof(Open) / sizeof(Open[0]));
	constexpr int OldCount = static_cast<int>(sizeof(Old) / sizeof(Old[0]));
	constexpr int FirstOpenCount = 10;

	if (Area < 0 || Area >= World.GetAreaCount())
	{
		return "nowhere";
	}
	const bool bOpen = World.GetAreaCount() >= FirstOpenCount;
	if (Area >= (bOpen ? OpenCount : OldCount))
	{
		return "a hall";
	}
	return bOpen ? Open[Area] : Old[Area];
}
