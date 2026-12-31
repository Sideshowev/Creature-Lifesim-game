#include "SimGrowthActor.h"
#include "SimPlay.h"
#include "SimValleyActor.h"
#include "SimWembitActor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Math/RandomStream.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// The parts before Fruit are drawn once for each world, the others in every frame.
	enum EPart { Trunk, Core, LeafLow, LeafMid, LeafHigh, FootStone, Grass, Fruit, OldFruit, Stalk, FruitLeaf, Bun, BunTop, Ball, Band, PartCount };
	enum EPartShape { RoundShape, ConeShape, PostShape, LeafShape };

	struct FPart
	{
		EPartShape Shape;
		FLinearColor Colour;
	};

	const FPart PartTable[PartCount] =
	{
		{ PostShape,  FLinearColor(0.13f, 0.065f, 0.035f) },
		{ RoundShape, FLinearColor(0.035f, 0.075f, 0.03f) },
		{ LeafShape,  FLinearColor(0.04f, 0.10f, 0.045f) },
		{ LeafShape,  FLinearColor(0.10f, 0.19f, 0.05f) },
		{ LeafShape,  FLinearColor(0.23f, 0.31f, 0.08f) },
		{ RoundShape, FLinearColor(0.16f, 0.16f, 0.17f) },
		{ ConeShape,  FLinearColor(0.17f, 0.26f, 0.06f) },
		{ RoundShape, FLinearColor(0.78f, 0.17f, 0.035f) },
		{ RoundShape, FLinearColor(0.25f, 0.10f, 0.04f) },
		{ PostShape,  FLinearColor(0.10f, 0.05f, 0.025f) },
		{ LeafShape,  FLinearColor(0.10f, 0.19f, 0.05f) },
		{ RoundShape, FLinearColor(0.55f, 0.28f, 0.09f) },
		{ RoundShape, FLinearColor(0.80f, 0.62f, 0.38f) },
		{ RoundShape, FLinearColor(0.80f, 0.70f, 0.50f) },
		{ PostShape,  FLinearColor(0.04f, 0.36f, 0.38f) }
	};

	// A bush, in metres.
	constexpr int LeafCount = 300;
	constexpr int BladeCount = 14;
	constexpr double GoldenTurn = 2.39996;
	constexpr double CrownMiddle = 0.80;
	constexpr double TrunkWide = 0.16;
	const FVector CoreSize(0.94, 0.94, 0.74);
	const FVector CrownHalf(0.55, 0.55, 0.45);

	// Places are measured in metres from Foot, and turned with Turn.
	struct FBase
	{
		FVector Foot = FVector::ZeroVector;   // In Unreal units.
		FQuat Turn = FQuat::Identity;
		double Size = 1.0;

		FTransform Put(const FVector& Place, const FQuat& Lean, const FVector& Across) const
		{
			return FTransform(Turn * Lean, Foot + Turn.RotateVector(Place) * (100.0 * Size), Across * Size);
		}
	};

	constexpr double TipsPerSecond = 7.0;

	// The way the one looks that has this in its paws, or eats it where it lies. None if there is no such one.
	FVector AwayFromEater(const FWorld& World, int ObjectId, int Holder)
	{
		for (int Index = 0; Index < World.GetCreatureCount(); ++Index)
		{
			const FWorldCreature& One = World.GetCreatureAt(Index);
			const int Focus = One.Creature.GetFocusKind();
			const bool bEats = Holder == SimWorld::NoCreature && One.Creature.GetAction() == EAction::Eat && !One.Creature.IsSleeping() && !One.Creature.IsDead() && Focus >= 0 && Focus < SimTypes::ObjectKindCount
				&& One.Sensed[static_cast<std::size_t>(Focus)].bTouching && One.Sensed[static_cast<std::size_t>(Focus)].ObjectId == ObjectId;
			if (One.Id == Holder || bEats)
			{
				return FRotator(bEats ? 22.0 : 0.0, ASimValleyActor::ToYaw(One.Facing), 0.0).Vector();
			}
		}
		return FVector::ZeroVector;
	}

	// Bushes differ a little in size. The first number of each plant's own stream.
	double TakePlantSize(FRandomStream& Chance)
	{
		return Chance.FRandRange(0.9f, 1.1f);
	}

	// A shallow round dome one metre across, seen from both sides.
	UStaticMesh* MakeLeafMesh(UObject* Outer, UMaterialInterface* Material)
	{
		FMeshDescription Description;
		FStaticMeshAttributes Attributes(Description);
		Attributes.Register();
		TVertexAttributesRef<FVector3f> Places = Attributes.GetVertexPositions();
		TVertexInstanceAttributesRef<FVector3f> Normals = Attributes.GetVertexInstanceNormals();
		const FPolygonGroupID Group = Description.CreatePolygonGroup();
		Attributes.GetPolygonGroupMaterialSlotNames()[Group] = TEXT("Leaf");

		constexpr int Sides = 12;
		const FVertexID Middle = Description.CreateVertex();
		Places[Middle] = FVector3f(0.0f, 0.0f, 12.0f);
		FVertexID Rim[Sides];
		for (int Side = 0; Side < Sides; ++Side)
		{
			const float Angle = UE_TWO_PI * Side / Sides;
			Rim[Side] = Description.CreateVertex();
			Places[Rim[Side]] = FVector3f(50.0f * FMath::Cos(Angle), 50.0f * FMath::Sin(Angle), 0.0f);
		}

		const auto AddFace = [&](FVertexID A, FVertexID B, FVertexID C, float Up)
		{
			const FVertexID Points[3] = { A, B, C };
			FVertexInstanceID Corners[3];
			for (int Corner = 0; Corner < 3; ++Corner)
			{
				Corners[Corner] = Description.CreateVertexInstance(Points[Corner]);
				const FVector3f Place = Places[Points[Corner]];
				Normals[Corners[Corner]] = FVector3f(Place.X * 0.01f, Place.Y * 0.01f, 1.0f).GetSafeNormal() * Up;
			}
			Description.CreateTriangle(Group, Corners);
		};
		for (int Side = 0; Side < Sides; ++Side)
		{
			const FVertexID Here = Rim[Side];
			const FVertexID Next = Rim[(Side + 1) % Sides];
			AddFace(Middle, Next, Here, 1.0f);    // From above.
			AddFace(Middle, Here, Next, -1.0f);   // From below.
		}

		UStaticMesh* Mesh = NewObject<UStaticMesh>(Outer);
		Mesh->GetStaticMaterials().Add_GetRef(FStaticMaterial(Material, TEXT("Leaf"))).UVChannelData = FMeshUVChannelInfo(1.0f); // Only the editor works this out by itself.
		UStaticMesh::FBuildMeshDescriptionsParams Params;
		Params.bFastBuild = true;
		Params.bMarkPackageDirty = false;
		Params.bCommitMeshDescription = false;
		Mesh->BuildFromMeshDescriptions({ &Description }, Params);
		return Mesh;
	}
}

