#include "SimWembitActor.h"
#include "SimValleyActor.h"
#include "Animation/AnimSequence.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"

DEFINE_LOG_CATEGORY_STATIC(LogSimWembit, Log, All);

namespace
{
	constexpr double ModelMetres = 0.42;      // How tall the model was made.
	constexpr double MetresAtSizeOne = 0.70;  // How tall a wembit with a size of 1 is, as the plain shape was.
	constexpr double ModelYaw = -90.0;        // The model looks along Y, and the game along X.
	constexpr double WalkMetresPerSecond = 0.11; // What the model's feet cover at its own height.
	constexpr double FastestWalk = 3.0;       // Faster than this the legs blur, so the feet slide a little instead.
	constexpr double StartWalking = 0.10;     // Metres per second. Apart, or it would flicker between the two.
	constexpr double StopWalking = 0.04;
	constexpr double LyingRoll = 80.0;        // On its side.
	constexpr double LyingLift = 0.12;        // Metres at a size of 1, so that it lies on the ground and not in it.

	template <typename T>
	T* LoadQuietly(const TCHAR* Path)
	{
		return LoadObject<T>(nullptr, Path, FStringView(), LOAD_NoWarn | LOAD_Quiet);
	}
}

ASimWembitActor::ASimWembitActor()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ASimWembitActor::SetValley(ASimValleyActor* InValley)
{
	Valley = InValley;
	Mesh = LoadQuietly<USkeletalMesh>(TEXT("/Game/Wembit/SK_Wembit.SK_Wembit"));
	Idle = LoadQuietly<UAnimSequence>(TEXT("/Game/Wembit/Animations/A_Wembit_Idle.A_Wembit_Idle"));
	Walk = LoadQuietly<UAnimSequence>(TEXT("/Game/Wembit/Animations/A_Wembit_Walk.A_Wembit_Walk"));
	Blink = LoadQuietly<UAnimSequence>(TEXT("/Game/Wembit/Animations/A_Wembit_Blink.A_Wembit_Blink"));

	const bool bReady = Valley && Mesh && Idle && Walk && Blink;
	SetActorTickEnabled(bReady);
	if (!bReady)
	{
		UE_LOG(LogSimWembit, Display, TEXT("The wembit model is not in Content/Wembit, so wembits are plain shapes"));
		return;
	}
	Valley->HidePlainWembits();
	AddTickPrerequisiteActor(Valley); // The valley steps the world first.
}

USkeletalMeshComponent* ASimWembitActor::AddModel()
{
	USkeletalMeshComponent* Model = NewObject<USkeletalMeshComponent>(this);
	Model->SetupAttachment(RootComponent);
	Model->SetMobility(EComponentMobility::Movable);
	Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Model->SetSkeletalMeshAsset(Mesh);
	Model->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	Model->bEnableUpdateRateOptimizations = true; // Far away it moves in fewer frames.
	Model->RegisterComponent();
	return Model;
}

void ASimWembitActor::ShowMoves(FShownWembit& Wembit, int Id, bool bLying, double Scale)
{
	Wembit.bWalking = !bLying && Wembit.Speed > (Wembit.bWalking ? StopWalking : StartWalking);
	UAnimSequence* Wanted = bLying ? Blink : Wembit.bWalking ? Walk : Idle;
	if (Wembit.Playing != Wanted)
	{
		Wembit.Playing = Wanted;
		Wembit.Model->PlayAnimation(Wanted, true);
		if (bLying)
		{
			// Held halfway through a blink, with its eyes shut.
			Wembit.Model->SetPlayRate(0.0f);
			Wembit.Model->SetPosition(0.5f * Wanted->GetPlayLength(), false);
		}
		else
		{
			// Each starts somewhere else, or they would all move as one.
			Wembit.Model->SetPlayRate(1.0f);
			Wembit.Model->SetPosition(static_cast<float>(FMath::Fmod(Id * 0.618, 1.0)) * Wanted->GetPlayLength(), false);
		}
	}
	if (Wembit.bWalking)
	{
		Wembit.Model->SetPlayRate(static_cast<float>(FMath::Clamp(Wembit.Speed / (WalkMetresPerSecond * Scale), 0.5, FastestWalk)));
	}
}

void ASimWembitActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const FWorld* World = Valley->GetSimWorld();
	const FPlaySession* Session = Valley->GetSession();
	const bool bOtherWorld = WorldsShown != Valley->GetWorldsShown();
	WorldsShown = Valley->GetWorldsShown();

	for (TPair<int32, FShownWembit>& Each : Shown)
	{
		Each.Value.bSeen = false;
	}

	const int Count = World && Session && !bOtherWorld ? World->GetCreatureCount() : 0;
	for (int Index = 0; Index < Count; ++Index)
	{
		const FWorldCreature& Creature = World->GetCreatureAt(Index);
		FPlaySpot Spot;
		if (!Session->GetCreaturePose(Creature.Id, Spot))
		{
			continue;
		}

		const double Size = Creature.Creature.GetGenes().Body.Size;
		const double Scale = Size * MetresAtSizeOne / ModelMetres;
		const bool bLying = Creature.Creature.IsSleeping() || Creature.Creature.IsDead();
		const FVector Place = ASimValleyActor::ToUnrealOnFloor(*World, Spot.Area, Spot.Position, bLying ? LyingLift * Size : 0.0);

		FShownWembit& Wembit = Shown.FindOrAdd(Creature.Id);
		if (!Wembit.Model)
		{
			Wembit.Model = AddModel();
			Wembit.LastPlace = Place;
		}
		Wembit.bSeen = true;

		if (DeltaSeconds > 0.0f)
		{
			// Carried or put elsewhere is not walking.
			const double Now = FVector::Dist2D(Place, Wembit.LastPlace) / 100.0 / DeltaSeconds;
			Wembit.Speed = FMath::FInterpTo(Wembit.Speed, Now > 10.0 ? 0.0 : Now, static_cast<double>(DeltaSeconds), 10.0);
		}
		Wembit.LastPlace = Place;

		// Lying down turns it about the way it faces, before the model's own turn.
		const FQuat Turn = FRotator(0.0, ASimValleyActor::ToYaw(Spot.Facing), 0.0).Quaternion()
			* FRotator(0.0, 0.0, bLying ? LyingRoll : 0.0).Quaternion()
			* FRotator(0.0, ModelYaw, 0.0).Quaternion();
		Wembit.Model->SetWorldTransform(FTransform(Turn, Place, FVector(Scale)));
		ShowMoves(Wembit, Creature.Id, bLying, Scale);
	}

	for (auto It = Shown.CreateIterator(); It; ++It)
	{
		if (!It.Value().bSeen)
		{
			if (It.Value().Model)
			{
				It.Value().Model->DestroyComponent();
			}
			It.RemoveCurrent();
		}
	}
}
