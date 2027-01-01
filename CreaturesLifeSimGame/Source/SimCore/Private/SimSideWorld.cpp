#include "SimSideWorld.h"

namespace
{
	using SimSideWorld::EPlace;

	constexpr double HalfDepth = 1.5;   // Every strip is three metres from front to back.
	constexpr double TopY = 9.0;        // The strip of the treetops on the flat map.
	constexpr double LowY = -9.0;       // And of what lies below ground.

	// In the order that Build adds the areas.
	constexpr EPlace Places[] = {
		EPlace::Green, EPlace::Green, EPlace::Terraces, EPlace::Terraces, EPlace::Terraces,
		EPlace::Reedwater, EPlace::Reedwater, EPlace::Reedwater, EPlace::Tangle, EPlace::Tangle, EPlace::Tangle,
		EPlace::Green, EPlace::Green,
		EPlace::Cradle, EPlace::Works, EPlace::Caves, EPlace::Caves, EPlace::Caves, EPlace::Den,
		EPlace::Treetops, EPlace::Treetops, EPlace::Treetops, EPlace::Treetops, EPlace::Treetops, EPlace::Treetops, EPlace::Treetops,
		EPlace::Treetops, EPlace::Treetops,
		EPlace::Stairs, EPlace::Stairs, EPlace::Stairs, EPlace::Stairs, EPlace::Stairs, EPlace::Stairs, EPlace::Stairs
	};

	struct FStrip
	{
		double West = 0.0;
		double East = 0.0;
		double Y = 0.0;
		double HeightWest = 0.0;
		double HeightEast = 0.0;
		double Openness = 1.0;
		double Warmth = 0.8;
		double Lamp = 0.0;
		double Depth = HalfDepth;
	};

	int AddStrip(FWorld& World, const FStrip& Strip)
	{
		FAreaSetup Setup;
		Setup.Centre = FVec2{(Strip.West + Strip.East) / 2, Strip.Y};
		Setup.HalfSize = FVec2{(Strip.East - Strip.West) / 2, Strip.Depth};
		Setup.Openness = Strip.Openness;
		Setup.Warmth = Strip.Warmth;
		Setup.Lamp = Strip.Lamp;
		Setup.FloorHeight = (Strip.HeightWest + Strip.HeightEast) / 2;
		Setup.RiseEast = (Strip.HeightEast - Strip.HeightWest) / (Strip.East - Strip.West);
		return World.AddArea(Setup);
	}

	// Joins two strips of one level, end to end.
	void Join(FWorld& World, int West, int East)
	{
		const FAreaSetup& A = World.GetArea(West).Setup;
		const FAreaSetup& B = World.GetArea(East).Setup;
		const double Half = A.HalfSize.Y < B.HalfSize.Y ? A.HalfSize.Y : B.HalfSize.Y;
		World.LinkAreas(West, East, FVec2{A.Centre.X + A.HalfSize.X, A.Centre.Y}, Half, false);
	}

	// A room behind a strip, through a doorway at X.
	int AddRoom(FWorld& World, int Front, double X)
	{
		const FAreaSetup Wall = World.GetArea(Front).Setup;
		const double Height = World.GetFloorHeight(Front, FVec2{X, Wall.Centre.Y});
		FStrip Room;
		Room.West = X - 3.5;
		Room.East = X + 3.5;
		Room.Y = Wall.Centre.Y + Wall.HalfSize.Y + HalfDepth;
		Room.HeightWest = Height;
		Room.HeightEast = Height;
		Room.Openness = 0.3;
		Room.Lamp = 0.4;
		const int Area = AddStrip(World, Room);
		World.LinkAreas(Area, Front, FVec2{X, Wall.Centre.Y + Wall.HalfSize.Y}, 1.0, true);
		return Area;
	}

	// Stairs at X from a strip up to the one north of it on the flat map.
	void AddStairs(FWorld& World, int South, int North, double X, double Lamp)
	{
		const FAreaSetup A = World.GetArea(South).Setup;
		const FAreaSetup B = World.GetArea(North).Setup;
		const double From = A.Centre.Y + A.HalfSize.Y;
		const double To = B.Centre.Y - B.HalfSize.Y;
		const double HeightFrom = World.GetFloorHeight(South, FVec2{X, From});
		const double HeightTo = World.GetFloorHeight(North, FVec2{X, To});
		FAreaSetup Stairs;
		Stairs.Centre = FVec2{X, (From + To) / 2};
		Stairs.HalfSize = FVec2{1.0, (To - From) / 2};
		Stairs.Openness = 0.7;
		Stairs.Warmth = 0.8;
		Stairs.Lamp = Lamp;
		Stairs.FloorHeight = (HeightFrom + HeightTo) / 2;
		Stairs.RiseNorth = (HeightTo - HeightFrom) / (To - From);
		const int Area = World.AddArea(Stairs);
		World.LinkAreas(South, Area, FVec2{X, From}, 1.0, false);
		World.LinkAreas(Area, North, FVec2{X, To}, 1.0, false);
	}
}

