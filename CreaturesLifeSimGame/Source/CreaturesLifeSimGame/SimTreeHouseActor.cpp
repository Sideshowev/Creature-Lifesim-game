#include "SimTreeHouseActor.h"
#include "SimOpenValley.h"
#include "SimValleyActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr double PlankThick = 0.12;
	constexpr double RailHeight = 0.75;
	constexpr double RailThick = 0.08;
	constexpr double RailPostEvery = 1.4;
	constexpr double RailPostThick = 0.1;
	constexpr double StiltWidth = 0.22;
	constexpr double TrunkWidth = 1.7;
	constexpr double LeavesWithin = 20.0;
	constexpr double LeavesBeyond = 22.0;
	constexpr float FadeSpeed = 4.0f;

	const FLinearColor Planks(0.30f, 0.18f, 0.08f);
	const FLinearColor Rail(0.17f, 0.09f, 0.04f);
	const FLinearColor Bark(0.12f, 0.075f, 0.04f);
	const FLinearColor LeafDark(0.05f, 0.13f, 0.03f);
	const FLinearColor LeafLight(0.10f, 0.21f, 0.05f);
}

ASimTreeHouseActor::ASimTreeHouseActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork; // After the camera has moved.
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> BoxMeshFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> RoundMeshFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> BallMeshFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FadeMaterialFinder(TEXT("/Game/World/M_FadingShape.M_FadingShape"));

	BoxMesh = BoxMeshFinder.Object;
	RoundMesh = RoundMeshFinder.Object;
	BallMesh = BallMeshFinder.Object;
	FadeMaterial = FadeMaterialFinder.Object;
}

void ASimTreeHouseActor::AddShape(UStaticMesh* Mesh, const FVector& Place, const FRotator& Turn, const FVector& Size, const FLinearColor& Colour, int Tree)
{
	UStaticMeshComponent* Shape = NewObject<UStaticMeshComponent>(this);
	Shape->SetMobility(EComponentMobility::Movable);
	Shape->SetupAttachment(RootComponent);
	Shape->SetStaticMesh(Mesh);
	Shape->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Shape->SetWorldLocationAndRotation(Place, Turn);
	Shape->SetWorldScale3D(Size / 100.0f);
	Shape->RegisterComponent();

	Shapes.Add(Shape);

	Shape->SetMaterial(0, FadeMaterial);
	UMaterialInstanceDynamic* Paint = Shape->CreateDynamicMaterialInstance(0);
	Paint->SetVectorParameterValue(TEXT("Color"), Colour);
	Paints.Add(Paint);

	TreeOf.Add(Tree);
}

void ASimTreeHouseActor::AddBeam(const FVector& From, const FVector& To, double Thickness, const FLinearColor& Colour, bool bRound, int Tree)
{
	const FVector Along = To - From;
	if (Along.Size() < 1.0f)
	{
		return;
	}

	const FVector Middle = (From + To) / 2.0f;
	const FRotator Turn = FRotationMatrix::MakeFromZ(Along).Rotator();
	const FVector Size(Thickness * 100.0, Thickness * 100.0, Along.Size());
	AddShape(bRound ? RoundMesh : BoxMesh, Middle, Turn, Size, Colour, Tree);
}

