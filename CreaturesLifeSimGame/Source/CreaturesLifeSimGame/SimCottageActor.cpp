#include "SimCottageActor.h"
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
	constexpr double WallHeight = 2.4;
	constexpr double WallThick = 0.15;
	constexpr double BaseHeight = 0.35;
	constexpr double BaseThick = 0.25;
	constexpr double DoorHeight = 1.9;
	constexpr double CornerWidth = 0.28;
	constexpr double Overhang = 0.45;
	constexpr double RoofThick = 0.22;
	constexpr double RoofSlope = 0.85; // rise for each metre toward the ridge
	constexpr int GableBoards = 20;
	constexpr double WindowWidth = 1.1;
	constexpr double WindowHeight = 0.8;
	constexpr double WindowMiddle = 1.4;
	constexpr double OpenWithin = 16.0;
	constexpr double CloseBeyond = 18.0;
	constexpr float FadePerSecond = 4.0f;
	constexpr float WindowGlow = 3.0f;

	const FLinearColor Plaster(0.72f, 0.62f, 0.45f);
	const FLinearColor Timber(0.13f, 0.07f, 0.035f);
	const FLinearColor Stone(0.26f, 0.25f, 0.23f);
	const FLinearColor Thatch(0.33f, 0.22f, 0.09f);
	const FLinearColor Glass(0.10f, 0.13f, 0.15f);
	const FLinearColor LampGlow(1.0f, 0.50f, 0.17f);
}

ASimCottageActor::ASimCottageActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork; // After the camera has moved.
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> BoxMeshFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FadeMaterialFinder(TEXT("/Game/World/M_FadingShape.M_FadingShape"));

	BoxMesh = BoxMeshFinder.Object;
	FadeMaterial = FadeMaterialFinder.Object;
}

void ASimCottageActor::AddBox(int Cottage, int Group, const FVector& Place, const FRotator& Turn, const FVector& Size, const FLinearColor& Colour, bool bWindow)
{
	UStaticMeshComponent* Box = NewObject<UStaticMeshComponent>(this);
	Box->SetMobility(EComponentMobility::Movable);
	Box->SetupAttachment(RootComponent);
	Box->SetStaticMesh(BoxMesh);
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Box->SetWorldLocationAndRotation(Place, Turn);
	Box->SetWorldScale3D(Size / 100.0f);
	Box->RegisterComponent();

	Boxes.Add(Box);

	Box->SetMaterial(0, FadeMaterial);
	UMaterialInstanceDynamic* Paint = Box->CreateDynamicMaterialInstance(0);
	Paint->SetVectorParameterValue(TEXT("Color"), Colour);
	Paints.Add(Paint);

	FPart Part;
	Part.Cottage = Cottage;
	Part.Group = Group;
	Part.bWindow = bWindow;
	Parts.Add(Part);
}

void ASimCottageActor::AddWallBox(int Cottage, EGroup Side, int Group, double From, double To, double Bottom, double Top, double Thickness, const FLinearColor& Colour, bool bWindow)
{
	if (To - From < 0.01)
	{
		return;
	}

	const FCottage& C = Cottages[Cottage];
	FVector Place;
	FRotator Turn(0, 0, 0);
	FVector Size;

	if (Side == East || Side == West)
	{
		Place = ASimValleyActor::ToUnreal(FVec2{C.Centre.X + (Side == East ? 1.0 : -1.0) * C.HalfSize.X, C.Centre.Y + (From + To) / 2.0}, C.Floor + (Bottom + Top) / 2.0);
		Size = FVector(Thickness * 100.0f, (To - From) * 100.0f, (Top - Bottom) * 100.0f);
	}
	else // North or South
	{
		Place = ASimValleyActor::ToUnreal(FVec2{C.Centre.X + (From + To) / 2.0, C.Centre.Y + (Side == North ? 1.0 : -1.0) * C.HalfSize.Y}, C.Floor + (Bottom + Top) / 2.0);
		Size = FVector((To - From) * 100.0f, Thickness * 100.0f, (Top - Bottom) * 100.0f);
	}

	AddBox(Cottage, Group, Place, Turn, Size, Colour, bWindow);
}

