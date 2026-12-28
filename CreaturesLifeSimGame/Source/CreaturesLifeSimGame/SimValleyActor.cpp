#include "SimValleyActor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogSimValley, Log, All);

namespace
{
	enum ELook { Ground, Body, Nose, EggLook, FoodLook, PlantLook, ToyLook, BedLook, HazardLook, OtherLook, LookCount };
	enum EShape { Cube, Sphere, Cone, Cylinder, ShapeCount };

	struct FLook
	{
		EShape Shape;
		FLinearColor Colour;
		FVector Size;
		double Height;
	};

	const FLook Table[LookCount] =
	{
		{ Cube,     FLinearColor(0.16f, 0.24f, 0.10f), FVector(1.0, 1.0, 0.1), -0.05 },
		{ Sphere,   FLinearColor(0.80f, 0.70f, 0.50f), FVector(0.55, 0.45, 0.70), 0.35 },
		{ Cone,     FLinearColor(0.45f, 0.25f, 0.12f), FVector(0.15, 0.15, 0.25), 0.45 },
		{ Sphere,   FLinearColor(0.90f, 0.88f, 0.80f), FVector(0.30, 0.30, 0.40), 0.20 },
		{ Sphere,   FLinearColor(0.85f, 0.20f, 0.08f), FVector(0.18, 0.18, 0.18), 0.10 },
		{ Cylinder, FLinearColor(0.08f, 0.35f, 0.08f), FVector(0.30, 0.30, 1.20), 0.60 },
		{ Cube,     FLinearColor(0.10f, 0.30f, 0.85f), FVector(0.30, 0.30, 0.30), 0.15 },
		{ Cylinder, FLinearColor(0.45f, 0.32f, 0.55f), FVector(1.20, 1.20, 0.15), 0.08 },
		{ Cone,     FLinearColor(0.90f, 0.10f, 0.10f), FVector(0.60, 0.60, 0.60), 0.30 },
		{ Cube,     FLinearColor(0.45f, 0.50f, 0.50f), FVector(0.60, 0.60, 0.80), 0.40 }
	};
}

ASimValleyActor::ASimValleyActor()
{
	PrimaryActorTick.bCanEverTick = true;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Looks.SetNum(LookCount);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeMesh(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	UStaticMesh* Shapes[ShapeCount] = { CubeMesh.Object, SphereMesh.Object, ConeMesh.Object, CylinderMesh.Object };

	for (int Row = 0; Row < LookCount; ++Row)
	{
		FString Name = TEXT("Look") + FString::FromInt(Row);
		Looks[Row] = CreateDefaultSubobject<UInstancedStaticMeshComponent>(*Name);
		Looks[Row]->SetupAttachment(RootComponent);
		Looks[Row]->SetMobility(EComponentMobility::Movable);
		Looks[Row]->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Looks[Row]->SetStaticMesh(Shapes[Table[Row].Shape]);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BaseMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	for (int Row = 0; Row < LookCount; ++Row)
	{
		Looks[Row]->SetMaterial(0, BaseMaterial.Object);
	}
}

void ASimValleyActor::BeginPlay()
{
	Super::BeginPlay();

	SimWorld = MakeUnique<FWorld>(1);
	const SimWorldKit::FTestValley Valley = SimWorldKit::BuildTestValley(*SimWorld);
	SimWorldKit::PlantMore(*SimWorld, Valley, 9);

	const int Starters[] = { 0, 1, 2, 3, 4, 0 };
	SimPlay::LayFirstEggs(*SimWorld, Valley.Cradle, SimWorld->GetArea(Valley.Cradle).Setup.Centre, Starters, UE_ARRAY_COUNT(Starters));

	Session = MakeUnique<FPlaySession>(*SimWorld);

	for (int Row = 0; Row < LookCount; ++Row)
	{
		UMaterialInstanceDynamic* DynamicMat = Looks[Row]->CreateDynamicMaterialInstance(0);
		DynamicMat->SetVectorParameterValue(TEXT("Color"), Table[Row].Colour);
	}

	DrawGround();
}

void ASimValleyActor::DrawGround()
{
	const int AreaCount = SimWorld->GetAreaCount();
	for (int AreaIndex = 0; AreaIndex < AreaCount; ++AreaIndex)
	{
		const FArea& Area = SimWorld->GetArea(AreaIndex);
		FVector CentreUnreal = ToUnreal(Area.Setup.Centre, Table[Ground].Height);
		FVector Scale(2.0 * Area.Setup.HalfSize.X - 0.2,
					  2.0 * Area.Setup.HalfSize.Y - 0.2,
					  Table[Ground].Size.Z);

		Looks[Ground]->AddInstance(FTransform(FRotator::ZeroRotator, CentreUnreal, Scale), true);
	}
}

void ASimValleyActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!Session)
	{
		return;
	}

	Session->Advance(DeltaSeconds);
	DrawThings();

	SecondsPlayed += DeltaSeconds;
	SecondsToLogLine -= DeltaSeconds;
	if (SecondsToLogLine <= 0.0)
	{
		SecondsToLogLine = 10.0;
		UE_LOG(LogSimValley, Display, TEXT("%.2f hours, %d living, %d eggs"),
			SimWorld->GetSeconds() / 3600.0,
			SimWorld->GetLivingCreatureCount(),
			SimWorld->GetEggCount());
	}

	if (FParse::Param(FCommandLine::Get(), TEXT("SimShot")))
	{
		if (!bShotAsked && SecondsPlayed >= 150.0)
		{
			FScreenshotRequest::RequestScreenshot(false);
			bShotAsked = true;
		}
		else if (bShotAsked && !bExitAsked && SecondsPlayed >= 152.0)
		{
			FPlatformMisc::RequestExit(false);
			bExitAsked = true;
		}
	}
}