void ASimTreeHouseActor::BuildFloor(const FWorld& World, int Area)
{
	const FAreaSetup& Setup = World.GetArea(Area).Setup;
	const FVec2 C = Setup.Centre;
	const FVec2 H = Setup.HalfSize;
	// The middles of the four borders.
	const FVector East = ASimValleyActor::ToUnreal(FVec2{C.X + H.X, C.Y}, World.GetFloorHeight(Area, {C.X + H.X, C.Y}));
	const FVector West = ASimValleyActor::ToUnreal(FVec2{C.X - H.X, C.Y}, World.GetFloorHeight(Area, {C.X - H.X, C.Y}));
	const FVector North = ASimValleyActor::ToUnreal(FVec2{C.X, C.Y + H.Y}, World.GetFloorHeight(Area, {C.X, C.Y + H.Y}));
	const FVector South = ASimValleyActor::ToUnreal(FVec2{C.X, C.Y - H.Y}, World.GetFloorHeight(Area, {C.X, C.Y - H.Y}));

	// The axes of the floor.
	const FVector AxisX = East - West;
	const FVector AxisY = South - North;

	const FRotator Turn = FRotationMatrix::MakeFromXY(AxisX, AxisY).Rotator();
	const FVector Up = Turn.Quaternion().GetUpVector();

	// Place the planks just below the floor.
	const FVector Place = (East + West) / 2 - Up * (PlankThick * 50);

	// The size of the planks.
	const FVector Size(AxisX.Size(), AxisY.Size(), PlankThick * 100);
	AddShape(BoxMesh, Place, Turn, Size, Planks);

	// Thin dark lines to look like planks.
	for (double Y = -H.Y + 0.5; Y < H.Y; Y += 0.5)
	{
		const FVector WestPoint = ASimValleyActor::ToUnreal(FVec2{C.X - H.X, C.Y + Y}, World.GetFloorHeight(Area, {C.X - H.X, C.Y + Y}));
		const FVector EastPoint = ASimValleyActor::ToUnreal(FVec2{C.X + H.X, C.Y + Y}, World.GetFloorHeight(Area, {C.X + H.X, C.Y + Y}));
		AddBeam(WestPoint, EastPoint, 0.03, Rail);
	}
}

void ASimTreeHouseActor::BuildRailings(const FWorld& World, int Area)
{
	const FAreaSetup& Setup = World.GetArea(Area).Setup;
	const FVec2 C = Setup.Centre;
	const FVec2 H = Setup.HalfSize;

	// The stretches of a border that need a railing, in metres from its middle.
	const auto Edge = [&](bool bAlongY, double Sign)
	{
		TArray<TPair<double, double>> Stretches;
		const double Half = bAlongY ? H.Y : H.X;
		const double BorderAt = bAlongY ? C.X + Sign * H.X : C.Y + Sign * H.Y;
		for (int Index = 0; Index < World.GetLinkCount(); ++Index)
		{
			const FAreaLink& Join = World.GetLink(Index);
			if ((Join.AreaA != Area && Join.AreaB != Area) || Join.bAlongY != bAlongY || FMath::Abs((bAlongY ? Join.Point.X : Join.Point.Y) - BorderAt) > 0.01)
			{
				continue;
			}
			if (!Join.bDoorway) // Beside a doorway stands the room's own wall.
			{
				const double Gap = bAlongY ? Join.Point.Y - C.Y : Join.Point.X - C.X;
				Stretches.Add(TPair<double, double>(-Half, Gap - Join.HalfWidth));
				Stretches.Add(TPair<double, double>(Gap + Join.HalfWidth, Half));
			}
			return Stretches;
		}
		Stretches.Add(TPair<double, double>(-Half, Half));
		return Stretches;
	};

	// The four borders of the area.
	for (const bool bAlongY : {true, false})
	{
		for (const double Sign : {1.0, -1.0})
		{
			const TArray<TPair<double, double>> Stretches = Edge(bAlongY, Sign);
			for (const TPair<double, double>& Stretch : Stretches)
			{
				if (Stretch.Value - Stretch.Key < 0.05)
				{
					continue;
				}

				// The two ends of the stretch.
				const FVec2 Start = bAlongY
					? FVec2{C.X + Sign * H.X, C.Y + Stretch.Key}
					: FVec2{C.X + Stretch.Key, C.Y + Sign * H.Y};
				const FVec2 End = bAlongY
					? FVec2{C.X + Sign * H.X, C.Y + Stretch.Value}
					: FVec2{C.X + Stretch.Value, C.Y + Sign * H.Y};

				// The floor height at each end.
				const double FloorStart = World.GetFloorHeight(Area, Start);
				const double FloorEnd = World.GetFloorHeight(Area, End);

				// Top rail.
				AddBeam(ASimValleyActor::ToUnreal(Start, FloorStart + RailHeight),
				        ASimValleyActor::ToUnreal(End, FloorEnd + RailHeight), RailThick, Rail);
				// Second rail.
				AddBeam(ASimValleyActor::ToUnreal(Start, FloorStart + RailHeight / 2.0),
				        ASimValleyActor::ToUnreal(End, FloorEnd + RailHeight / 2.0), RailThick, Rail);

				// Posts at the ends and evenly between.
				const int Spans = FMath::CeilToInt((Stretch.Value - Stretch.Key) / RailPostEvery);
				for (int Post = 0; Post <= Spans; ++Post)
				{
					const double Share = static_cast<double>(Post) / Spans;
					const FVec2 Foot{ Start.X + (End.X - Start.X) * Share, Start.Y + (End.Y - Start.Y) * Share };
					const double Floor = World.GetFloorHeight(Area, Foot);
					AddBeam(ASimValleyActor::ToUnreal(Foot, Floor), ASimValleyActor::ToUnreal(Foot, Floor + RailHeight + 0.08), RailPostThick, Rail);
				}
			}
		}
	}
}

