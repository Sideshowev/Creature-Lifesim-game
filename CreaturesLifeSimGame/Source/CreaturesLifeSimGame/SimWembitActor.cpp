#include "SimWembitActor.h"
#include "SimValleyActor.h"
#include "SimWembitAnim.h"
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
	constexpr double FastestWalk = 3.5;       // Faster than this the legs blur, so the feet slide a little instead.
	constexpr double StartWalking = 0.10;     // Metres per second. Apart, or it would flicker between the two.
	constexpr double StopWalking = 0.04;
	constexpr double LieDownSeconds = 0.6;
	constexpr double BreathSeconds = 3.5;     // One breath of a sleeper.
	constexpr double BreathSwell = 0.02;
	constexpr double FeltFrom = 0.4;          // A drive this strong shows. From 0.5 on a wembit speaks of it as well.
	constexpr int64 TouchSteps = 8 * 20;      // How long a scratch or a slap shows: 8 seconds of 20 steps.
	constexpr double ShortestMood = 3.0;      // Seconds.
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
	Walk = LoadQuietly<UAnimSequence>(TEXT("/Game/Wembit/Animations/A_Wembit_Walk.A_Wembit_Walk"));

	// In the order of EWembitMood.
	static const TCHAR* const Names[] = { TEXT("Idle"), TEXT("Happy"), TEXT("Sleepy"), TEXT("Hungry"), TEXT("Bored"), TEXT("Sad"), TEXT("Scared"), TEXT("Cross"), TEXT("Blink") };
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int>(EWembitMood::Count), "One animation for each mood");
	bool bReady = Valley && Mesh && Walk;
	Stands.Reset();
	for (const TCHAR* Name : Names)
	{
		Stands.Add(LoadQuietly<UAnimSequence>(*FString::Printf(TEXT("/Game/Wembit/Animations/A_Wembit_%s.A_Wembit_%s"), Name, Name)));
		bReady = bReady && Stands.Last();
	}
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
	Model->SetAnimInstanceClass(USimWembitAnim::StaticClass());
	Model->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	Model->bEnableUpdateRateOptimizations = true; // Far away it moves in fewer frames.
	Model->RegisterComponent();
	return Model;
}

EWembitMood ASimWembitActor::MoodOf(const FWorldCreature& Creature, int64 Step)
{
	if (Creature.Creature.IsSleeping() || Creature.Creature.IsDead())
	{
		return EWembitMood::Asleep;
	}

	const FChemistry& Body = Creature.Creature.GetChemistry();
	if (Body.GetDrive(EDrive::Fear) >= FeltFrom)
	{
		return EWembitMood::Scared;
	}
	if (Step - Creature.HandTouchedAtStep < TouchSteps)
	{
		return Creature.bLastTouchWasSlap ? EWembitMood::Cross : EWembitMood::Happy;
	}

	// The strongest need shows, once it is strong enough to speak of.
	const struct { EDrive Drive; EWembitMood Mood; } Needs[] =
	{
		{ EDrive::Pain, EWembitMood::Sad },
		{ EDrive::Hunger, EWembitMood::Hungry },
		{ EDrive::Tiredness, EWembitMood::Sleepy },
		{ EDrive::Boredom, EWembitMood::Bored },
	};
	EWembitMood Mood = EWembitMood::Calm;
	double Strongest = FeltFrom;
	for (const auto& Need : Needs)
	{
		if (Body.GetDrive(Need.Drive) > Strongest)
		{
			Strongest = Body.GetDrive(Need.Drive);
			Mood = Need.Mood;
		}
	}
	return Mood;
}

void ASimWembitActor::ShowMoves(FShownWembit& Wembit, int Id, EWembitMood Mood, double Scale, double Seconds)
{
	USimWembitAnim* Anim = Cast<USimWembitAnim>(Wembit.Model->GetAnimInstance());
	if (!Anim)
	{
		return;
	}
	const double Own = FMath::Fmod(Id * 0.618, 1.0); // Each starts somewhere else, or they would all move as one.
	if (Wembit.Mood == EWembitMood::Count)
	{
		Anim->SetWalk(Walk, Own * Walk->GetPlayLength());
	}

	const bool bLying = Mood == EWembitMood::Asleep;
	Wembit.bWalking = !bLying && Wembit.Speed > (Wembit.bWalking ? StopWalking : StartWalking);

	// Waking, falling asleep and fright show at once. The rest does not flicker.
	Wembit.MoodSeconds += Seconds;
	const bool bAtOnce = bLying || Wembit.Mood == EWembitMood::Asleep || Mood == EWembitMood::Scared || Wembit.Mood == EWembitMood::Count;
	if (Mood != Wembit.Mood && (bAtOnce || Wembit.MoodSeconds >= ShortestMood))
	{
		// A sleeper is held halfway through a blink, with its eyes shut.
		UAnimSequence* Stand = Stands[static_cast<int32>(Mood)];
		if (Anim->SetStand(Stand, (bLying ? 0.5 : Own) * Stand->GetPlayLength(), bLying ? 0.0 : 1.0))
		{
			Wembit.Mood = Mood;
			Wembit.MoodSeconds = 0.0;
		}
	}

	const double WalkRate = FMath::Clamp(Wembit.Speed / (WalkMetresPerSecond * USimWembitAnim::Stride * Scale), 0.5, FastestWalk);
	Anim->Advance(Seconds, Wembit.bWalking, WalkRate);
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
		FShownWembit& Wembit = Shown.FindOrAdd(Creature.Id);
		if (!Wembit.Model)
		{
			Wembit.Model = AddModel();
			Wembit.LastPlace = ASimValleyActor::ToUnreal(Spot.Position, 0.0);
			Wembit.Lying = bLying ? 1.0 : 0.0;
		}
		Wembit.bSeen = true;
		Wembit.Lying = FMath::Clamp(Wembit.Lying + (bLying ? DeltaSeconds : -DeltaSeconds) / LieDownSeconds, 0.0, 1.0);
		const double Lying = FMath::SmoothStep(0.0, 1.0, Wembit.Lying);
		const FVector Place = ASimValleyActor::ToUnrealOnFloor(*World, Spot.Area, Spot.Position, Lying * LyingLift * Size);

		if (DeltaSeconds > 0.0f)
		{
			// Carried or put elsewhere is not walking.
			const double Now = FVector::Dist2D(Place, Wembit.LastPlace) / 100.0 / DeltaSeconds;
			Wembit.Speed = FMath::FInterpTo(Wembit.Speed, Now > 10.0 ? 0.0 : Now, static_cast<double>(DeltaSeconds), 10.0);
		}
		Wembit.LastPlace = Place;

		// Lying down turns it about the way it faces, before the model's own turn.
		const FQuat Turn = FRotator(0.0, ASimValleyActor::ToYaw(Spot.Facing), 0.0).Quaternion()
			* FRotator(0.0, 0.0, Lying * LyingRoll).Quaternion()
			* FRotator(0.0, ModelYaw, 0.0).Quaternion();
		const double Breath = Creature.Creature.IsSleeping() && !Creature.Creature.IsDead() ? BreathSwell * FMath::Sin(UE_DOUBLE_TWO_PI * (GetWorld()->GetTimeSeconds() / BreathSeconds + Creature.Id * 0.618)) : 0.0;
		Wembit.Model->SetWorldTransform(FTransform(Turn, Place, FVector(Scale * (1.0 + Breath))));
		ShowMoves(Wembit, Creature.Id, MoodOf(Creature, World->GetStepCount()), Scale, DeltaSeconds);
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