SimSideWorld::FSideWorld SimSideWorld::Build(FWorld& World)
{
	FSideWorld Side;
	Side.Types = SimWorldKit::AddStandardTypes(World);
	const SimWorldKit::FStandardTypes& T = Side.Types;

	// The ground, west to east: two greens, a hill, the low water with its bridge, the wood.
	const int Green = AddStrip(World, {0.0, 20.0, 0.0});
	const int EastGreen = AddStrip(World, {20.0, 40.0, 0.0});
	const int Rise = AddStrip(World, {40.0, 59.0, 0.0, 0.0, 1.5});
	const int Hill = AddStrip(World, {59.0, 78.0, 0.0, 1.5, 1.5});
	const int Fall = AddStrip(World, {78.0, 97.0, 0.0, 1.5, 0.0});
	const int WestBank = AddStrip(World, {97.0, 115.0, 0.0, 0.0, -1.0});
	const int Bridge = AddStrip(World, {115.0, 123.0, 0.0, -1.0, -1.0, 1.0, 0.7, 0.0, 0.8});
	const int EastBank = AddStrip(World, {123.0, 141.0, 0.0, -1.0, 0.0});
	const int Wood = AddStrip(World, {141.0, 160.0, 0.0, 0.0, 0.0, 0.9, 0.7});
	const int DeepWood = AddStrip(World, {160.0, 179.0, 0.0, 0.0, 0.0, 0.8, 0.6});
	const int FarEnd = AddStrip(World, {179.0, 192.0, 0.0, 0.0, 0.0, 0.8, 0.6});
	const int Home = AddRoom(World, Green, 12.0);
	const int SecondHome = AddRoom(World, EastGreen, 27.0);

	// Below ground.
	const double Low = BelowHeight;
	const int Cradle = AddStrip(World, {2.0, 16.0, LowY, Low, Low, 0.2, 0.9, 0.6});
	const int Works = AddStrip(World, {58.0, 78.0, LowY, Low, Low, 0.1, 0.7, 0.6});
	const int Passage = AddStrip(World, {78.0, 97.0, LowY, Low, Low, 0.0, 0.6, 0.3});
	const int Caves = AddStrip(World, {97.0, 116.0, LowY, Low, Low, 0.0, 0.8, 0.6});
	const int FarCaves = AddStrip(World, {116.0, 140.0, LowY, Low, Low, 0.0, 0.7, 0.4});
	const int Den = AddStrip(World, {140.0, 158.0, LowY, Low, Low, 0.0, 0.6, 0.15});

	// In the trees.
	const double High = TreetopHeight;
	int Deck[7];
	for (int Index = 0; Index < 7; ++Index)
	{
		const double West = 22.0 + 18.0 * Index;
		Deck[Index] = AddStrip(World, {West, West + 18.0, TopY, High, High, 0.9, 0.8});
	}
	const int TreeHouse = AddRoom(World, Deck[1], 48.0);
	const int FarTreeHouse = AddRoom(World, Deck[4], 103.0);

	AddStairs(World, Cradle, Green, 5.0, 0.4);
	AddStairs(World, Works, Hill, 66.0, 0.4);
	AddStairs(World, Caves, WestBank, 106.0, 0.3);
	AddStairs(World, Den, Wood, 150.0, 0.1);
	AddStairs(World, EastGreen, Deck[0], 36.0, 0.0);
	AddStairs(World, Fall, Deck[3], 88.0, 0.0);
	AddStairs(World, Wood, Deck[6], 144.0, 0.0);

	const int Ground[] = { Green, EastGreen, Rise, Hill, Fall, WestBank, Bridge, EastBank, Wood, DeepWood, FarEnd };
	for (int Index = 0; Index + 1 < 11; ++Index)
	{
		Join(World, Ground[Index], Ground[Index + 1]);
	}
	const int Below[] = { Works, Passage, Caves, FarCaves, Den };
	for (int Index = 0; Index + 1 < 5; ++Index)
	{
		Join(World, Below[Index], Below[Index + 1]);
	}
	for (int Index = 0; Index + 1 < 7; ++Index)
	{
		Join(World, Deck[Index], Deck[Index + 1]);
	}

	// Where things stand: how far east, and how near the back.
	const auto Put = [&World](int Type, int Area, double X, double Back)
	{
		World.AddObject(Type, Area, FVec2{X, World.GetArea(Area).Setup.Centre.Y + Back});
	};
	const int P = T.FruitPlant;
	// Little food by the homes, and more the further they go. With plenty at
	// home, nobody ever saw the far end.
	Put(P, EastGreen, 31.5, 0.6);
	Put(P, Green, 17.5, 0.6);
	Put(P, Hill, 68.0, 0.6);
	Put(P, Fall, 82.0, 0.6);
	Put(P, Rise, 50.0, 0.6);
	Put(P, Hill, 62.0, 0.6);
	Put(P, Hill, 74.0, 0.6);
	Put(P, Fall, 92.0, 0.6);
	Put(P, WestBank, 101.0, 0.6);
	Put(P, EastBank, 127.0, 0.6);
	Put(P, EastBank, 136.0, 0.6);
	Put(P, Wood, 147.0, 0.6);
	Put(P, Wood, 156.0, 0.6);
	Put(P, DeepWood, 165.0, 0.6);
	Put(P, DeepWood, 174.0, 0.6);
	Put(P, FarEnd, 184.0, 0.6);
	Put(P, FarEnd, 189.0, 0.6);
	Put(P, Deck[3], 84.0, 0.6);
	Put(P, Deck[5], 120.0, 0.6);
	Put(P, FarCaves, 122.0, 0.6);

	Put(T.Fruit, Cradle, 9.0, -0.5);
	Put(T.Fruit, Cradle, 13.0, 0.4);
	Put(T.Bed, Cradle, 14.0, 0.5);
	Put(T.Toy, Cradle, 10.5, -0.6);
	Put(T.Bed, Home, 9.7, 0.4);
	Put(T.Bed, Home, 14.3, 0.4);
	Put(T.Bed, SecondHome, 24.7, 0.4);
	Put(T.Toy, SecondHome, 29.0, 0.0);
	Put(T.Toy, Green, 8.0, -0.6);
	Put(T.Bed, TreeHouse, 45.7, 0.4);
	Put(T.Toy, TreeHouse, 50.0, 0.0);
	Put(T.Bed, FarTreeHouse, 100.7, 0.4);
	Put(T.Toy, Deck[2], 67.0, -0.4);
	Put(T.Toy, EastBank, 131.0, -0.5);
	Put(T.FoodMachine, Works, 74.0, 0.6);
	Put(T.Toy, Works, 68.0, -0.5);
	Put(T.Bed, Caves, 99.5, 0.5);
	Put(T.Hazard, DeepWood, 169.5, -0.9);
	Put(T.Hazard, FarCaves, 130.0, 0.9);

	Side.Cradle = Cradle;
	Side.Green = Green;
	Side.HomeCottage = Home;
	Side.Terraces = Hill;
	Side.Works = Works;
	Side.Treetops = Deck[0];
	Side.Caves = Caves;
	Side.Tangle = FarEnd;
	Side.Den = Den;
	return Side;
}

int SimSideWorld::AddSnaggle(FWorld& World, const FSideWorld& Side)
{
	const FVec2 Middle = World.GetArea(Side.Den).Setup.Centre;
	return World.AddSnaggle(Side.Den, FVec2{Middle.X + 6.0, Middle.Y});
}

SimSideWorld::EPlace SimSideWorld::PlaceOf(int Area)
{
	constexpr int Count = static_cast<int>(sizeof(Places) / sizeof(Places[0]));
	return Area >= 0 && Area < Count ? Places[Area] : EPlace::Count;
}

const char* SimSideWorld::NameOf(EPlace Place)
{
	static constexpr const char* Names[] = { "the Cradle", "the Green", "the Terraces", "Reedwater", "the Tangle", "the Treetops", "the Works",
		"the Glow caves", "the den", "the stairs" };
	return Place < EPlace::Count ? Names[static_cast<int>(Place)] : "nowhere";
}