void ASimTreeHouseActor::BuildPosts(const FWorld& World, int Area)
{
	const FAreaSetup& Setup = World.GetArea(Area).Setup;
	const double OutX = Setup.HalfSize.X - 0.15;
	const double OutY = Setup.HalfSize.Y - 0.15;
	const auto Stilt = [&](double OffX, double OffY)
	{
		const FVec2 Foot{ Setup.Centre.X + OffX, Setup.Centre.Y + OffY };
		const double Floor = World.GetFloorHeight(Area, Foot);
		if (Floor >= 0.4)
		{
			AddBeam(ASimValleyActor::ToUnreal(Foot, 0.0), ASimValleyActor::ToUnreal(Foot, Floor - PlankThick), StiltWidth, Bark);
		}
	};
	for (const double Side : { -1.0, 1.0 })
	{
		Stilt(Side * OutX, -OutY);
		Stilt(Side * OutX, OutY);
		if (Setup.HalfSize.Y > 2.5)
		{
			Stilt(Side * OutX, 0.0);
		}
	}
}

void ASimTreeHouseActor::BuildTree(const FWorld& World, int Area)
{
	const FAreaSetup& Setup = World.GetArea(Area).Setup;
	const FVec2 C = Setup.Centre;

	// The tree stands behind the room, on the far side from its doorway.
	FVec2 Back{ 0.0, 1.0 };
	for (int Index = 0; Index < World.GetLinkCount(); ++Index)
	{
		const FAreaLink& Join = World.GetLink(Index);
		if (Join.bDoorway && (Join.AreaA == Area || Join.AreaB == Area))
		{
			Back = Join.bAlongY ? FVec2{ Join.Point.X > C.X ? -1.0 : 1.0, 0.0 } : FVec2{ 0.0, Join.Point.Y > C.Y ? -1.0 : 1.0 };
			break;
		}
	}
	const double Deep = Back.X != 0.0 ? Setup.HalfSize.X : Setup.HalfSize.Y;
	const double Wide = Back.X != 0.0 ? Setup.HalfSize.Y : Setup.HalfSize.X;

	// A place this far behind the middle of the trunk and to the side of it.
	// Heights are from the ground.
	const double TrunkAt = Deep + TrunkWidth / 2.0 + 0.1;
	const auto Spot = [&](double OffSide, double OffBack, double Height)
	{
		const double Behind = TrunkAt + OffBack;
		return ASimValleyActor::ToUnreal(FVec2{ C.X + Back.X * Behind - Back.Y * OffSide, C.Y + Back.Y * Behind + Back.X * OffSide }, Height);
	};
	const double Floor = Setup.FloorHeight;

	AddBeam(Spot(0.0, 0.0, 0.0), Spot(0.0, 0.0, Floor + 6.5), TrunkWidth, Bark, true);

	// Two limbs hold up the front of the room.
	for (const double Side : { -1.0, 1.0 })
	{
		AddBeam(Spot(0.0, 0.0, 0.6), Spot(Side * Wide * 0.8, -TrunkAt - Deep * 0.6, Floor - PlankThick), 0.45, Bark, true);
	}

	FTree Tree;
	Tree.Middle = ASimValleyActor::ToUnreal(C, Floor);
	const int TreeIndex = Trees.Add(Tree);

	// Boughs up into the leaves. They fade too, or bare stumps would be left.
	for (const FVec2& Bough : { FVec2{ -3.0, -1.5 }, FVec2{ 3.0, -1.5 }, FVec2{ -1.8, 2.2 }, FVec2{ 2.0, 2.0 } })
	{
		AddBeam(Spot(0.0, 0.0, Floor + 5.4), Spot(Bough.X, Bough.Y, Floor + 7.5), 0.5, Bark, true, TreeIndex);
	}

	struct FLeaves
	{
		double Side;
		double Behind;
		double Height;   // Above the floor.
		double Width;
	};
	const FLeaves Clumps[] = {
		{ 0.0, 0.0, 9.0, 6.0 },
		{ -3.2, -1.6, 8.0, 4.6 },
		{ 3.2, -1.6, 8.2, 4.8 },
		{ -2.0, 2.4, 7.8, 4.4 },
		{ 2.2, 2.2, 7.9, 4.6 },
		{ 0.0, -3.4, 8.6, 4.4 },
		{ 0.4, 1.0, 10.4, 4.0 }
	};
	bool bDark = true;
	for (const FLeaves& Clump : Clumps)
	{
		AddShape(BallMesh, Spot(Clump.Side, Clump.Behind, Floor + Clump.Height), FRotator::ZeroRotator,
			FVector(Clump.Width, Clump.Width, Clump.Width * 0.75) * 100.0, bDark ? LeafDark : LeafLight, TreeIndex);
		bDark = !bDark;
	}
}