ASimGrowthActor::ASimGrowthActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork; // After the valley has moved on.
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> RoundMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeMesh(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PostMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BaseMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	// The leaf is made in BeginPlay.
	UStaticMesh* Shapes[] = { RoundMesh.Object, ConeMesh.Object, PostMesh.Object, nullptr };

	Parts.SetNum(PartCount);
	for (int Row = 0; Row < PartCount; ++Row)
	{
		const FString Name = TEXT("Part") + FString::FromInt(Row);
		Parts[Row] = CreateDefaultSubobject<UInstancedStaticMeshComponent>(*Name);
		Parts[Row]->SetupAttachment(RootComponent);
		Parts[Row]->SetMobility(EComponentMobility::Movable);
		Parts[Row]->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Parts[Row]->SetStaticMesh(Shapes[PartTable[Row].Shape]);
		Parts[Row]->SetMaterial(0, BaseMaterial.Object);

		// Thousands of leaves are dear to shadow. The core stands in for them.
		if (PartTable[Row].Shape == LeafShape || Row == Grass || Row == Stalk)
		{
			Parts[Row]->SetCastShadow(false);
			Parts[Row]->bAffectDistanceFieldLighting = false;
			Parts[Row]->bAffectDynamicIndirectLighting = false;
		}
	}
}

void ASimGrowthActor::BeginPlay()
{
	Super::BeginPlay();

	LeafMesh = MakeLeafMesh(this, Parts[LeafMid]->GetMaterial(0));
	for (int Row = 0; Row < PartCount; ++Row)
	{
		if (PartTable[Row].Shape == LeafShape)
		{
			Parts[Row]->SetStaticMesh(LeafMesh);
		}
		UMaterialInstanceDynamic* Paint = Parts[Row]->CreateDynamicMaterialInstance(0);
		Paint->SetVectorParameterValue(TEXT("Color"), PartTable[Row].Colour);
	}
}

