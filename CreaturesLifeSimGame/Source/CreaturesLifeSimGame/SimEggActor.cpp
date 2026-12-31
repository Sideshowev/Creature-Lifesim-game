#include "SimEggActor.h"
#include "SimGenome.h"
#include "SimPlay.h"
#include "SimValleyActor.h"
#include "SimWembitActor.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Math/RandomStream.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	enum EShellPart { ShellOutside, ShellInside, ShellSpot, ShellPartCount };
	const TCHAR* const ShellPartNames[ShellPartCount] = { TEXT("Outside"), TEXT("Inside"), TEXT("Spot") };

	// Metres.
	constexpr double EggTall = 0.40;
	constexpr double EggRound = 0.155;        // From its middle to its side.
	constexpr double EggFatBelow = 0.14;      // Share that it is wider low down, and slimmer above.
	constexpr double ShellThick = 0.007;
	constexpr double CapMiddle = 0.28;        // The cap turns about this height.
	constexpr double CapTipOver = 0.125;      // The height of that middle when the cap lies upside down.

	constexpr double CrackAngle = 1.52;       // From the bottom, in radians.
	constexpr double CrackDepth = 0.10;       // How far its teeth go up and down.
	constexpr int CrackTeeth = 11;
	constexpr int ShellSides = CrackTeeth * 4;
	constexpr int ShellRings = 14;
	constexpr int SpotCount = 36;

	constexpr double BittenSeconds = 0.3;
	constexpr double BittenDeep = 0.07;       // Metres of its thin end that are in the mouth, at full size.
	constexpr double LaidSize = 0.5;          // Share of its full size.
	constexpr double GrowsSeconds = 3000.0;   // The quickest egg takes a little longer than this to hatch.
	constexpr double RocksFrom = 45.0;        // Seconds before it hatches.
	constexpr double CracksFrom = 6.0;
	constexpr double WaitsQuietly = 3.0;      // With no room for one more it calms down again after this.
	constexpr double CapFlies = 0.65;         // Seconds.
	constexpr double ShellStays = 9.0;
	constexpr double ShellGoes = 1.2;
	constexpr double TipSeconds = 0.5;
	constexpr double TipTurn = 62.0;          // Degrees.
	constexpr double TipBack = 0.20;          // Metres that it slides back.
	constexpr double JustHatched = 3.0;       // Seconds of the world's time.

	// It is small when it is laid, and grows with the one inside.
	double GrownShare(double SecondsLeft)
	{
		return FMath::Lerp(LaidSize, 1.0, FMath::SmoothStep(0.0, 1.0, 1.0 - FMath::Clamp((SecondsLeft - RocksFrom) / GrowsSeconds, 0.0, 1.0)));
	}

	// A place on the shell. Along goes from 0 at the bottom to pi at the top.
	FVector OnShell(double Along, double Around, double Inward = 0.0)
	{
		const double Wide = (EggRound - Inward) * FMath::Sin(Along) * (1.0 + EggFatBelow * FMath::Cos(Along));
		return FVector(Wide * FMath::Cos(Around), Wide * FMath::Sin(Around), EggTall * 0.5 - (EggTall * 0.5 - Inward) * FMath::Cos(Along));
	}

	FVector OutOfShell(double Along, double Around)
	{
		const double Little = 0.01;
		const FVector Up = OnShell(Along + Little, Around) - OnShell(Along - Little, Around);
		const FVector Side(-FMath::Sin(Around), FMath::Cos(Around), 0.0);
		return FVector::CrossProduct(Side, Up).GetSafeNormal();
	}

	double CrackAt(double Around)
	{
		const double Tooth = FMath::Frac(Around / UE_DOUBLE_TWO_PI * CrackTeeth);
		const double Uneven = 1.0 + 0.45 * FMath::Sin(3.0 * Around + 0.8);
		return CrackAngle + CrackDepth * Uneven * (1.0 - 4.0 * FMath::Abs(Tooth - 0.5)) * 0.5;
	}

	struct FShellBuilder
	{
		FMeshDescription Description;
		FStaticMeshAttributes Attributes;
		FPolygonGroupID Groups[ShellPartCount];

		FShellBuilder() : Attributes(Description)
		{
			Attributes.Register();
			for (int Part = 0; Part < ShellPartCount; ++Part)
			{
				Groups[Part] = Description.CreatePolygonGroup();
				Attributes.GetPolygonGroupMaterialSlotNames()[Groups[Part]] = ShellPartNames[Part];
			}
		}

		// A triangle that is seen from the side its normals point to. Places in metres.
		void Add(EShellPart Part, const FVector (&Places)[3], const FVector (&Normals)[3])
		{
			const FVector Out = Normals[0] + Normals[1] + Normals[2];
			const FVector Face = FVector::CrossProduct(Places[1] - Places[0], Places[2] - Places[0]);
			if (Face.SizeSquared() < 1.0e-14)
			{
				return; // At a pole.
			}
			const bool bTurn = FVector::DotProduct(Face, Out) > 0.0;
			FVertexInstanceID Corners[3];
			for (int Corner = 0; Corner < 3; ++Corner)
			{
				const int From = bTurn && Corner > 0 ? 3 - Corner : Corner;
				const FVertexID Vertex = Description.CreateVertex();
				Attributes.GetVertexPositions()[Vertex] = FVector3f(Places[From] * 100.0);
				Corners[Corner] = Description.CreateVertexInstance(Vertex);
				Attributes.GetVertexInstanceNormals()[Corners[Corner]] = FVector3f(Normals[From]);
			}
			Description.CreateTriangle(Groups[Part], Corners);
		}

		void AddFour(EShellPart Part, const FVector (&P)[4], const FVector (&N)[4])
		{
			Add(Part, { P[0], P[1], P[2] }, { N[0], N[1], N[2] });
			Add(Part, { P[0], P[2], P[3] }, { N[0], N[2], N[3] });
		}
	};

	UStaticMesh* MakeShell(UObject* Outer, UMaterialInterface* Material, bool bCap)
	{
		FShellBuilder Shell;
		const auto AlongAt = [bCap](int Ring, double Around)
		{
			const double Share = static_cast<double>(Ring) / ShellRings;
			return bCap ? FMath::Lerp(UE_DOUBLE_PI, CrackAt(Around), Share) : CrackAt(Around) * Share;
		};
		for (int Side = 0; Side < ShellSides; ++Side)
		{
			const double A = UE_DOUBLE_TWO_PI * Side / ShellSides;
			const double B = UE_DOUBLE_TWO_PI * (Side + 1) / ShellSides;
			for (int Ring = 0; Ring < ShellRings; ++Ring)
			{
				const double Along[4] = { AlongAt(Ring, A), AlongAt(Ring, B), AlongAt(Ring + 1, B), AlongAt(Ring + 1, A) };
				const double Around[4] = { A, B, B, A };
				FVector Outer4[4], Inner4[4], Out[4], In[4];
				for (int Corner = 0; Corner < 4; ++Corner)
				{
					Outer4[Corner] = OnShell(Along[Corner], Around[Corner]);
					Inner4[Corner] = OnShell(Along[Corner], Around[Corner], ShellThick);
					Out[Corner] = OutOfShell(Along[Corner], Around[Corner]);
					In[Corner] = -Out[Corner];
				}
				Shell.AddFour(ShellOutside, Outer4, Out);
				Shell.AddFour(ShellInside, Inner4, In);
				if (Ring + 1 == ShellRings)
				{
					const FVector Edge = FVector(0.0, 0.0, bCap ? -1.0 : 1.0);
					Shell.AddFour(ShellInside, { Outer4[3], Outer4[2], Inner4[2], Inner4[3] }, { Edge, Edge, Edge, Edge });
				}
			}
		}

		// Spots, evenly spread and none across the crack.
		FRandomStream Chance(7);
		for (int Spot = 0; Spot < SpotCount; ++Spot)
		{
			const double Along = FMath::Acos(1.0 - 2.0 * (Spot + 0.5) / SpotCount);
			const double Around = 2.39996 * Spot + Chance.FRandRange(-0.25, 0.25);
			const double Wide = Chance.FRandRange(0.012, 0.030);
			const bool bAbove = Along > CrackAngle;
			if (bAbove != bCap || FMath::Abs(Along - CrackAngle) * EggTall * 0.5 < Wide + CrackDepth * 0.75 * EggTall * 0.5)
			{
				continue;
			}
			constexpr int SpotSides = 18;
			const double RoundHere = FMath::Max(OnShell(Along, 0.0).X, 0.02);
			const auto Rim = [&](int Corner)
			{
				const double Turn = UE_DOUBLE_TWO_PI * Corner / SpotSides;
				const double Reach = Wide * (1.0 + 0.12 * FMath::Sin(3.0 * Turn + Spot));
				return FVector2D(Along + Reach * FMath::Cos(Turn) / (EggTall * 0.5), Around + Reach * FMath::Sin(Turn) / RoundHere);
			};
			constexpr double Proud = -0.0006; // It lies a hair above the shell.
			for (int Corner = 0; Corner < SpotSides; ++Corner)
			{
				const FVector2D One = Rim(Corner);
				const FVector2D Two = Rim((Corner + 1) % SpotSides);
				const FVector2D Mid(Along, Around);
				// In two rings, as one flat fan would sink into the round shell.
				const FVector2D HalfOne = (One + Mid) * 0.5;
				const FVector2D HalfTwo = (Two + Mid) * 0.5;
				const auto Put = [&](const FVector2D& P, const FVector2D& Q, const FVector2D& R)
				{
					Shell.Add(ShellSpot, { OnShell(P.X, P.Y, Proud), OnShell(Q.X, Q.Y, Proud), OnShell(R.X, R.Y, Proud) },
						{ OutOfShell(P.X, P.Y), OutOfShell(Q.X, Q.Y), OutOfShell(R.X, R.Y) });
				};
				Put(Mid, HalfOne, HalfTwo);
				Put(HalfOne, One, Two);
				Put(HalfOne, Two, HalfTwo);
			}
		}

		UStaticMesh* Mesh = NewObject<UStaticMesh>(Outer);
		for (const TCHAR* Name : ShellPartNames)
		{
			FStaticMaterial& Part = Mesh->GetStaticMaterials().Add_GetRef(FStaticMaterial(Material, Name));
			Part.ImportedMaterialSlotName = Name; // Only the editor has a constructor that takes it.
			Part.UVChannelData = FMeshUVChannelInfo(1.0f);   // And only the editor works this out by itself.
		}
		UStaticMesh::FBuildMeshDescriptionsParams Params;
		Params.bFastBuild = true;
		Params.bMarkPackageDirty = false;
		Params.bCommitMeshDescription = false;
		Mesh->BuildFromMeshDescriptions({ &Shell.Description }, Params);
		return Mesh;
	}

	FLinearColor ShellColor(double Hue, double Richness, double Lightness)
	{
		return FLinearColor(FMath::Frac(Hue) * 360.0, Richness, Lightness).HSVToLinearRGB();
	}
}