void ASimTreeHouseActor::BuildAll(const FWorld& World)
{
	for (int Area = 0; Area < World.GetAreaCount(); ++Area)
	{
		if (World.GetArea(Area).Setup.FloorHeight <= 0.0)
		{
			continue;
		}

		BuildFloor(World, Area);
		BuildPosts(World, Area);

		if (!SimOpenValley::IsCottage(World, Area))
		{
			BuildRailings(World, Area);
		}
		else
		{
			BuildTree(World, Area);
		}
	}
}

void ASimTreeHouseActor::ClearAll()
{
	for (UStaticMeshComponent* Shape : Shapes)
	{
		if (Shape)
		{
			Shape->DestroyComponent();
		}
	}

	Shapes.Empty();
	Paints.Empty();
	TreeOf.Empty();
	Trees.Empty();
}

void ASimTreeHouseActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const FWorld* World = Valley ? Valley->GetSimWorld() : nullptr;
	if (!World)
	{
		return;
	}

	if (BuiltFor != Valley->GetWorldsShown())
	{
		ClearAll();
		BuildAll(*World);
		BuiltFor = Valley->GetWorldsShown();
	}

	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	const APawn* Camera = Player ? Player->GetPawn() : nullptr;
	if (!Camera)
	{
		return;
	}

	for (FTree& Tree : Trees)
	{
		const double Distance = FVector::Dist(Tree.Middle, Camera->GetActorLocation()) / 100.0;
		if (Distance < LeavesWithin)
		{
			Tree.bOpen = true;
		}
		else if (Distance > LeavesBeyond)
		{
			Tree.bOpen = false;
		}

		const float Wanted = Tree.bOpen ? 0.0f : 1.0f;
		Tree.Shown = FMath::FInterpConstantTo(Tree.Shown, Wanted, DeltaSeconds, FadeSpeed);
	}

	for (int Index = 0; Index < Shapes.Num(); ++Index)
	{
		if (TreeOf[Index] >= 0)
		{
			const float Shown = Trees[TreeOf[Index]].Shown;
			Shapes[Index]->SetVisibility(Shown > 0.01f);
			Paints[Index]->SetScalarParameterValue(TEXT("Fade"), Shown);
		}
	}
}