void ASimCottageActor::BuildWall(const FWorld& World, int Cottage, EGroup Side)
{
	const FCottage& C = Cottages[Cottage];
	double Half;
	if (Side == East || Side == West)
	{
		Half = C.HalfSize.Y;
	}
	else
	{
		Half = C.HalfSize.X;
	}

	// Is there a doorway in this wall?
	const bool bRunsAlongY = Side == East || Side == West;
	const double WallAt = bRunsAlongY
		? C.Centre.X + (Side == East ? 1.0 : -1.0) * C.HalfSize.X
		: C.Centre.Y + (Side == North ? 1.0 : -1.0) * C.HalfSize.Y;
	bool bDoor = false;
	double DoorAt = 0.0;
	double DoorHalf = 0.0;
	for (int Index = 0; Index < World.GetLinkCount(); ++Index)
	{
		const FAreaLink& Join = World.GetLink(Index);
		if (!Join.bDoorway || (Join.AreaA != C.Area && Join.AreaB != C.Area) || Join.bAlongY != bRunsAlongY)
		{
			continue;
		}
		if (FMath::Abs((bRunsAlongY ? Join.Point.X : Join.Point.Y) - WallAt) < 0.01)
		{
			bDoor = true;
			DoorAt = bRunsAlongY ? Join.Point.Y - C.Centre.Y : Join.Point.X - C.Centre.X;
			DoorHalf = Join.HalfWidth;
		}
	}

	TArray<TPair<double, double>> Stretches;
	if (bDoor)
	{
		Stretches.Add(TPair<double, double>(-Half, DoorAt - DoorHalf));
		Stretches.Add(TPair<double, double>(DoorAt + DoorHalf, Half));
	}
	else
	{
		Stretches.Add(TPair<double, double>(-Half, Half));
	}
	for (const TPair<double, double>& Stretch : Stretches)
	{
		if (Stretch.Value - Stretch.Key < 0.01)
		{
			continue;
		}

		// Stone base
		AddWallBox(Cottage, Side, Base, Stretch.Key, Stretch.Value, 0.0, BaseHeight, BaseThick, C.Floor > 0.0 ? Timber : Stone);

		// Wall
		AddWallBox(Cottage, Side, Side, Stretch.Key, Stretch.Value, BaseHeight, WallHeight, WallThick, Plaster);

		// Windows
		if (Stretch.Value - Stretch.Key >= 2.0)
		{
			TArray<double> WindowPositions;
			if (Stretch.Value - Stretch.Key < 6.0)
			{
				WindowPositions.Add((Stretch.Key + Stretch.Value) / 2.0);
			}
			else
			{
				WindowPositions.Add(Stretch.Key + (Stretch.Value - Stretch.Key) * 0.25);
				WindowPositions.Add(Stretch.Key + (Stretch.Value - Stretch.Key) * 0.75);
			}

			for (double WindowPos : WindowPositions)
			{
				// Frame
				AddWallBox(Cottage, Side, Side, WindowPos - WindowWidth / 2.0 - 0.1,
				           WindowPos + WindowWidth / 2.0 + 0.1,
				           WindowMiddle - WindowHeight / 2.0 - 0.1,
				           WindowMiddle + WindowHeight / 2.0 + 0.1,
				           WallThick + 0.06, Timber);

				// Glass
				AddWallBox(Cottage, Side, Side, WindowPos - WindowWidth / 2.0,
				           WindowPos + WindowWidth / 2.0,
				           WindowMiddle - WindowHeight / 2.0,
				           WindowMiddle + WindowHeight / 2.0,
				           WallThick + 0.10, Glass, true);
			}
		}
	}

	if (bDoor)
	{
		// Plaster above door
		AddWallBox(Cottage, Side, Side, DoorAt - DoorHalf, DoorAt + DoorHalf,
		           DoorHeight, WallHeight, WallThick, Plaster);

		// Door posts and beam
		AddWallBox(Cottage, Side, Side, DoorAt - DoorHalf - 0.14, DoorAt - DoorHalf,
		           0.0, DoorHeight, WallThick + 0.10, Timber);
		AddWallBox(Cottage, Side, Side, DoorAt + DoorHalf, DoorAt + DoorHalf + 0.14,
		           0.0, DoorHeight, WallThick + 0.10, Timber);
		AddWallBox(Cottage, Side, Side, DoorAt - DoorHalf - 0.14, DoorAt + DoorHalf + 0.14,
		           DoorHeight, DoorHeight + 0.16, WallThick + 0.10, Timber);
	}

	// Top beam
	AddWallBox(Cottage, Side, Side, -Half, Half,
	           WallHeight - 0.16, WallHeight, WallThick + 0.08, Timber);

	if (Side == East || Side == West)
	{
		// Corner posts
		AddWallBox(Cottage, Side, Side, -Half - CornerWidth / 2.0, -Half + CornerWidth / 2.0,
		           0.0, WallHeight, CornerWidth, Timber);
		AddWallBox(Cottage, Side, Side, Half - CornerWidth / 2.0, Half + CornerWidth / 2.0,
		           0.0, WallHeight, CornerWidth, Timber);
	}
}