ASimEggActor::ASimEggActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork; // Once the hands of the wembits have moved.
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Found(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	BaseMaterial = Found.Object;
}

FVector2D ASimEggActor::GetHalfSize(const FWorld& World, int ObjectId)
{
	double Grown = 1.0;
	for (int Index = 0; Index < World.GetEggCount(); ++Index)
	{
		if (World.GetEggAt(Index).ObjectId == ObjectId)
		{
			Grown = GrownShare(World.GetEggAt(Index).SecondsLeft);
			break;
		}
	}
	return FVector2D(EggRound, 0.5 * EggTall) * 100.0 * Grown;
}

void ASimEggActor::SetValley(ASimValleyActor* InValley)
{
	Valley = InValley;
	SetActorTickEnabled(Valley != nullptr);
	if (Valley)
	{
		CupMesh = MakeShell(this, BaseMaterial, false);
		CapMesh = MakeShell(this, BaseMaterial, true);
		Valley->HidePlainEggs();
		AddTickPrerequisiteActor(Valley); // The valley steps the world first.
	}
}

void ASimEggActor::AddShell(FShownEgg& Egg, const FWorldEgg& Inside)
{
	const FLooksGenes Looks = SimGenome::Express(Inside.Genome, Inside.Sex, ELifeStage::Baby).Looks;
	const FLinearColor Colors[ShellPartCount] =
	{
		ShellColor(Looks.CoatHue, 0.45 * Looks.CoatRichness, FMath::Lerp(Looks.CoatLightness, 0.95, 0.6)),
		FLinearColor(0.80f, 0.76f, 0.66f),
		ShellColor(Looks.MarkingHue, FMath::Max(0.30, Looks.MarkingRichness), 0.72 * Looks.CoatLightness)
	};
	UMaterialInstanceDynamic* Own[ShellPartCount];
	for (int Part = 0; Part < ShellPartCount; ++Part)
	{
		Own[Part] = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		Own[Part]->SetVectorParameterValue(TEXT("Color"), Colors[Part]);
	}
	const auto AddHalf = [&](UStaticMesh* Mesh)
	{
		UStaticMeshComponent* Half = NewObject<UStaticMeshComponent>(this);
		Half->SetupAttachment(RootComponent);
		Half->SetMobility(EComponentMobility::Movable);
		Half->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Half->SetStaticMesh(Mesh);
		for (int Part = 0; Part < ShellPartCount; ++Part)
		{
			Half->SetMaterialByName(ShellPartNames[Part], Own[Part]);
		}
		Half->RegisterComponent();
		return Half;
	};
	Egg.Cup = AddHalf(CupMesh);
	Egg.Cap = AddHalf(CapMesh);
	Egg.Time = FMath::FRandRange(0.0, 10.0);
}

