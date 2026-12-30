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
	constexpr double MovesFrom = 0.05;        // Metres per second.
	constexpr double ShortStep = 0.030;       // Half a step in metres, creeping and flat out, at the model's own size.
	constexpr double FarStep = 0.058;
	constexpr double ScamperFrom = 0.25;      // Metres per second at the model's own size.
	constexpr double ScamperAt = 0.9;
	constexpr double TurnFastest = 420.0;     // Degrees per second.
	constexpr double FeetApart = 0.05;        // Metres from its middle, for turning on the spot.
	constexpr double FurthestLook = 65.0;     // Degrees to either side.
	constexpr double ThrowSeconds = 0.45;     // In the air, after a Snaggle ran into it.
	constexpr double DazedSeconds = 1.3;      // Until it stands as before.
	constexpr double ThrowHeight = 0.28;      // Metres.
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

	// In the order of EWembitMood.
	static const TCHAR* const Names[] = { TEXT("Idle"), TEXT("Happy"), TEXT("Sleepy"), TEXT("Hungry"), TEXT("Bored"), TEXT("Sad"), TEXT("Scared"), TEXT("Cross"), TEXT("Blink") };
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int>(EWembitMood::Count), "One animation for each mood");
	bool bReady = Valley && Mesh;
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

bool ASimWembitActor::FindWhatItLooksAt(const FWorldCreature& Creature, FVector& Out) const
{
	const int Focus = Creature.Creature.GetFocusKind();
	if (Focus < 0 || Focus >= SimTypes::ObjectKindCount || Creature.Creature.IsSleeping() || Creature.Creature.IsDead())
	{
		return false;
	}
	const FSensedKind& Thing = Creature.Sensed[static_cast<std::size_t>(Focus)];
	if (Thing.Nearness <= 0.0 || Thing.bSmellOnly)
	{
		return false;
	}
	// The face of another wembit or of a Snaggle, the hand, or a thing on the floor.
	const double Height = Thing.bHand ? 0.5 : Focus == static_cast<int>(EObjectKind::Critter) ? 0.65 : Thing.CreatureId != SimWorld::NoCreature ? 0.35 : 0.1;
	Out = ASimValleyActor::ToUnrealOnFloor(*Valley->GetSimWorld(), Creature.Area, Thing.Position, Height);
	return true;
}