void ASimCottageActor::BuildRoof(int Cottage)
{
	// The ridge runs along the longer side.
	const FCottage& C = Cottages[Cottage];
	const bool bAlongX = C.HalfSize.X >= C.HalfSize.Y;
	const double Along = bAlongX ? C.HalfSize.X : C.HalfSize.Y;
	const double Across = bAlongX ? C.HalfSize.Y : C.HalfSize.X;
	const double RidgeHeight = WallHeight + Across * RoofSlope;
	const double Length = 2.0 * (Along + Overhang);

	// A place this far along the ridge and across it, from the middle.
	const auto Spot = [&C, bAlongX](double OffAlong, double OffAcross, double Height)
	{
		return ASimValleyActor::ToUnreal(FVec2{ C.Centre.X + (bAlongX ? OffAlong : OffAcross), C.Centre.Y + (bAlongX ? OffAcross : OffAlong) }, C.Floor + Height);
	};
	// The size of an upright box, in metres along the ridge, across it, and up.
	const auto Box = [bAlongX](double SizeAlong, double SizeAcross, double SizeUp)
	{
		return FVector(bAlongX ? SizeAlong : SizeAcross, bAlongX ? SizeAcross : SizeAlong, SizeUp) * 100.0;
	};

	// Two sloping slabs of thatch.
	const FVector Ridge = Spot(0.0, 0.0, RidgeHeight);
	for (const double Sign : { -1.0, 1.0 })
	{
		const FVector Eave = Spot(0.0, Sign * (Across + Overhang), WallHeight - Overhang * RoofSlope);
		const FVector Down = Eave - Ridge;
		const FVector AlongAxis = bAlongX ? FVector(1.0, 0.0, 0.0) : FVector(0.0, 1.0, 0.0);
		const FRotator Turn = FRotationMatrix::MakeFromXY(AlongAxis, Down.GetSafeNormal()).Rotator();
		const FVector Place = (Ridge + Eave) / 2.0 + FVector(0.0, 0.0, RoofThick * 50.0);
		AddBox(Cottage, Roof, Place, Turn, FVector(Length * 100.0, Down.Size() + RoofThick * 50.0, RoofThick * 100.0), Thatch);
	}
	AddBox(Cottage, Roof, Spot(0.0, 0.0, RidgeHeight + RoofThick + 0.04), FRotator::ZeroRotator, Box(Length + 0.1, 0.3, 0.16), Timber);

	// Boards close the gable at each end.
	const double BoardHeight = Across * RoofSlope / GableBoards;
	for (const double End : { -1.0, 1.0 })
	{
		for (int Board = 0; Board < GableBoards; ++Board)
		{
			const double Width = 2.0 * Across * (1.0 - static_cast<double>(Board) / GableBoards); // Its ends are hidden in the thatch, or light would leak out.
			AddBox(Cottage, Roof, Spot(End * Along, 0.0, WallHeight + (Board + 0.5) * BoardHeight), FRotator::ZeroRotator,
				Box(WallThick, Width, BoardHeight), Plaster);
		}
	}

	if (C.Floor > 0.0)
	{
		return; // No fire in a tree.
	}
	const double ChimneyTop = RidgeHeight + 0.7;
	AddBox(Cottage, Roof, Spot(Along * 0.55, 0.0, (WallHeight + ChimneyTop) / 2.0), FRotator::ZeroRotator,
		Box(0.7, 0.7, ChimneyTop - WallHeight), Stone);
}