void ASimEggActor::ShowWhole(FShownEgg& Egg, double SecondsLeft, double Seconds)
{
	Egg.Time += Seconds;
	Egg.WaitedSeconds = SecondsLeft > 0.0 ? 0.0 : Egg.WaitedSeconds + Seconds;
	const bool bWaits = Egg.WaitedSeconds > WaitsQuietly;
	const double Soon = bWaits ? 0.15 : 1.0 - FMath::SmoothStep(0.0, RocksFrom, SecondsLeft);
	Egg.Crack = FMath::FInterpTo(Egg.Crack, !bWaits && SecondsLeft < CracksFrom ? 1.0 : 0.0, Seconds, 1.5);

	// It rocks in bouts, that come sooner and grow stronger.
	const double Bout = FMath::Square(FMath::Max(0.0, FMath::Sin(UE_DOUBLE_TWO_PI * Egg.Time / 2.6)));
	const double Rocks = 11.0 * Soon * FMath::Lerp(Bout, 1.0, 0.5 * Egg.Crack);
	const FQuat Turn = FQuat::Slerp(FQuat::Identity, Egg.Lies, FMath::SmoothStep(0.0, 1.0, Egg.Bitten)) * FRotator(0.0, Egg.Yaw, 0.0).Quaternion()
		* FRotator(0.6 * Rocks * FMath::Sin(UE_DOUBLE_TWO_PI * 2.3 * Egg.Time), 0.0, Rocks * FMath::Sin(UE_DOUBLE_TWO_PI * 3.1 * Egg.Time)).Quaternion();
	// It is small when it is laid, and grows with the one inside.
	const double Grown = GrownShare(SecondsLeft);
	Egg.Cup->SetWorldTransform(FTransform(Turn, Egg.Foot, FVector(Grown)));

	// The one inside pushes the cap up.
	const double Push = Egg.Crack * (0.6 + 0.4 * FMath::Sin(UE_DOUBLE_TWO_PI * 3.1 * Egg.Time));
	Egg.Cap->SetWorldTransform(FTransform(Turn * FRotator(0.0, 0.0, 3.5 * Push).Quaternion(), Egg.Foot + Turn.RotateVector(FVector(0.0, 0.0, 1.3 * Push)), FVector(Grown)));
}