ASimGrowthActor::FPlantShape ASimGrowthActor::FindShape(const FWorld& World, const FWorldObject& Plant)
{
	// The same random numbers in the same order as in BuildPlants.
	FRandomStream Chance(Plant.Id);
	const double Size = TakePlantSize(Chance);
	FPlantShape Shape;
	Shape.Stones = FQuat(FVector::UpVector, Chance.FRandRange(0.0f, UE_TWO_PI)).GetAxisX();
	Shape.Middle = ASimValleyActor::ToUnrealOnFloor(World, Plant.Area, Plant.Position, CrownMiddle * Size);
	Shape.Leaves = 100.0 * Size * FVector2D(CrownHalf.X, CrownHalf.Z);
	Shape.Core = 50.0 * Size * FVector2D(CoreSize.X, CoreSize.Z);
	Shape.Trunk = 50.0 * Size * TrunkWide;
	return Shape;
}

void ASimGrowthActor::BuildPlants(const FWorld& World)
{
	TArray<FTransform> Placed[PartCount];

	for (int Index = 0; Index < World.GetObjectCount(); ++Index)
	{
		const FWorldObject& Object = World.GetObjectAt(Index);
		if (Object.bRemoved || World.GetObjectType(Object.Type).Kind != EObjectKind::Plant)
		{
			continue;
		}

		FRandomStream Chance(Object.Id);
		FBase Bush;
		Bush.Size = TakePlantSize(Chance);
		Bush.Foot = ASimValleyActor::ToUnrealOnFloor(World, Object.Area, Object.Position, 0.0);
		Bush.Turn = FQuat(FVector::UpVector, Chance.FRandRange(0.0f, UE_TWO_PI));

		Placed[Trunk].Add(Bush.Put(FVector(0.0, 0.0, 0.25), FQuat::Identity, FVector(TrunkWide, TrunkWide, 0.50)));
		Placed[Core].Add(Bush.Put(FVector(0.0, 0.0, CrownMiddle), FQuat::Identity, CoreSize));

		for (int Leaf = 0; Leaf < LeafCount; ++Leaf)
		{
			// A golden-angle spiral covers a ball evenly.
			const double Z = 1.0 - 2.0 * (Leaf + 0.5) / LeafCount;
			const double Angle = FMath::Fmod(Leaf * GoldenTurn, UE_DOUBLE_TWO_PI);
			const double Around = FMath::Sqrt(1.0 - Z * Z);
			const FVector Out(Around * FMath::Cos(Angle), Around * FMath::Sin(Angle), Z);
			const double Lump = 0.96 + 0.07 * FMath::Sin(5.0 * Angle) * FMath::Cos(4.0 * Z);
			const FVector Place = FVector(0.0, 0.0, CrownMiddle) + Out * CrownHalf * Lump;

			const FVector Facing = (Out / CrownHalf).GetSafeNormal();
			const double TipWay = Chance.FRandRange(0.0f, UE_TWO_PI);
			const double Tip = FMath::DegreesToRadians(Chance.FRandRange(0.0f, 25.0f));
			const FQuat Lean = FQuat::FindBetweenNormals(FVector::UpVector, Facing)
				* FQuat(FVector(FMath::Cos(TipWay), FMath::Sin(TipWay), 0.0), Tip);

			const double Light = Z + Chance.FRandRange(-0.25f, 0.25f);
			const EPart Shade = Light < -0.25 ? LeafLow : Light > 0.35 ? LeafHigh : LeafMid;
			Placed[Shade].Add(Bush.Put(Place, Lean, FVector(Chance.FRandRange(0.13f, 0.19f))));
		}

		for (const double Side : { -1.0, 1.0 })
		{
			Placed[FootStone].Add(Bush.Put(FVector(Side * 0.24, 0.0, 0.05), FQuat::Identity, FVector(0.30, 0.22, 0.20)));
		}

		for (int Blade = 0; Blade < BladeCount; ++Blade)
		{
			const double Angle = (Blade + Chance.FRandRange(-0.4f, 0.4f)) * UE_DOUBLE_TWO_PI / BladeCount;
			const FVector Way(FMath::Cos(Angle), FMath::Sin(Angle), 0.0);
			const double Height = Chance.FRandRange(0.12f, 0.22f);
			// Turning about this axis tips the top outward.
			const FQuat Lean(FVector(-Way.Y, Way.X, 0.0), FMath::DegreesToRadians(Chance.FRandRange(0.0f, 25.0f)));
			const FVector Root = Way * Chance.FRandRange(0.20f, 0.42f);
			Placed[Grass].Add(Bush.Put(Root + Lean.RotateVector(FVector(0.0, 0.0, Height / 2.0)), Lean, FVector(0.035, 0.035, Height)));
		}
	}

	for (int Row = 0; Row < Fruit; ++Row)
	{
		Parts[Row]->ClearInstances();
		Parts[Row]->AddInstances(Placed[Row], false, true);
	}
}