void ASimCottageActor::ClearCottages()
{
	for (UStaticMeshComponent* Box : Boxes)
	{
		if (Box)
		{
			Box->DestroyComponent();
		}
	}

	Boxes.Empty();
	Paints.Empty();
	Parts.Empty();
	Cottages.Empty();
}

void ASimCottageActor::BuildCottages(const FWorld& World)
{
	for (int Area = 0; Area < World.GetAreaCount(); ++Area)
	{
		if (!SimOpenValley::IsCottage(World, Area))
		{
			continue;
		}

		const FAreaSetup& Setup = World.GetArea(Area).Setup;
		FCottage Cottage;
		Cottage.Centre = Setup.Centre;
		Cottage.HalfSize = Setup.HalfSize;
		Cottage.Area = Area;
		Cottage.Floor = Setup.FloorHeight;

		int Index = Cottages.Add(Cottage);
		BuildWall(World, Index, East);
		BuildWall(World, Index, West);
		BuildWall(World, Index, North);
		BuildWall(World, Index, South);
		BuildRoof(Index);
	}
}

void ASimCottageActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const FWorld* World = Valley ? Valley->GetSimWorld() : nullptr;
	if (!World)
	{
		return;
	}

	if (BuiltFor != Valley->GetWorldsShown())
	{
		ClearCottages();
		BuildCottages(*World);
		BuiltFor = Valley->GetWorldsShown();
	}

	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	const APawn* Camera = Player ? Player->GetPawn() : nullptr;
	if (!Camera)
	{
		return;
	}
	const FVec2 Eye = ASimValleyActor::ToSim(Camera->GetActorLocation());
	const double EyeHeight = Camera->GetActorLocation().Z / 100.0;

	for (FCottage& Cottage : Cottages)
	{
		// How far the camera is outside each wall, and from the cottage.
		const double PastEast = Eye.X - (Cottage.Centre.X + Cottage.HalfSize.X);
		const double PastWest = (Cottage.Centre.X - Cottage.HalfSize.X) - Eye.X;
		const double PastNorth = Eye.Y - (Cottage.Centre.Y + Cottage.HalfSize.Y);
		const double PastSouth = (Cottage.Centre.Y - Cottage.HalfSize.Y) - Eye.Y;
		const double Far = FVector(FMath::Max3(PastEast, PastWest, 0.0), FMath::Max3(PastNorth, PastSouth, 0.0),
			FMath::Max3(EyeHeight - Cottage.Floor - WallHeight, Cottage.Floor - EyeHeight, 0.0)).Size();
		if (Far < OpenWithin)
		{
			Cottage.bOpen = true;
		}
		else if (Far > CloseBeyond)
		{
			Cottage.bOpen = false;
		}

		// The roof, and the walls between the camera and the wembits inside.
		bool bInTheWay[GroupCount];
		bInTheWay[East] = PastEast > 0.0;
		bInTheWay[West] = PastWest > 0.0;
		bInTheWay[North] = PastNorth > 0.0;
		bInTheWay[South] = PastSouth > 0.0;
		bInTheWay[Roof] = true;
		for (int Group = 0; Group < GroupCount; ++Group)
		{
			const float Wanted = Cottage.bOpen && bInTheWay[Group] ? 0.0f : 1.0f;
			Cottage.Shown[Group] = FMath::FInterpConstantTo(Cottage.Shown[Group], Wanted, DeltaSeconds, FadePerSecond);
		}
	}
	for (int Index = 0; Index < Parts.Num(); ++Index)
	{
		const FPart& Part = Parts[Index];
		float Shown = 1.0f;
		if (Part.Group != Base)
		{
			Shown = Cottages[Part.Cottage].Shown[Part.Group];
		}

		Boxes[Index]->SetVisibility(Shown > 0.01f);
		Paints[Index]->SetScalarParameterValue(TEXT("Fade"), Shown);

		if (Part.bWindow)
		{
			const FCottage& Cottage = Cottages[Part.Cottage];
			const FAreaSetup& Setup = World->GetArea(Cottage.Area).Setup;
			double Strength = FMath::Max(0.0, FMath::Clamp(Setup.Lamp, 0.0, 1.0) - World->GetDaylight() * FMath::Clamp(Setup.Openness, 0.0, 1.0));
			Paints[Index]->SetVectorParameterValue(TEXT("Glow"), LampGlow * (WindowGlow * static_cast<float>(Strength)));
		}
	}
}