bool ASimEggActor::ShowOpen(FShownEgg& Egg, double Seconds) const
{
	Egg.OpenSeconds += Seconds;
	const double Going = 1.0 - FMath::SmoothStep(ShellStays, ShellStays + ShellGoes, Egg.OpenSeconds);
	if (Going <= 0.0)
	{
		return false;
	}
	// An egg can hatch in somebody's arms.
	Egg.Foot.Z = FMath::Max(Egg.Floor, Egg.Foot.Z - 250.0 * Seconds);
	const FQuat Stands = FRotator(0.0, Egg.Yaw, 0.0).Quaternion();

	// Once the hatchling goes, the lower half falls over behind it with its opening toward it.
	FPlaySpot Child;
	if (Egg.Tipped <= 0.0 && Valley->GetSession()->GetCreaturePose(Egg.ChildId, Child))
	{
		const FVector Way = ASimValleyActor::ToUnreal(Child.Position, 0.0) - Egg.Foot;
		Egg.Ahead = Way.Size2D() > 1.5 ? Way.GetSafeNormal2D() : FRotator(0.0, ASimValleyActor::ToYaw(Child.Facing), 0.0).Vector();
		Egg.Tipped = Way.Size2D() > 1.5 ? 0.001 : 0.0;
	}
	else if (Egg.Tipped > 0.0)
	{
		Egg.Tipped = FMath::Min(1.0, Egg.Tipped + Seconds / TipSeconds);
	}
	const double Tip = FMath::SmoothStep(0.0, 1.0, Egg.Tipped);
	const double Lean = FMath::DegreesToRadians(TipTurn * Tip);
	const double Middle0 = EggTall * 0.5;
	const double Rolled = FMath::Sqrt(FMath::Square(Middle0 * FMath::Cos(Lean)) + FMath::Square(1.08 * EggRound * FMath::Sin(Lean))); // How high its middle is then.
	const FQuat Falls = FQuat(FVector::CrossProduct(FVector::UpVector, Egg.Ahead).GetSafeNormal(), Lean) * Stands;
	const FVector CupMiddle = Egg.Foot - Egg.Ahead * (100.0 * TipBack * Tip) + FVector(0.0, 0.0, 100.0 * Rolled * Going);
	Egg.Cup->SetWorldTransform(FTransform(Falls, CupMiddle - Falls.RotateVector(FVector(0.0, 0.0, 100.0 * Middle0 * Going)), FVector(Going)));

	// The cap flies off to its left and lands upside down, still rocking.
	const double Way = FMath::Min(1.0, Egg.OpenSeconds / CapFlies);
	const double Since = FMath::Max(0.0, Egg.OpenSeconds - CapFlies);
	const double Rests = 12.0 * FMath::Exp(-2.2 * Since) * FMath::Sin(UE_DOUBLE_TWO_PI * 1.6 * Since);
	const FQuat Turn = Stands * FRotator(0.0, 0.0, FMath::Lerp(0.0, 168.0, Way) + Rests).Quaternion();
	const double Height = FMath::Lerp(CapMiddle, CapTipOver, Way) * (Way < 1.0 ? 1.0 : Going) + 0.9 * Way * (1.0 - Way);
	const FVector Middle = Egg.Foot + Stands.RotateVector(FVector(6.0, -42.0, 0.0) * Way) + FVector(0.0, 0.0, 100.0 * Height);
	Egg.Cap->SetWorldTransform(FTransform(Turn, Middle - Turn.RotateVector(FVector(0.0, 0.0, 100.0 * CapMiddle * Going)), FVector(Going)));
	return true;
}