void ASimWembitActor::ShowMoves(FShownWembit& Wembit, const FWorldCreature& Creature, EWembitMood Mood, double Scale, double Seconds)
{
	USimWembitAnim* Anim = Cast<USimWembitAnim>(Wembit.Model->GetAnimInstance());
	if (!Anim)
	{
		return;
	}
	const double Own = FMath::Fmod(Creature.Id * 0.618, 1.0); // Each starts somewhere else, or they would all move as one.

	const bool bLying = Mood == EWembitMood::Asleep;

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

	Anim->Advance(Seconds);

	// The feet go by the ground covered. Faster means longer steps, and then a hop from foot to foot.
	FWembitPose& Pose = Anim->Pose;
	const bool bInAir = Wembit.ThrownSeconds < ThrowSeconds;
	const double OwnSpeed = Wembit.Speed / Scale;
	Pose.Move = FMath::FInterpTo(Pose.Move, !bLying && !bInAir && Wembit.Speed > MovesFrom ? 1.0 : 0.0, Seconds, 11.0);
	Pose.Scamper = FMath::FInterpTo(Pose.Scamper, FMath::SmoothStep(ScamperFrom, ScamperAt, OwnSpeed), Seconds, 9.0);
	Pose.HalfStep = FMath::Lerp(ShortStep, FarStep, FMath::Clamp(OwnSpeed / ScamperAt, 0.0, 1.0));
	Pose.Round += OwnSpeed * Seconds / USimWembitAnim::MetresPerRound(Pose.HalfStep, Pose.Scamper);

	double Left = 0.0;
	double Down = 0.0;
	FVector At;
	if (FindWhatItLooksAt(Creature, At))
	{
		const FVector Way = At - Wembit.LastPlace;
		if (Way.Size2D() > 5.0)
		{
			Left = -FMath::FindDeltaAngleDegrees(Wembit.Yaw, FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)));
			Down = FMath::RadiansToDegrees(FMath::Atan2(27.0 * Scale - Way.Z, FMath::Max(Way.Size2D(), 20.0)));
		}
		// Not over its own shoulder.
		if (FMath::Abs(Left) > 120.0)
		{
			Left = 0.0;
			Down = 0.0;
		}
	}
	Pose.LookLeft = FMath::FInterpTo(Pose.LookLeft, FMath::Clamp(Left, -FurthestLook, FurthestLook), Seconds, 7.0);
	Pose.LookDown = FMath::FInterpTo(Pose.LookDown, FMath::Clamp(Down, -30.0, 28.0), Seconds, 7.0);

	Pose.Trail = FMath::FInterpTo(Pose.Trail, FMath::Clamp(0.09 * Wembit.TurnSpeed, -28.0, 28.0), Seconds, 7.0);
	const double Fall = bInAir ? 26.0 * FMath::Cos(UE_DOUBLE_PI * (1.0 + Wembit.ThrownSeconds / ThrowSeconds)) : 0.0;
	Pose.Flop = FMath::FInterpTo(Pose.Flop, Fall, Seconds, 10.0);
	Pose.Thrown = Wembit.ThrownSeconds >= DazedSeconds ? 0.0
		: FMath::SmoothStep(0.0, 0.12, Wembit.ThrownSeconds) * (1.0 - FMath::SmoothStep(ThrowSeconds + 0.3, DazedSeconds, Wembit.ThrownSeconds));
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
			Wembit.Yaw = ASimValleyActor::ToYaw(Spot.Facing);
			Wembit.HurtUntil = Creature.HurtUntilStep[static_cast<std::size_t>(EObjectKind::Critter)];
		}
		Wembit.bSeen = true;
		Wembit.Lying = FMath::Clamp(Wembit.Lying + (bLying ? DeltaSeconds : -DeltaSeconds) / LieDownSeconds, 0.0, 1.0);
		const double Lying = FMath::SmoothStep(0.0, 1.0, Wembit.Lying);
		FVector Place = ASimValleyActor::ToUnrealOnFloor(*World, Spot.Area, Spot.Position, Lying * LyingLift * Size);

		// A Snaggle's charge puts it elsewhere at once. On screen it flies there.
		const int64 HurtUntil = Creature.HurtUntilStep[static_cast<std::size_t>(EObjectKind::Critter)];
		if (HurtUntil > Wembit.HurtUntil)
		{
			Wembit.ThrownFrom = Wembit.LastPlace;
			Wembit.ThrownSeconds = 0.0;
		}
		Wembit.HurtUntil = HurtUntil;
		Wembit.ThrownSeconds += DeltaSeconds;
		if (Wembit.ThrownSeconds < ThrowSeconds)
		{
			const double Way = Wembit.ThrownSeconds / ThrowSeconds;
			Place = FMath::Lerp(Wembit.ThrownFrom, Place, Way);
			Place.Z += 100.0 * ThrowHeight * FMath::Sin(UE_DOUBLE_PI * Way);
		}

		if (DeltaSeconds > 0.0f)
		{
			const double Most = TurnFastest * DeltaSeconds;
			const double Left = FMath::FindDeltaAngleDegrees(Wembit.Yaw, ASimValleyActor::ToYaw(Spot.Facing));
			const double Turned = bLying ? 0.0 : FMath::Clamp(Left * FMath::Min(1.0, 12.0 * DeltaSeconds), -Most, Most);
			Wembit.Yaw = FRotator::NormalizeAxis(Wembit.Yaw + Turned);
			Wembit.TurnSpeed = FMath::FInterpTo(Wembit.TurnSpeed, Turned / DeltaSeconds, static_cast<double>(DeltaSeconds), 12.0);
			// Carried or put elsewhere is not walking.
			const double Walked = FVector::Dist2D(Place, Wembit.LastPlace) / 100.0;
			const double Now = FMath::Max(Walked, FMath::DegreesToRadians(FMath::Abs(Turned)) * FeetApart * Scale) / DeltaSeconds;
			Wembit.Speed = FMath::FInterpTo(Wembit.Speed, Now > 10.0 ? 0.0 : Now, static_cast<double>(DeltaSeconds), 16.0);
		}
		Wembit.LastPlace = Place;

		// Lying down turns it about the way it faces, before the model's own turn.
		const FQuat Turn = FRotator(0.0, Wembit.Yaw, 0.0).Quaternion()
			* FRotator(0.0, 0.0, Lying * LyingRoll).Quaternion()
			* FRotator(0.0, ModelYaw, 0.0).Quaternion();
		const double Breath = Creature.Creature.IsSleeping() && !Creature.Creature.IsDead() ? BreathSwell * FMath::Sin(UE_DOUBLE_TWO_PI * (GetWorld()->GetTimeSeconds() / BreathSeconds + Creature.Id * 0.618)) : 0.0;
		Wembit.Model->SetWorldTransform(FTransform(Turn, Place, FVector(Scale * (1.0 + Breath))));
		ShowMoves(Wembit, Creature, MoodOf(Creature, World->GetStepCount()), Scale, DeltaSeconds);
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
