#include "SimValleyActor.h"
#include "SimOpenValley.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogSimValley, Log, All);

namespace
{
	enum ELook { Ground, WildGround, CottageFloor, Body, Nose, EggLook, FoodLook, PlantLook, ToyLook, BedLook, HazardLook, OtherLook, GadgetLook, CaseLook, HandLook, PointLook, FurLook, SnoutLook, DarkLook, TuskLook, LookCount };
	enum EShape { Cube, Sphere, Cone, Cylinder, ShapeCount };

	struct FLook
	{
		EShape Shape;
		FLinearColor Colour;
		FVector Size;
		double Height;
	};

	ELook LookOf(EObjectKind Kind)
	{
		switch (Kind)
		{
			case EObjectKind::Egg:     return EggLook;
			case EObjectKind::Food:    return FoodLook;
			case EObjectKind::Fruit:   return FoodLook;
			case EObjectKind::Plant:   return PlantLook;
			case EObjectKind::Toy:     return ToyLook;
			case EObjectKind::Bed:     return BedLook;
			case EObjectKind::Hazard:  return HazardLook;
			case EObjectKind::Gadget:  return GadgetLook;
			case EObjectKind::Switch:  return CaseLook;
			default:                   return OtherLook;
		}
	}

	const FLook Table[LookCount] =
	{
		{ Cube,     FLinearColor(0.16f, 0.24f, 0.10f), FVector(1.0, 1.0, 0.1), -0.05 },
		{ Cube,     FLinearColor(0.09f, 0.15f, 0.06f), FVector(4000.0, 4000.0, 0.1), -0.10 },
		{ Cube,     FLinearColor(0.30f, 0.19f, 0.10f), FVector(1.0, 1.0, 0.1), -0.05 },
		{ Sphere,   FLinearColor(0.80f, 0.70f, 0.50f), FVector(0.55, 0.45, 0.70), 0.35 },
		{ Cone,     FLinearColor(0.45f, 0.25f, 0.12f), FVector(0.15, 0.15, 0.25), 0.45 },
		{ Sphere,   FLinearColor(0.90f, 0.88f, 0.80f), FVector(0.30, 0.30, 0.40), 0.20 },
		{ Sphere,   FLinearColor(0.85f, 0.20f, 0.08f), FVector(0.18, 0.18, 0.18), 0.10 },
		{ Cylinder, FLinearColor(0.08f, 0.35f, 0.08f), FVector(0.30, 0.30, 1.20), 0.60 },
		{ Cube,     FLinearColor(0.10f, 0.30f, 0.85f), FVector(0.30, 0.30, 0.30), 0.15 },
		{ Cylinder, FLinearColor(0.45f, 0.32f, 0.55f), FVector(1.20, 1.20, 0.15), 0.08 },
		{ Cone,     FLinearColor(0.90f, 0.10f, 0.10f), FVector(0.60, 0.60, 0.60), 0.30 },
		{ Cube,     FLinearColor(0.45f, 0.50f, 0.50f), FVector(0.60, 0.60, 0.80), 0.40 },
		{ Cylinder, FLinearColor(0.05f, 0.75f, 0.80f), FVector(0.35, 0.35, 0.12), 0.06 },
		{ Cube,     FLinearColor(0.03f, 0.40f, 0.45f), FVector(0.70, 0.70, 0.60), 0.30 },
		{ Sphere,   FLinearColor(1.0f, 0.95f, 0.80f), FVector(0.35, 0.25, 0.15), 0.90 },
		{ Cone,     FLinearColor(1.0f, 0.95f, 0.80f), FVector(0.10, 0.10, 0.30), 0.70 },
		// The parts of a Snaggle. DrawSnaggle says how big each is and where.
		{ Sphere,   FLinearColor(0.22f, 0.09f, 0.035f), FVector(1.0, 1.0, 1.0), 0.0 },
		{ Sphere,   FLinearColor(0.60f, 0.38f, 0.22f), FVector(1.0, 1.0, 1.0), 0.0 },
		{ Sphere,   FLinearColor(0.015f, 0.01f, 0.01f), FVector(1.0, 1.0, 1.0), 0.0 },
		{ Cone,     FLinearColor(0.85f, 0.78f, 0.60f), FVector(1.0, 1.0, 1.0), 0.0 }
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

	bShotRun = FParse::Param(FCommandLine::Get(), TEXT("SimShot"));
	const FString Folder = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Worlds"));
	Shelf = MakeUnique<FWorldShelf>(std::string(TCHAR_TO_UTF8(*Folder)));

	for (int Row = 0; Row < LookCount; ++Row)
	{
		UMaterialInstanceDynamic* DynamicMat = Looks[Row]->CreateDynamicMaterialInstance(0);
		DynamicMat->SetVectorParameterValue(TEXT("Color"), Table[Row].Colour);
	}

	// The newest world that can be opened, or else a new one.
	if (!bShotRun)
	{
		const std::vector<FWorldCard> Worlds = Shelf->List();
		for (int Index = static_cast<int>(Worlds.size()) - 1; Index >= 0 && !SimWorld; --Index)
		{
			if (!Worlds[Index].bBroken)
			{
				OpenWorld(Worlds[Index].Id);
			}
		}
	}
	if (!SimWorld)
	{
		StartNewWorld(FFirstEggs());
	}
}

TUniquePtr<FWorld> ASimValleyActor::MakeNewWorld(const FFirstEggs& Eggs) const
{
	TUniquePtr<FWorld> NewWorld = MakeUnique<FWorld>(bShotRun ? 1u : FMath::Rand32());
	const SimOpenValley::FOpenValley Open = SimOpenValley::Build(*NewWorld);
	const SimWorldKit::FTestValley& Valley = Open.Places;
	SimOpenValley::AddSnaggle(*NewWorld, Open);

	SimPlay::LayFirstEggs(*NewWorld, Valley.Cradle, NewWorld->GetArea(Valley.Cradle).Setup.Centre, Eggs.GetStarters(), FFirstEggs::EggCount);

	SimWorldKit::PlaceTools(*NewWorld, Valley, SimWorldKit::AddToolTypes(*NewWorld));

	return MoveTemp(NewWorld);
}

void ASimValleyActor::PutInPlay(TUniquePtr<FWorld> NewWorld, int NewId)
{
	Session.Reset(); // It points at the old world.
	ThingYaws.Reset();
	SimWorld = MoveTemp(NewWorld);
	Session = MakeUnique<FPlaySession>(*SimWorld);
	WorldId = NewId;
	++WorldsShown;
	DrawGround();
}

bool ASimValleyActor::OpenWorld(int Id)
{
	if (SimWorld && Id == WorldId)
	{
		return true;
	}
	if (SimWorld && !SaveNow())
	{
		return false;
	}

	TUniquePtr<FWorld> Opened = MakeUnique<FWorld>();
	if (Shelf->Load(Id, *Opened) != EShelfResult::Ok)
	{
		return false;
	}

	PutInPlay(MoveTemp(Opened), Id);
	return true;
}

bool ASimValleyActor::StartNewWorld(const FFirstEggs& Eggs)
{
	if (SimWorld && !SaveNow())
	{
		return false;
	}

	PutInPlay(MakeNewWorld(Eggs), 0);
	SaveNow(); // Puts it on the shelf.
	return true;
}

bool ASimValleyActor::SaveNow()
{
	if (bShotRun || !SimWorld || !Session || !Shelf)
	{
		return true;
	}

	EShelfResult Result = EShelfResult::Ok;
	if (WorldId == 0)
	{
		Result = Shelf->Add(std::string(), *SimWorld, WorldId);
	}
	else
	{
		Result = Shelf->Save(WorldId, *SimWorld);
	}
	Session->NoteSaved(); // Whatever the answer, or a full disk would make it try in every frame.

	bSaveFailed = Result != EShelfResult::Ok;
	if (bSaveFailed)
	{
		UE_LOG(LogSimValley, Warning, TEXT("World %d could not be saved, reason %d"), WorldId, static_cast<int>(Result));
	}
	return !bSaveFailed;
}

void ASimValleyActor::DrawGround()
{
	for (int Row = Ground; Row < Body; ++Row)
	{
		Looks[Row]->ClearInstances();
	}

	// Beyond the places, and a little lower. Nobody walks there.
	Looks[WildGround]->AddInstance(FTransform(FRotator::ZeroRotator, ToUnreal(FVec2(), Table[WildGround].Height), Table[WildGround].Size), true);

	const int AreaCount = SimWorld->GetAreaCount();
	for (int AreaIndex = 0; AreaIndex < AreaCount; ++AreaIndex)
	{
		const FArea& Area = SimWorld->GetArea(AreaIndex);
		if (Area.Setup.FloorHeight > 0.0)
		{
			continue; // Planks, which the tree house draws.
		}
		FVector CentreUnreal = ToUnreal(Area.Setup.Centre, Table[Ground].Height);
		// Meadows run on into each other. A cottage floor stands a little apart.
		const bool bCottage = SimOpenValley::IsCottage(*SimWorld, AreaIndex);
		const double Gap = bCottage ? 0.2 : 0.0;
		FVector Scale(2.0 * Area.Setup.HalfSize.X - Gap,
					  2.0 * Area.Setup.HalfSize.Y - Gap,
					  Table[Ground].Size.Z);

		Looks[bCottage ? CottageFloor : Ground]->AddInstance(FTransform(FRotator::ZeroRotator, CentreUnreal, Scale), true);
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

	if (bShotRun)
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

	if (Session->IsSaveDue())
	{
		SaveNow();
	}
}

void ASimValleyActor::DrawThings()
{
	for (int Row = Body; Row < LookCount; ++Row)
	{
		Looks[Row]->ClearInstances();
	}

	const int CreatureCount = bPlainWembits ? SimWorld->GetCreatureCount() : 0;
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
		FVector BodyPlaceUnreal = ToUnrealOnFloor(*SimWorld, Spot.Area, Spot.Position, Table[Body].Height * Size * Flatten);
		FRotator BodyRotation(0.0f, ToYaw(Spot.Facing), 0.0f);

		// Add body
		Looks[Body]->AddInstance(FTransform(BodyRotation, BodyPlaceUnreal, FVector(Table[Body].Size.X * Size, Table[Body].Size.Y * Size, Table[Body].Size.Z * Size * Flatten)), true);

		// Add nose
		double NoseDistance = 0.3 * Size;
		FVec2 NosePlace(Spot.Position.X + FMath::Cos(Spot.Facing) * NoseDistance,
			Spot.Position.Y + FMath::Sin(Spot.Facing) * NoseDistance);
		FVector NosePlaceUnreal = ToUnrealOnFloor(*SimWorld, Spot.Area, NosePlace, Table[Nose].Height * Size);
		FRotator NoseRotation(-90.0f, ToYaw(Spot.Facing), 0.0f);

		Looks[Nose]->AddInstance(FTransform(NoseRotation, NosePlaceUnreal, Table[Nose].Size * Size), true);
	}

	for (int Id = 0; bPlainSnaggles && Id < SimWorld->GetSnaggleCount(); ++Id)
	{
		DrawSnaggle(Id);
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

		const ELook Row = LookOf(SimWorld->GetObjectType(Object.Type).Kind);
		if (Row == FoodLook || Row == PlantLook || Row == ToyLook)
		{
			continue; // The growth actor draws these.
		}
		if (Row == EggLook && !bPlainEggs)
		{
			continue;
		}

		FVector PlaceUnreal = ToUnrealOnFloor(*SimWorld, Spot.Area, Spot.Position, Table[Row].Height + CarriedHeight(*SimWorld, Object));
		FVector Hugged;
		if (Object.CarriedById != SimWorld::NoCreature && FindInPaws(Object.Id, Hugged) == Object.CarriedById)
		{
			PlaceUnreal = Hugged; // Where it was held in the last frame. The wembits move after this.
		}
		Looks[Row]->AddInstance(FTransform(FRotator(0.0f, ToYaw(Spot.Facing), 0.0f), PlaceUnreal, Table[Row].Size), true);
	}

	const FWorldHand& Hand = SimWorld->GetHand();
	if (Hand.bPresent)
	{
		// A hand that points hovers over the thing, or a tall one would hide it.
		double Lift = 0.0;
		if (const FWorldObject* Shown = SimWorld->FindObject(Hand.PointingAtObjectId))
		{
			const FLook& Look = Table[LookOf(SimWorld->GetObjectType(Shown->Type).Kind)];
			const double Top = Look.Height + Look.Size.Z / 2.0;
			const double Tip = Table[PointLook].Height - Table[PointLook].Size.Z / 2.0;
			Lift = FMath::Max(0.0, Top + 0.05 - Tip);
		}

		Looks[HandLook]->AddInstance(FTransform(FRotator::ZeroRotator, ToUnrealOnFloor(*SimWorld, Hand.Area, Hand.Position, Table[HandLook].Height + Lift), Table[HandLook].Size), true);

		const bool bPointing = Hand.PointingAtObjectId != SimWorld::NoObject || Hand.PointingAtCreatureId != SimWorld::NoCreature;
		if (bPointing)
		{
			// Tip down.
			const FRotator TipDown(180.0, 0.0, 0.0);
			Looks[PointLook]->AddInstance(FTransform(TipDown, ToUnrealOnFloor(*SimWorld, Hand.Area, Hand.Position, Table[PointLook].Height + Lift), Table[PointLook].Size), true);
		}
	}
}

void ASimValleyActor::DrawSnaggle(int Id)
{
	FPlaySpot Spot;
	if (!Session->GetSnagglePose(Id, Spot))
	{
		return;
	}
	const FSnaggle& Snaggle = SimWorld->GetSnaggleAt(Id);
	const double Time = GetWorld()->GetTimeSeconds();
	const bool bAsleep = Snaggle.Doing == ESnaggleDoing::Sleeping;
	const bool bWarning = Snaggle.Doing == ESnaggleDoing::Warning;
	const bool bCharging = Snaggle.Doing == ESnaggleDoing::Charging;

	// Asleep it lies low and breathes. When it warns it bristles, shakes and stamps.
	const double Puff = bWarning || bCharging ? 1.12 : bAsleep ? 1.0 + 0.02 * FMath::Sin(UE_DOUBLE_TWO_PI * Time / 4.0) : 1.0;
	const double Sink = bAsleep ? 0.24 : 0.0;
	const double Nod = bAsleep ? 0.22 : Snaggle.Doing == ESnaggleDoing::Eating ? 0.22 + 0.04 * FMath::Sin(Time * 9.0) : bWarning ? 0.1 : bCharging ? 0.2 : 0.0;
	const double Shake = bWarning ? 1.5 * FMath::Sin(Time * 40.0) : 0.0;

	const FQuat Turn = FRotator(0.0, ToYaw(Spot.Facing) + Shake, 0.0).Quaternion();
	const FVector Ground = ToUnrealOnFloor(*SimWorld, Spot.Area, Spot.Position, 0.0);
	// Metres from the middle of it, on the ground: ahead, to its right, up.
	const auto Part = [&](ELook Row, const FVector& Where, const FVector& Size, double Pitch = 0.0)
	{
		Looks[Row]->AddInstance(FTransform(Turn * FRotator(Pitch, 0.0, 0.0).Quaternion(), Ground + Turn.RotateVector(Where * 100.0), Size), true);
	};

	Part(FurLook, FVector(-0.12, 0.0, 0.62 - Sink), FVector(1.45, 0.92, 0.86) * Puff);   // Back and rump.
	Part(FurLook, FVector(0.30, 0.0, 0.70 - Sink), FVector(0.85, 0.88, 0.84) * Puff);    // Shoulders.
	Part(FurLook, FVector(0.72, 0.0, 0.62 - Sink - Nod), FVector(0.58, 0.62, 0.56));     // Head.
	Part(SnoutLook, FVector(0.97, 0.0, 0.54 - Sink - Nod), FVector(0.30, 0.34, 0.26));
	Part(DarkLook, FVector(1.10, 0.0, 0.59 - Sink - Nod), FVector(0.12, 0.15, 0.11));    // Nose.
	for (const double Side : { -1.0, 1.0 })
	{
		Part(FurLook, FVector(0.62, 0.25 * Side, 0.88 - Sink - Nod), FVector(0.12, 0.18, 0.18));   // Ear.
		Part(TuskLook, FVector(1.02, 0.17 * Side, 0.52 - Sink - Nod), FVector(0.07, 0.07, 0.20));
		if (!bAsleep)
		{
			Part(DarkLook, FVector(0.955, 0.14 * Side, 0.72 - Nod), FVector(0.07, 0.09, 0.10));    // Eye.
		}
		Part(FurLook, FVector(0.95, 0.14 * Side, 0.785 - Sink - Nod), FVector(0.10, 0.17, 0.05));  // Brow.

		for (const double End : { -1.0, 1.0 })
		{
			// Legs cross over: the near front one goes with the far back one.
			const double Swing = Snaggle.bWalkedLastStep ? FMath::Sin(Snaggle.MetresWalked * 7.0 + (Side * End > 0.0 ? 0.0 : UE_DOUBLE_PI)) : 0.0;
			const double Stamp = bWarning && End > 0.0 && Side > 0.0 ? 0.14 * FMath::Max(0.0, FMath::Sin(Time * 8.0)) : 0.0;
			const double Lift = 0.05 * FMath::Max(0.0, Swing) + Stamp;
			Part(FurLook, FVector(0.42 * End - 0.05 + 0.12 * Swing, 0.27 * Side, 0.20 + Lift), FVector(0.30, 0.28, 0.46));
		}
	}
}

void ASimValleyActor::EndPlay(const EEndPlayReason::Type Reason)
{
	SaveNow();
	Session.Reset();
	SimWorld.Reset();
	Super::EndPlay(Reason);
}

FVector ASimValleyActor::ToUnreal(FVec2 Place, double HeightMetres)
{
	return FVector(Place.X * 100.0, -Place.Y * 100.0, HeightMetres * 100.0);
}

void ASimValleyActor::SetSnaggleYaw(int Id, double Yaw, const FVector& Behind)
{
	if (!SnaggleYaws.IsValidIndex(Id))
	{
		SnaggleYaws.SetNumZeroed(Id + 1);
		SnagglesBehind.SetNumZeroed(Id + 1);
	}
	SnaggleYaws[Id] = Yaw;
	SnagglesBehind[Id] = Behind;
}

bool ASimValleyActor::HoldInPaws(int ObjectId, int CreatureId, const FVector& Middle)
{
	return InPaws.FindOrAdd(ObjectId, TPair<int, FVector>(CreatureId, Middle)).Key == CreatureId;
}

bool ASimValleyActor::FindShownThing(int ObjectId, FVector& Out) const
{
	const FVector* Found = ShownThings.Find(ObjectId);
	Out = Found ? *Found : FVector::ZeroVector;
	return Found != nullptr;
}

void ASimValleyActor::MoveInPaws(int ObjectId, int CreatureId, const FVector& Middle)
{
	if (TPair<int, FVector>* Found = InPaws.Find(ObjectId); Found && Found->Key == CreatureId)
	{
		Found->Value = Middle;
	}
}

int ASimValleyActor::FindInPaws(int ObjectId, FVector& OutMiddle) const
{
	const TPair<int, FVector>* Found = InPaws.Find(ObjectId);
	if (!Found)
	{
		return SimWorld::NoCreature;
	}
	OutMiddle = Found->Value;
	return Found->Key;
}

bool ASimValleyActor::FindInMouth(const FWorldObject& Object, FVector& Out) const
{
	constexpr double MouthMetres = 0.88; // From its middle, as in the world.
	for (int Id = 0; Id < SimWorld->GetSnaggleCount() && Id < SnaggleYaws.Num(); ++Id)
	{
		const FSnaggle& Snaggle = SimWorld->GetSnaggleAt(Id);
		FPlaySpot Spot;
		if (Snaggle.HasInMouth(Object.Id) && Session->GetSnagglePose(Id, Spot))
		{
			Out = ToUnrealOnFloor(*SimWorld, Spot.Area, Spot.Position, CarriedHeight(*SimWorld, Object)) + SnagglesBehind[Id] + FRotator(0.0, SnaggleYaws[Id], 0.0).Vector() * MouthMetres * 100.0;
			return true;
		}
	}
	return false;
}

bool ASimValleyActor::FindBox(const FWorldObject& Object, const FPlaySpot& Spot, FBox3& Out) const
{
	const ELook Row = LookOf(SimWorld->GetObjectType(Object.Type).Kind);
	if (Row != OtherLook && Row != CaseLook && Row != GadgetLook)
	{
		return false;
	}
	Out.Middle = ToUnrealOnFloor(*SimWorld, Spot.Area, Spot.Position, Table[Row].Height);
	Out.Half = 50.0 * Table[Row].Size;
	Out.Turn = FRotator(0.0, ToYaw(Spot.Facing), 0.0).Quaternion();
	return true;
}

double ASimValleyActor::FindBedUnder(const FVector& Place, double FloorMetres, double Reach, FVector* OutMiddle) const
{
	const UInstancedStaticMeshComponent* Beds = Looks[BedLook];
	const FLook& Look = Table[BedLook];
	const double Edge = 0.5 * Look.Size.X;
	double Up = 0.0;
	for (int32 Index = 0; Index < Beds->GetInstanceCount(); ++Index)
	{
		FTransform Bed;
		Beds->GetInstanceTransform(Index, Bed, true);
		const double Bottom = Bed.GetLocation().Z / 100.0 - Look.Height;
		const double Far = FVector::Dist2D(Bed.GetLocation(), Place) / 100.0;
		if (Far < Edge + Reach && FMath::Abs(Bottom - FloorMetres) < 0.3)
		{
			if (OutMiddle)
			{
				*OutMiddle = Bed.GetLocation();
			}
			Up = FMath::Max(Up, (Look.Height + 0.5 * Look.Size.Z) * (1.0 - FMath::SmoothStep(Edge - 0.3 * Reach, Edge + Reach, Far)));
		}
	}
	return Up;
}

double ASimValleyActor::CarriedHeight(const FWorld& World, const FWorldObject& Object)
{
	constexpr double HeadTop = 0.62; // Metres, at a size of 1.
	constexpr double SnaggleMouth = 0.24;
	for (int Id = 0; Id < World.GetSnaggleCount(); ++Id)
	{
		const FSnaggle& Snaggle = World.GetSnaggleAt(Id);
		if (Snaggle.HasInMouth(Object.Id))
		{
			return SnaggleMouth;
		}
	}
	const FWorldCreature* Carrier = Object.CarriedById != SimWorld::NoCreature ? World.FindCreature(Object.CarriedById) : nullptr;
	const bool bUp = Carrier && !Carrier->Creature.IsSleeping() && !Carrier->Creature.IsDead();
	return bUp ? HeadTop * Carrier->Creature.GetGenes().Body.Size : 0.0;
}

FVector ASimValleyActor::ToUnrealOnFloor(const FWorld& World, int Area, FVec2 Place, double HeightMetres)
{
	return ToUnreal(Place, World.GetFloorHeight(Area, Place) + HeightMetres);
}

bool ASimValleyActor::FindFloor(const FWorld& World, const FVector& Start, const FVector& Direction, double HeightMetres, FVec2& Out)
{
	const FVec2 From = ToSim(Start);
	const FVec2 Going = ToSim(Direction);
	bool bFound = false;
	double Nearest = 0.0;
	for (int Area = 0; Area < World.GetAreaCount(); ++Area)
	{
		const FAreaSetup& Setup = World.GetArea(Area).Setup;
		// How far above the plane the line starts, and how fast it comes down to it.
		const double Above = Start.Z / 100.0 - HeightMetres - Setup.FloorHeight - (From.X - Setup.Centre.X) * Setup.RiseEast - (From.Y - Setup.Centre.Y) * Setup.RiseNorth;
		const double Sinking = Going.X * Setup.RiseEast + Going.Y * Setup.RiseNorth - Direction.Z / 100.0;
		if (Above <= 0.0 || Sinking <= UE_DOUBLE_SMALL_NUMBER)
		{
			continue; // A floor is not seen from below.
		}
		const double Along = Above / Sinking;
		const FVec2 Place{ From.X + Going.X * Along, From.Y + Going.Y * Along };
		if (FMath::Abs(Place.X - Setup.Centre.X) <= Setup.HalfSize.X && FMath::Abs(Place.Y - Setup.Centre.Y) <= Setup.HalfSize.Y && (!bFound || Along < Nearest))
		{
			bFound = true;
			Nearest = Along;
			Out = Place;
		}
	}
	return bFound;
}

FVec2 ASimValleyActor::ToSim(const FVector& Place)
{
	return FVec2{ Place.X / 100.0, -Place.Y / 100.0 };
}

double ASimValleyActor::ToYaw(double Facing)
{
	return -FMath::RadiansToDegrees(Facing);
}