void ASimEggActor::TakeAway(FShownEgg& Egg)
{
	for (UStaticMeshComponent* Half : { Egg.Cup.Get(), Egg.Cap.Get() })
	{
		if (Half)
		{
			Half->DestroyComponent();
		}
	}
}

void ASimEggActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const FWorld* World = Valley->GetSimWorld();
	const FPlaySession* Session = Valley->GetSession();
	if (!World || !Session || WorldsShown != Valley->GetWorldsShown())
	{
		WorldsShown = Valley->GetWorldsShown();
		for (TPair<int32, FShownEgg>& Each : Shown)
		{
			TakeAway(Each.Value);
		}
		Shown.Reset();
		return;
	}

	if (Wembits)
	{
		Wembits->PlaceWhatIsHeld();
	}
	for (TPair<int32, FShownEgg>& Each : Shown)
	{
		Each.Value.bSeen = false;
	}
	for (int Index = 0; Index < World->GetEggCount(); ++Index)
	{
		const FWorldEgg& Inside = World->GetEggAt(Index);
		const FWorldObject* Object = World->FindObject(Inside.ObjectId);
		FPlaySpot Spot;
		if (!Object || Object->bRemoved || !Session->GetObjectPose(Inside.ObjectId, Spot))
		{
			continue;
		}
		FShownEgg& Egg = Shown.FindOrAdd(Inside.ObjectId);
		if (!Egg.Cup)
		{
			AddShell(Egg, Inside);
		}
		Egg.bSeen = true;
		Egg.Foot = ASimValleyActor::ToUnrealOnFloor(*World, Spot.Area, Spot.Position, ASimValleyActor::CarriedHeight(*World, *Object));
		FVector Jaws, Way;
		const bool bInMouth = Valley->FindInMouth(*Object, Jaws, Way);
		FVector Hugged;
		const FVector Tall(0.0, 0.0, 50.0 * EggTall * GrownShare(Inside.SecondsLeft)); // Up to its middle.
		Egg.Bitten = FMath::FInterpConstantTo(Egg.Bitten, bInMouth ? 1.0 : 0.0, DeltaSeconds, 1.0 / BittenSeconds);
		if (bInMouth)
		{
			Egg.Lies = FQuat::FindBetweenNormals(FVector::UpVector, -Way);
			Egg.Foot = Jaws + Way * (2.0 * Tall.Z - 100.0 * BittenDeep * GrownShare(Inside.SecondsLeft));
		}
		const int Holder = bInMouth ? SimWorld::NoCreature : Valley->FindInPaws(Object->Id, Hugged);
		Egg.Foot = Holder != SimWorld::NoCreature ? Egg.Moves.Hold(Hugged - Tall, Valley->IsOnGround(Object->Id) ? FShownThing::Nobody : Holder) : Egg.Moves.Move(Egg.Foot, bInMouth ? FShownThing::InMouth : Object->CarriedById != SimWorld::NoCreature ? Object->CarriedById : FShownThing::Nobody, DeltaSeconds, 0.5); // Laid down with care.
		Valley->NoteShownThing(Object->Id, Egg.Foot + FQuat::Slerp(FQuat::Identity, Egg.Lies, FMath::SmoothStep(0.0, 1.0, Egg.Bitten)).RotateVector(Tall));
		Egg.Floor = ASimValleyActor::ToUnrealOnFloor(*World, Spot.Area, Spot.Position, 0.0).Z;
		Egg.Yaw = ASimValleyActor::ToYaw(Spot.Facing) + Valley->GetThingYaw(Object->Id);
		ShowWhole(Egg, Inside.SecondsLeft, DeltaSeconds);
	}

	for (auto It = Shown.CreateIterator(); It; ++It)
	{
		FShownEgg& Egg = It.Value();
		if (Egg.bSeen)
		{
			continue;
		}
		if (Egg.OpenSeconds < 0.0)
		{
			// Gone from the world. Did one just hatch here?
			bool bHatched = false;
			for (int Index = 0; Index < World->GetCreatureCount() && !bHatched; ++Index)
			{
				const FWorldCreature& Creature = World->GetCreatureAt(Index);
				const FLifeRecord* Record = World->FindRecord(Creature.Id);
				bHatched = Record && World->GetSeconds() - Record->HatchedAtSeconds < JustHatched
					&& FVector::Dist2D(ASimValleyActor::ToUnreal(Creature.Position, 0.0), Egg.Foot) < 100.0;
				Egg.ChildId = Creature.Id;
			}
			Egg.OpenSeconds = bHatched ? 0.0 : ShellStays + ShellGoes;
		}
		if (!ShowOpen(Egg, DeltaSeconds))
		{
			TakeAway(Egg);
			It.RemoveCurrent();
		}
	}
}