void ASimGrowthActor::DrawLoose(const FWorld& World, double Seconds)
{
	TMap<int, FShownThing> Now;
	TArray<FTransform> Placed[PartCount];

	for (int Index = 0; Index < World.GetObjectCount(); ++Index)
	{
		const FWorldObject& Object = World.GetObjectAt(Index);
		if (Object.bRemoved)
		{
			continue;
		}

		const FObjectType& Type = World.GetObjectType(Object.Type);
		if (Type.Kind == EObjectKind::Plant)
		{
			// The next fruit swells on the side the first camera sees.
			if (Type.BearSeconds > 0.0 && Object.LiveFruit < Type.MaxFruit)
			{
				FRandomStream Chance(Object.Id);
				FBase Bush;
				Bush.Size = TakePlantSize(Chance);
				Bush.Foot = ASimValleyActor::ToUnrealOnFloor(World, Object.Area, Object.Position, 0.0);
				const FVector Out = ASimValleyActor::ToUnreal(FVec2(-0.75, -0.66), 0.0) / 100.0;
				const double Ripe = FMath::Clamp(Object.TimerSeconds / Type.BearSeconds, 0.0, 1.0);
				Placed[Fruit].Add(Bush.Put(Out * 0.57 + FVector(0.0, 0.0, 0.78), FQuat::Identity, FVector(0.06 + 0.12 * Ripe)));
			}
			continue;
		}
		if (Type.Kind != EObjectKind::Fruit && Type.Kind != EObjectKind::Food && Type.Kind != EObjectKind::Toy)
		{
			continue;
		}

		FPlaySpot Spot;
		if (!Valley->GetSession()->GetObjectPose(Object.Id, Spot))
		{
			continue;
		}

		FBase Thing;
		Thing.Foot = ASimValleyActor::ToUnrealOnFloor(World, Spot.Area, Spot.Position, ASimValleyActor::CarriedHeight(World, Object));
		FVector Jaws, Way;
		const bool bInMouth = Valley->FindInMouth(Object, Jaws, Way);
		if (Type.Kind != EObjectKind::Toy && Type.Bites > 0)
		{
			Thing.Size = 0.6 + 0.4 * Object.BitesLeft / Type.Bites;
		}
		int Holder = bInMouth ? FShownThing::InMouth : Object.CarriedById != SimWorld::NoCreature ? Object.CarriedById : FShownThing::Nobody;
		FVector Middle;
		const double Tall = 100.0 * (Type.Kind == EObjectKind::Toy ? 0.16 : Type.Kind == EObjectKind::Fruit ? 0.10 : 0.065) * Thing.Size; // Centimetres, up to its middle.
		if (bInMouth)
		{
			Thing.Foot = Jaws + Way * (0.55 * Tall) - FVector(0.0, 0.0, Tall);
		}
		const int Eater = !bInMouth ? Valley->FindInPaws(Object.Id, Middle) : SimWorld::NoCreature;
		if (Eater != SimWorld::NoCreature)
		{
			Holder = Valley->IsOnGround(Object.Id) ? FShownThing::Nobody : Eater;
			Thing.Foot = Middle - FVector(0.0, 0.0, Tall);
		}
		FShownThing Next = Shown.FindRef(Object.Id);
		const FVector Was = Next.Foot;
		const bool bLay = Next.bShown && Next.Holder == FShownThing::Nobody && Holder == FShownThing::Nobody && !Object.bInHand;
		Thing.Foot = Eater != SimWorld::NoCreature ? Next.Hold(Thing.Foot, Holder) : Next.Move(Thing.Foot, Holder, Seconds, 0.28, !Object.bInHand);
		Valley->NoteShownThing(Object.Id, Thing.Foot + FVector(0.0, 0.0, Tall));
		Thing.Turn = FRotator(0.0, ASimValleyActor::ToYaw(Spot.Facing) + Valley->GetThingYaw(Object.Id), 0.0).Quaternion();
		if (bLay && Type.Kind == EObjectKind::Toy && FVector::Dist(Was, Thing.Foot) < 100.0)
		{
			Next.Roll(Thing.Foot - Was, 16.0, Thing.Turn);
		}
		Now.Add(Object.Id, Next);

		if (Type.Kind == EObjectKind::Fruit)
		{
			// Who holds it or bites into it tips the stalk away from its own face. So it stays, as nothing sets it up again.
			const FVector Away = bInMouth ? Way : AwayFromEater(World, Object.Id, Eater);
			if (!Away.IsNearlyZero() && !Valley->IsOnGround(Object.Id))
			{
				// The leaf hangs down from a held one, and lies to the side of one on the ground.
				const FVector Leaf = bInMouth || Eater != SimWorld::NoCreature ? FVector::DownVector : FVector::CrossProduct(FVector::UpVector, Away);
				const FQuat Lies = FRotationMatrix::MakeFromZX(Away, Leaf).ToQuat();
				Next.Rolled = FMath::QInterpTo(Next.Rolled, Thing.Turn.Inverse() * Lies, Seconds, TipsPerSecond);
				Now.Add(Object.Id, Next);
			}
			const FVector Core(0.0, 0.0, 0.10);
			const auto Tipped = [&Thing, &Next, &Core](const FVector& Place, const FQuat& Lean, const FVector& Across)
			{
				return Thing.Put(Core + Next.Rolled.RotateVector(Place - Core), Next.Rolled * Lean, Across);
			};
			const bool bOld = Type.RotSeconds > 0.0 && Object.AgeSeconds > 0.7 * Type.RotSeconds;
			Placed[bOld ? OldFruit : Fruit].Add(Tipped(Core, FQuat::Identity, FVector(0.20)));
			Placed[Stalk].Add(Tipped(FVector(0.0, 0.0, 0.22), FQuat::Identity, FVector(0.018, 0.018, 0.06)));
			Placed[FruitLeaf].Add(Tipped(FVector(0.05, 0.0, 0.225), FQuat(FVector::RightVector, FMath::DegreesToRadians(30.0)), FVector(0.09)));
		}
		else if (Type.Kind == EObjectKind::Food)
		{
			Placed[Bun].Add(Thing.Put(FVector(0.0, 0.0, 0.06), FQuat::Identity, FVector(0.20, 0.20, 0.12)));
			Placed[BunTop].Add(Thing.Put(FVector(0.0, 0.0, 0.10), FQuat::Identity, FVector(0.15, 0.15, 0.07)));
		}
		else
		{
			const FVector BallMiddle(0.0, 0.0, 0.16);
			const FVector Ring(0.328, 0.328, 0.05);
			Placed[Ball].Add(Thing.Put(BallMiddle, FQuat::Identity, FVector(0.32)));
			Placed[Band].Add(Thing.Put(BallMiddle, Next.Rolled, Ring));
			Placed[Band].Add(Thing.Put(BallMiddle, Next.Rolled * FQuat(FVector::RightVector, UE_DOUBLE_HALF_PI), Ring));
		}
	}

	Shown = MoveTemp(Now);

	for (int Row = Fruit; Row < PartCount; ++Row)
	{
		Parts[Row]->ClearInstances();
		if (!Placed[Row].IsEmpty())
		{
			Parts[Row]->AddInstances(Placed[Row], false, true);
		}
	}
}

void ASimGrowthActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const FWorld* World = Valley ? Valley->GetSimWorld() : nullptr;
	if (!World || !Valley->GetSession())
	{
		return;
	}

	if (BuiltFor != Valley->GetWorldsShown())
	{
		BuildPlants(*World);
		BuiltFor = Valley->GetWorldsShown();
		Shown.Reset();
	}
	if (Wembits)
	{
		Wembits->PlaceWhatIsHeld();
	}
	DrawLoose(*World, DeltaSeconds);
}