void ASimValleyActor::DrawThings()
{
	for (int Row = Body; Row < LookCount; ++Row)
	{
		Looks[Row]->ClearInstances();
	}

	const int CreatureCount = SimWorld->GetCreatureCount();
	for (int Index = 0; Index < CreatureCount; ++Index)
	{
		const FWorldCreature& Creature = SimWorld->GetCreatureAt(Index);
		FPlaySpot Spot;
		if (!Session->GetCreaturePose(Creature.Id, Spot))
		{
			continue;
		}

		double Size = Creature.Creature.GetGenes().Body.Size;
		bool bLyingDown = Creature.Creature.IsSleeping() || Creature.Creature.IsDead();
		const double Flatten = bLyingDown ? 0.5 : 1.0;
		FVector BodyPlaceUnreal = ToUnreal(Spot.Position, Table[Body].Height * Size * Flatten);
		FRotator BodyRotation(0.0f, FMath::RadiansToDegrees(Spot.Facing), 0.0f);

		// Add body
		Looks[Body]->AddInstance(FTransform(BodyRotation, BodyPlaceUnreal, FVector(Table[Body].Size.X * Size, Table[Body].Size.Y * Size, Table[Body].Size.Z * Size * Flatten)), true);

		// Add nose
		double NoseDistance = 0.3 * Size;
		FVec2 NosePlace(Spot.Position.X + FMath::Cos(Spot.Facing) * NoseDistance,
			Spot.Position.Y + FMath::Sin(Spot.Facing) * NoseDistance);
		FVector NosePlaceUnreal = ToUnreal(NosePlace, Table[Nose].Height * Size);
		FRotator NoseRotation(-90.0f, FMath::RadiansToDegrees(Spot.Facing), 0.0f);

		Looks[Nose]->AddInstance(FTransform(NoseRotation, NosePlaceUnreal, Table[Nose].Size * Size), true);
	}

	const int ObjectCount = SimWorld->GetObjectCount();
	for (int Index = 0; Index < ObjectCount; ++Index)
	{
		const FWorldObject& Object = SimWorld->GetObjectAt(Index);
		if (Object.bRemoved)
		{
			continue;
		}

		FPlaySpot Spot;
		if (!Session->GetObjectPose(Object.Id, Spot))
		{
			continue;
		}

		EObjectKind Kind = SimWorld->GetObjectType(Object.Type).Kind;
		int Row = OtherLook;
		switch (Kind)
		{
			case EObjectKind::Egg:     Row = EggLook; break;
			case EObjectKind::Food:    Row = FoodLook; break;
			case EObjectKind::Fruit:   Row = FoodLook; break;
			case EObjectKind::Plant:   Row = PlantLook; break;
			case EObjectKind::Toy:     Row = ToyLook; break;
			case EObjectKind::Bed:     Row = BedLook; break;
			case EObjectKind::Hazard:  Row = HazardLook; break;
			default: break;
		}

		FVector PlaceUnreal = ToUnreal(Spot.Position, Table[Row].Height);
		Looks[Row]->AddInstance(FTransform(FRotator(0.0f, FMath::RadiansToDegrees(Spot.Facing), 0.0f), PlaceUnreal, Table[Row].Size), true);
	}
}

void ASimValleyActor::EndPlay(const EEndPlayReason::Type Reason)
{
	Session.Reset();
	SimWorld.Reset();
	Super::EndPlay(Reason);
}

FVector ASimValleyActor::ToUnreal(FVec2 Place, double HeightMetres)
{
	return FVector(Place.X * 100.0, Place.Y * 100.0, HeightMetres * 100.0);
}

FVec2 ASimValleyActor::ToSim(const FVector& Place)
{
	return FVec2{ Place.X / 100.0, Place.Y / 100.0 };
}
