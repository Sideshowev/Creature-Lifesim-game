#include "SimSnaggleActor.h"
#include "SimSnaggleAnim.h"
#include "SimValleyActor.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInterface.h"

DEFINE_LOG_CATEGORY_STATIC(LogSimSnaggle, Log, All);

namespace
{
	constexpr double SnaggleModelYaw = -90.0;    // The model looks along Y, and the game along X.
	constexpr double TurnPerSecond = 260.0;      // Degrees.
	constexpr double SnaggleTurnGetsGoing = 12.0;    // The share of that it gains in a second.
	constexpr double SnaggleHeadFirstFrom = 25.0;    // Degrees. For a turn as big as this the head goes first.
	constexpr double SnaggleTurnsFirstFrom = 45.0;   // Degrees. It does not walk off before it has turned this near.
	constexpr double SnaggleBehindMost = 45.0;       // Centimetres.
	constexpr double SnaggleCatchesUp = 45.0;        // Centimetres per second.
	constexpr double SnaggleTurnMetres = 0.45;   // How far from its middle its feet are, for turning on the spot.
	constexpr double SlowStep = 0.10;            // Half a step in metres, creeping and flat out.
	constexpr double LongStep = 0.19;
	constexpr double GallopFrom = 1.5;           // Metres per second.
	constexpr double GallopAt = 2.2;
	constexpr double PawStepsFrom = 3.5;         // Centimetres. Standing, it moves a paw that is farther off than this.
	constexpr double PawTurnsFrom = 14.0;        // Degrees, likewise.
	constexpr double PawFarthest = 25.0;         // Centimetres. As far as a leg can stay behind.
	constexpr double PawStepSeconds = 0.24;
	constexpr double PawJumps = 90.0;            // Centimetres in one frame. It was put somewhere else.
	constexpr double MostLook = 55.0;            // Degrees to either side.
	constexpr double LookMetres = 6.0;
	constexpr double SnaggleBatSeconds = 0.35;
	constexpr double KnowsHandFrom = 0.3;        // Trust. From here on it looks up at the hand.
	constexpr double EyeMetres = 0.6;

	constexpr double SnaggleEnjoySeconds = 2.6;
	constexpr double SnaggleFlinchSeconds = 0.45;
	constexpr double StartledShare = 0.5;        // By a gentle hand that it does not know yet.
	constexpr double SnaggleBiteSeconds = 1.5;   // As long as a bite takes in the simulation.
	constexpr double ShakeSeconds = 1.1;
	constexpr double AsleepShare = 0.6;          // How far a sleeper gives in to a scratch.
	constexpr double PeekSeconds = 2.0;          // It looks who that is, and sleeps on.
	constexpr double DreamEvery = 17.0;
	constexpr double DreamSeconds = 3.2;
	constexpr double SnaggleWaitLeast = 1.0;     // From one small thing it does to the next.
	constexpr double SnaggleWaitMost = 4.5;

	constexpr double MouthSnaps = 0.85;          // How far its mouth opens, as a share.
	constexpr double MouthChews = 0.3;
	constexpr double MouthGrowls = 0.6;
	constexpr double MouthRoars = 0.95;
	constexpr double MouthPants = 0.3;
	constexpr double MouthHoldsEgg = 0.85;
	const FVector SnaggleJawsRest(0.0, 77.0, 33.5); // Between its open jaws, in the model at rest.
	const FVector SnaggleMouthRest(0.0, 0.98, -0.2); // The way out of its mouth.

	double Toward(double Share, bool bOn, double Seconds, double PerSecond)
	{
		return FMath::FInterpTo(Share, bOn ? 1.0 : 0.0, Seconds, PerSecond);
	}
}

ASimSnaggleActor::ASimSnaggleActor()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ASimSnaggleActor::SetValley(ASimValleyActor* InValley)
{
	Valley = InValley;
	Mesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Snaggle/SK_Snaggle/SkeletalMeshes/SK_Snaggle.SK_Snaggle"), FStringView(), LOAD_NoWarn | LOAD_Quiet);
	Coat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Snaggle/M_Snaggle.M_Snaggle"), FStringView(), LOAD_NoWarn | LOAD_Quiet);
	const bool bReady = Valley && Mesh && Coat;
	SetActorTickEnabled(bReady);
	if (!bReady)
	{
		UE_LOG(LogSimSnaggle, Display, TEXT("The Snaggle model is not in Content/Snaggle, so Snaggles are plain shapes"));
		return;
	}
	Valley->HidePlainSnaggles();
	AddTickPrerequisiteActor(Valley); // The valley steps the world first.
}

USkeletalMeshComponent* ASimSnaggleActor::AddModel()
{
	USkeletalMeshComponent* Model = NewObject<USkeletalMeshComponent>(this);
	Model->SetupAttachment(RootComponent);
	Model->SetMobility(EComponentMobility::Movable);
	Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Model->SetSkeletalMeshAsset(Mesh);
	Model->SetMaterial(0, Coat);
	Model->SetAnimInstanceClass(USimSnaggleAnim::StaticClass());
	Model->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	Model->RegisterComponent();
	Model->AddTickPrerequisiteActor(this); // The bones move after it has been told how.
	return Model;
}

bool ASimSnaggleActor::FindWhatItLooksAt(const FSnaggle& Snaggle, FVector& Out) const
{
	const FWorld& World = *Valley->GetSimWorld();
	FPlaySpot Spot;
	const bool bCross = Snaggle.Doing == ESnaggleDoing::Warning || Snaggle.Doing == ESnaggleDoing::Charging;
	if (bCross && Snaggle.TargetId != SimWorld::NoCreature && Valley->GetSession()->GetCreaturePose(Snaggle.TargetId, Spot))
	{
		Out = ASimValleyActor::ToUnreal(Spot.Position, 0.3);
		return true;
	}
	const FWorldObject* Ball = Snaggle.Doing == ESnaggleDoing::Playing ? World.FindObject(Snaggle.FoodId) : nullptr;
	if (Ball)
	{
		Out = ASimValleyActor::ToUnreal(Ball->Position, 0.15);
		return true;
	}
	const FWorldHand& Hand = World.GetHand();
	const bool bAwake = Snaggle.Doing != ESnaggleDoing::Sleeping && Snaggle.Doing != ESnaggleDoing::Eating && Snaggle.Doing != ESnaggleDoing::Leaving;
	if (Hand.bPresent && bAwake && (bCross || Snaggle.Trust >= KnowsHandFrom)
		&& FMath::Square(Hand.Position.X - Snaggle.Position.X) + FMath::Square(Hand.Position.Y - Snaggle.Position.Y) < FMath::Square(LookMetres))
	{
		Out = ASimValleyActor::ToUnreal(Hand.Position, 0.5);
		return true;
	}
	return false;
}

void ASimSnaggleActor::ShowTouches(FShownSnaggle& Shape, const FSnaggle& Snaggle, double Seconds)
{
	USimSnaggleAnim* Anim = Cast<USimSnaggleAnim>(Shape.Model->GetAnimInstance());
	if (!Anim)
	{
		return;
	}
	Shape.ScratchSeconds += Seconds;
	Shape.FlinchSeconds += Seconds;
	if (Snaggle.HandTouchedAtStep > Shape.TouchedAt)
	{
		const bool bLikesIt = !Snaggle.bLastTouchWasSlap && Snaggle.Trust >= KnowsHandFrom;
		(bLikesIt ? Shape.ScratchSeconds : Shape.FlinchSeconds) = 0.0;
		Shape.FlinchShare = Snaggle.bLastTouchWasSlap ? 1.0 : StartledShare;
		Shape.TouchedFrom = ASimValleyActor::ToUnreal(Valley->GetSimWorld()->GetHand().Position, 0.0);
	}
	Shape.TouchedAt = Snaggle.HandTouchedAtStep;

	FSnagglePose& Pose = Anim->Pose;
	const bool bAwake = Snaggle.Doing != ESnaggleDoing::Sleeping;
	const bool bFlinches = bAwake && Shape.FlinchSeconds < SnaggleFlinchSeconds;
	const bool bCalm = Snaggle.Doing != ESnaggleDoing::Warning && Snaggle.Doing != ESnaggleDoing::Charging && Snaggle.Doing != ESnaggleDoing::Leaving
		&& Snaggle.Doing != ESnaggleDoing::Raiding && Snaggle.Doing != ESnaggleDoing::CarryingOff
		&& Snaggle.Doing != ESnaggleDoing::CarryingEgg;
	const bool bEnjoys = bCalm && !bFlinches && Shape.ScratchSeconds < SnaggleEnjoySeconds;
	Pose.Flinch = FMath::FInterpTo(Pose.Flinch, bFlinches ? Shape.FlinchShare : 0.0, Seconds, bFlinches ? 20.0 : 4.0);
	Pose.Enjoy = FMath::FInterpTo(Pose.Enjoy, bEnjoys ? (bAwake ? 1.0 : AsleepShare) : 0.0, Seconds, bAwake ? 5.0 : 3.0);
	if (bFlinches || bEnjoys)
	{
		// Straight above it counts as ahead.
		const FVector Way = Shape.TouchedFrom - Shape.LastPlace;
		const double Turn = Way.Size2D() > 5.0 ? FMath::DegreesToRadians(FMath::FindDeltaAngleDegrees(Shape.Yaw, FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)))) : 0.0;
		Pose.FromFront = FMath::FInterpTo(Pose.FromFront, FMath::Cos(Turn), Seconds, 12.0);
		Pose.FromLeft = FMath::FInterpTo(Pose.FromLeft, -FMath::Sin(Turn), Seconds, 12.0);
	}
}

void ASimSnaggleActor::ShowIdling(FShownSnaggle& Shape, const FSnaggle& Snaggle, double Seconds)
{
	USimSnaggleAnim* Anim = Cast<USimSnaggleAnim>(Shape.Model->GetAnimInstance());
	if (!Anim)
	{
		return;
	}
	FSnagglePose& Pose = Anim->Pose;
	const bool bIdles = Snaggle.Doing == ESnaggleDoing::Resting && Shape.Speed < 0.06 && Pose.Sleep < 0.05 && Shape.WokeSeconds > ShakeSeconds
		&& FMath::Max3(Pose.Enjoy, Pose.Flinch, Pose.Warn) < 0.05;
	Shape.IdleSeconds -= Seconds;
	if (!bIdles)
	{
		Shape.IdleAct = 0;
		Shape.IdleSeconds = FMath::FRandRange(0.4, 0.5 * SnaggleWaitMost);
	}
	else if (Shape.IdleSeconds <= 0.0 && Shape.IdleAct != 0)
	{
		Shape.IdleAct = 0;
		Shape.IdleSeconds = FMath::FRandRange(SnaggleWaitLeast, SnaggleWaitMost);
	}
	else if (Shape.IdleSeconds <= 0.0)
	{
		// It is a wary animal. Mostly it sniffs.
		const double Which = FMath::FRand();
		Shape.IdleAct = Which < 0.32 ? 1 : Which < 0.60 ? 2 : Which < 0.80 ? 3 : Which < 0.90 ? 4 : 5;
		Shape.IdleLasts = Shape.IdleAct == 4 ? 2.2 : Shape.IdleAct == 5 ? ShakeSeconds : FMath::FRandRange(1.8, 3.4);
		Shape.IdleSeconds = Shape.IdleLasts;
		if (Pose.HindScratch < 0.02)
		{
			Pose.ScratchSide = FMath::RandBool() ? 1.0 : -1.0;
		}
	}
	const double PerSecond = bIdles ? 5.0 : 12.0;
	Pose.SniffAir = Toward(Pose.SniffAir, Shape.IdleAct == 1, Seconds, PerSecond);
	Pose.SniffGround = Toward(Pose.SniffGround, Shape.IdleAct == 2, Seconds, PerSecond);
	Pose.HindScratch = Toward(Pose.HindScratch, Shape.IdleAct == 3, Seconds, PerSecond);
	Pose.Bow = Toward(Pose.Bow, Shape.IdleAct == 4, Seconds, PerSecond);
}

void ASimSnaggleActor::ShowMoves(FShownSnaggle& Shape, const FSnaggle& Snaggle, double Seconds)
{
	USimSnaggleAnim* Anim = Cast<USimSnaggleAnim>(Shape.Model->GetAnimInstance());
	if (!Anim)
	{
		return;
	}
	FSnagglePose& Pose = Anim->Pose;
	const bool bAsleep = Snaggle.Doing == ESnaggleDoing::Sleeping;
	Pose.Time += Seconds;
	Pose.Sleep = Toward(Pose.Sleep, bAsleep && Shape.Speed < 0.1, Seconds, Snaggle.Doing == ESnaggleDoing::Leaving ? 7.0 : 1.6); // It lies down where it stops.

	// Now and then it dreams, once it is well asleep and nobody touches it.
	const double Dreams = FMath::Fmod(Pose.Time, DreamEvery) / DreamSeconds;
	Pose.Dream = FMath::FInterpTo(Pose.Dream, bAsleep && Pose.Sleep > 0.95 && Dreams < 1.0 && Pose.Enjoy < 0.05 ? FMath::Sin(UE_DOUBLE_PI * Dreams) : 0.0, Seconds, 8.0);

	// Once it is up again it shakes its coat.
	Shape.WokeSeconds = bAsleep || Pose.Sleep > 0.25 ? (bAsleep || Shape.WokeSeconds < 0.01 ? 0.0 : Shape.WokeSeconds) : Shape.WokeSeconds + Seconds;
	const bool bShakes = !bAsleep && Shape.WokeSeconds < ShakeSeconds && Shape.Speed < 0.1 && Snaggle.Doing != ESnaggleDoing::Warning && Snaggle.Doing != ESnaggleDoing::Charging;
	const double Shaken = bShakes ? Shape.WokeSeconds / ShakeSeconds : Shape.IdleAct == 5 ? FMath::Clamp(Shape.IdleSeconds / Shape.IdleLasts, 0.0, 1.0) : 0.0;
	Pose.Shake = FMath::FInterpTo(Pose.Shake, FMath::Sin(UE_DOUBLE_PI * Shaken), Seconds, 14.0);
	Pose.WarnTime = Snaggle.Doing == ESnaggleDoing::Warning && Pose.Warn < 0.02 ? 0.0 : Pose.WarnTime + Seconds; // It rears up first.
	Pose.Warn = Toward(Pose.Warn, Snaggle.Doing == ESnaggleDoing::Warning, Seconds, 7.0);
	Pose.Eat = Toward(Pose.Eat, Snaggle.Doing == ESnaggleDoing::Eating, Seconds, 4.0);
	Pose.Raid = Toward(Pose.Raid, Snaggle.Doing == ESnaggleDoing::Raiding, Seconds, 7.0);
	Pose.Loot = Toward(Pose.Loot, Snaggle.Doing == ESnaggleDoing::CarryingOff || Snaggle.Doing == ESnaggleDoing::CarryingEgg, Seconds, 6.0);
	Pose.Prowl = Toward(Pose.Prowl, Snaggle.Doing == ESnaggleDoing::Seeking, Seconds, 3.0);
	Pose.Creep = Toward(Pose.Creep, Snaggle.Doing == ESnaggleDoing::SeekingEgg, Seconds, 3.0);
	// Down for a bite, and up to chew it.
	const double Meal = FMath::Frac(Pose.Time / SnaggleBiteSeconds);
	Pose.Bite = Pose.Eat * FMath::SmoothStep(0.0, 0.2, Meal) * (1.0 - FMath::SmoothStep(0.35, 0.55, Meal));
	// Down to an egg, and down again to lay it on the ground.
	Shape.LaidSeconds = Snaggle.Doing == ESnaggleDoing::CarryingEgg ? 0.0 : Shape.LaidSeconds + Seconds;
	if (Snaggle.Doing == ESnaggleDoing::SeekingEgg)
	{
		const double Far = FMath::Sqrt(FMath::Square(Snaggle.Goal.X - Snaggle.Position.X) + FMath::Square(Snaggle.Goal.Y - Snaggle.Position.Y));
		Pose.Bite = 1.0 - FMath::SmoothStep(0.95, 1.5, Far);
	}
	else if (Snaggle.Doing == ESnaggleDoing::Resting && Shape.LaidSeconds < 1.2)
	{
		Pose.Bite = FMath::SmoothStep(0.0, 0.5, Shape.LaidSeconds) * (1.0 - FMath::SmoothStep(0.7, 1.2, Shape.LaidSeconds));
	}
	// It crouches before a ball, and then a paw shoots out.
	const bool bCrouches = Snaggle.Doing == ESnaggleDoing::Playing && Valley->GetSimWorld()->GetStepCount() < Snaggle.NextBiteStep;
	Shape.BattedSeconds = bCrouches ? 0.0 : Shape.BattedSeconds + Seconds;
	Pose.Crouch = Toward(Pose.Crouch, bCrouches, Seconds, 8.0);
	Pose.Bat = Snaggle.Doing == ESnaggleDoing::Playing && Shape.BattedSeconds < SnaggleBatSeconds ? FMath::Sin(UE_DOUBLE_PI * Shape.BattedSeconds / SnaggleBatSeconds) : Toward(Pose.Bat, false, Seconds, 9.0);
	Pose.Charge = Toward(Pose.Charge, Snaggle.Doing == ESnaggleDoing::Charging, Seconds, 9.0);

	// The feet go by the ground covered. Faster means longer steps too, and then a gallop.
	Pose.Move = Toward(Pose.Move, Shape.Speed > 0.06, Seconds, 9.0);
	Pose.Gallop = FMath::FInterpTo(Pose.Gallop, FMath::SmoothStep(GallopFrom, GallopAt, Shape.Speed), Seconds, 8.0);
	Pose.HalfStep = FMath::Lerp(SlowStep, LongStep, FMath::Clamp(Shape.Speed / GallopAt, 0.0, 1.0));
	Pose.Round += Shape.Speed * Seconds / USimSnaggleAnim::MetresPerRound(Pose.HalfStep, Pose.Gallop);

	// It looks at somebody, or about.
	double Left = bAsleep ? 0.0 : 16.0 * FMath::Sin(Pose.Time * 0.43) * FMath::Sin(Pose.Time * 0.19 + 1.0) * (1.0 - Pose.Eat);
	double Down = 0.0;
	FVector At;
	if (FindWhatItLooksAt(Snaggle, At))
	{
		const FVector Way = At - Shape.LastPlace;
		Left = -FMath::FindDeltaAngleDegrees(Shape.Yaw, FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)));
		Down = FMath::RadiansToDegrees(FMath::Atan2(EyeMetres * 100.0 - Way.Z, FMath::Max(Way.Size2D(), 60.0)));
	}
	const bool bHeadFirst = FMath::Abs(Shape.ToTurn) > SnaggleHeadFirstFrom;
	Left = bHeadFirst ? -Shape.ToTurn : Left;
	Left *= 1.0 - 0.8 * Pose.Enjoy; // With its eyes shut it looks at nothing.
	Down *= 1.0 - Pose.Enjoy;
	Pose.LookLeft = FMath::FInterpTo(Pose.LookLeft, FMath::Clamp(Left, -MostLook, MostLook), Seconds, bHeadFirst ? 11.0 : 5.0);
	Pose.LookDown = FMath::FInterpTo(Pose.LookDown, FMath::Clamp(Down, -15.0, 25.0), Seconds, 5.0);

	const double SinceBlink = FMath::Fmod(Pose.Time + 1.7 * FMath::Sin(Pose.Time * 0.1), 4.3);
	const double Blink = SinceBlink < 0.2 ? FMath::Sin(UE_DOUBLE_PI * SinceBlink / 0.2) : 0.0;
	const double Sleepy = 0.45 * FMath::SmoothStep(0.6, 0.9, Snaggle.Tiredness); // Heavy lids before it goes to bed.
	Pose.Lids = FMath::Max(FMath::Max3(FMath::Min(1.0, 1.4 * Pose.Sleep), Blink, Sleepy), FMath::Max3(0.95 * Pose.Enjoy, FMath::Min(1.0, 1.3 * Pose.Flinch), FMath::Max3(Pose.Shake, 0.6 * Pose.HindScratch, 0.95 * Pose.Bow)));
	if (bAsleep && Shape.ScratchSeconds < PeekSeconds)
	{
		Pose.Lids -= 0.3 * FMath::Sin(UE_DOUBLE_PI * Shape.ScratchSeconds / PeekSeconds);
	}
}

void ASimSnaggleActor::ShowMouth(FShownSnaggle& Shape, const FSnaggle& Snaggle, double Seconds)
{
	const USimSnaggleAnim* Anim = Cast<USimSnaggleAnim>(Shape.Model->GetAnimInstance());
	if (!Anim)
	{
		return;
	}
	const FSnagglePose& Pose = Anim->Pose;
	const double Meal = FMath::Frac(Pose.Time / SnaggleBiteSeconds);
	// Open on the way down, shut on the food, and then it chews.
	const double Snaps = FMath::SmoothStep(0.0, 0.12, Meal) * (1.0 - FMath::SmoothStep(0.2, 0.28, Meal));
	const double Chews = Meal > 0.5 ? FMath::Square(FMath::Sin(UE_DOUBLE_PI * 3.0 * (Meal - 0.5) / 0.5)) : 0.0;
	const double Eats = Pose.Eat * FMath::Max(MouthSnaps * Snaps, MouthChews * Chews);
	const double Growls = Pose.Warn * (MouthGrowls + 0.22 * FMath::Sin(Pose.WarnTime * 2.6) + 0.05 * FMath::Sin(Pose.WarnTime * 31.0));
	const double Pants = Pose.Gallop * (MouthPants + 0.12 * FMath::Sin(Pose.Time * 15.0));
	const double Egg = FMath::Max(Pose.Loot, Snaggle.Doing == ESnaggleDoing::Eating ? 0.0 : Pose.Bite); // It holds it by its thin end.
	const double Dreams = 0.16 * Pose.Dream * FMath::Square(FMath::Sin(Pose.Time * 6.0));
	const double Opens = FMath::Max(FMath::Max3(Growls, MouthRoars * Pose.Charge, Eats), FMath::Max3(MouthHoldsEgg * Egg, Pose.Bow, FMath::Max3(Pants, 0.35 * Pose.Flinch, Dreams))); // It yawns when it stretches.
	Shape.Mouth = FMath::FInterpTo(Shape.Mouth, FMath::Clamp(Opens, 0.0, 1.0), Seconds, 16.0);
	Shape.Model->SetMorphTarget(TEXT("mouth_open"), Shape.Mouth > 0.01 ? static_cast<float>(Shape.Mouth) : 0.0f);
}

void ASimSnaggleActor::SayWhereItsJawsAre(int Id, const FShownSnaggle& Shape) const
{
	static const FName Head("head");
	const FReferenceSkeleton& Bones = Mesh->GetRefSkeleton();
	FTransform Rest = FTransform::Identity;
	for (int32 Bone = Bones.FindBoneIndex(Head); Bone != INDEX_NONE; Bone = Bones.GetParentIndex(Bone))
	{
		Rest = Rest * Bones.GetRefBonePose()[Bone];
	}
	// The head as it was a frame ago, on the body as it is now.
	const FTransform Now = Rest.Inverse() * Shape.Model->GetSocketTransform(Head, RTS_Component) * Shape.Model->GetComponentTransform();
	Valley->SetSnaggleMouth(Id, Now.TransformPosition(SnaggleJawsRest), Now.TransformVectorNoScale(SnaggleMouthRest).GetSafeNormal());
}

void ASimSnaggleActor::PlacePaws(FShownSnaggle& Shape, double Seconds)
{
	USimSnaggleAnim* Anim = Cast<USimSnaggleAnim>(Shape.Model->GetAnimInstance());
	if (!Anim || Seconds <= 0.0)
	{
		return;
	}
	FSnagglePose& Pose = Anim->Pose;
	const FTransform& Body = Shape.Model->GetComponentTransform();
	const double Scale = FMath::Max(Body.GetScale3D().Z, 0.01);
	const double HalfStep = 100.0 * Pose.HalfStep * Scale;
	const double Down = 2.0 * Pose.HalfStep / FMath::Max(USimSnaggleAnim::MetresPerRound(Pose.HalfStep, Pose.Gallop), 0.001); // Share of a round.
	const bool bMoves = Shape.Speed > 0.06;
	const FVector Looks = FRotator(0.0, Shape.Yaw, 0.0).Vector();
	for (int32 Leg = 0; Leg < 4; ++Leg)
	{
		FShownPaw& Paw = Shape.Paws[Leg];
		const FVector Rests = USimSnaggleAnim::PawRests(Leg);
		const FVector Home = Body.TransformPosition(Rests + USimSnaggleAnim::PawWants(Pose, Leg));
		if (!Shape.bPawsKnown || FVector::Dist2D(Home, Paw.Home) > PawJumps)
		{
			Paw = FShownPaw();
			Paw.At = Home;
			Paw.Home = Home;
			Paw.Yaw = Shape.Yaw;
		}
		Paw.Speed = FMath::VInterpTo(Paw.Speed, (Home - Paw.Home) / Seconds, Seconds, 14.0);
		Paw.Home = Home;
		const FVector Lead = bMoves ? Paw.Speed * (HalfStep / FMath::Max3(100.0 * Shape.Speed, Paw.Speed.Size2D(), 1.0)) : FVector::ZeroVector;
		const double Round = FMath::Frac(Pose.Round - USimSnaggleAnim::PawSetDownAt(Leg, Pose.Gallop));
		if (Paw.bDown)
		{
			const double Off = FVector::Dist2D(Paw.At, Home);
			const double Turned = FMath::Abs(FRotator::NormalizeAxis(Shape.Yaw - Paw.Yaw));
			const bool bNeighboursStand = Shape.Paws[(Leg + 1) % 4].bDown && Shape.Paws[(Leg + 3) % 4].bDown && Shape.Paws[(Leg + 2) % 4].bDown;
			const bool bItsTurn = bMoves ? Round >= Down : bNeighboursStand && (Off > PawStepsFrom * Scale || Turned > PawTurnsFrom);
			if (bItsTurn || Off > PawFarthest * Scale)
			{
				Paw.bDown = false;
				Paw.bOnTheSpot = !bMoves || Round < Down;
				Paw.From = Paw.At;
				Paw.FromYaw = Paw.Yaw;
				Paw.Part = 0.0;
			}
		}
		double Up = 0.0;
		double Toes = 0.0;
		if (!Paw.bDown)
		{
			Paw.bOnTheSpot = Paw.bOnTheSpot || !bMoves;
			const double Goes = Paw.bOnTheSpot ? Paw.Part + Seconds / PawStepSeconds : Round < Down ? 1.0 : (Round - Down) / FMath::Max(1.0 - Down, 0.01);
			Paw.Part = FMath::Clamp(Goes, Paw.Part, FMath::Min(1.0, Paw.Part + Seconds / 0.08));
			const FVector To = Home + Lead;
			const double Way = 0.5 - 0.5 * FMath::Cos(UE_DOUBLE_PI * Paw.Part);
			Paw.At = FMath::Lerp(Paw.From, To, Way);
			Paw.Yaw = Paw.FromYaw + FRotator::NormalizeAxis(Shape.Yaw - Paw.FromYaw) * Way;
			const double Long = FMath::Clamp(0.4 + FVector::Dist2D(Paw.From, To) / FMath::Max(2.0 * HalfStep, 0.1), 0.0, 1.0);
			Up = Long * FMath::Lerp(5.5, 10.0, Pose.Gallop) * FMath::Sin(UE_DOUBLE_PI * Paw.Part);
			// The heel comes first off the ground, and the toes are up before it is set down.
			Toes = -22.0 * FMath::Clamp((Lead | Looks) / FMath::Max(HalfStep, 0.1), 0.0, 1.0) * FMath::Sin(UE_DOUBLE_TWO_PI * Paw.Part);
			Paw.bDown = Paw.Part >= 1.0;
		}
		Pose.PawGoes[Leg] = Body.InverseTransformPosition(FVector(Paw.At.X, Paw.At.Y, Home.Z)) - Rests;
		Pose.PawGoes[Leg].Z = Paw.bDown ? 0.0 : Up;
		Pose.PawPitch[Leg] = Paw.bDown ? 0.0 : Toes;
		Pose.PawTurn[Leg] = FMath::Clamp(FRotator::NormalizeAxis(Paw.Yaw - Shape.Yaw), -45.0, 45.0);
	}
	Shape.bPawsKnown = true;
}

void ASimSnaggleActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const FWorld* World = Valley->GetSimWorld();
	const FPlaySession* Session = Valley->GetSession();
	const bool bOtherWorld = WorldsShown != Valley->GetWorldsShown();
	WorldsShown = Valley->GetWorldsShown();

	const int Count = World && Session && !bOtherWorld ? World->GetSnaggleCount() : 0;
	while (Shown.Num() > Count)
	{
		if (Shown.Last().Model)
		{
			Shown.Last().Model->DestroyComponent();
		}
		Shown.Pop();
	}

	for (int Id = 0; Id < Count; ++Id)
	{
		FPlaySpot Spot;
		if (!Session->GetSnagglePose(Id, Spot))
		{
			continue;
		}
		FVector Place = ASimValleyActor::ToUnrealOnFloor(*World, Spot.Area, Spot.Position, 0.0);
		const double Facing = ASimValleyActor::ToYaw(Spot.Facing);
		if (Id >= Shown.Num())
		{
			FShownSnaggle& New = Shown.AddDefaulted_GetRef();
			New.Model = AddModel();
			New.LastPlace = Place;
			New.Stood = Place;
			New.Yaw = Facing;
			New.TouchedAt = World->GetSnaggleAt(Id).HandTouchedAtStep;
		}
		FShownSnaggle& Shape = Shown[Id];
		if (DeltaSeconds > 0.0f)
		{
			const double Seconds = DeltaSeconds;
			// In a raid, a warning or a flight it turns at once. Else it gets going softly, and turns round before it walks off.
			const ESnaggleDoing Doing = World->GetSnaggleAt(Id).Doing;
			const bool bCalm = Doing == ESnaggleDoing::Resting || Doing == ESnaggleDoing::Roaming || Doing == ESnaggleDoing::Seeking
				|| Doing == ESnaggleDoing::SeekingEgg || Doing == ESnaggleDoing::CarryingEgg;
			const double ToTurn = FMath::FindDeltaAngleDegrees(Shape.Yaw, Facing);
			Shape.TurnRate = FMath::FInterpTo(Shape.TurnRate, FMath::Clamp(7.0 * ToTurn, -TurnPerSecond, TurnPerSecond), Seconds, SnaggleTurnGetsGoing);
			const double Turn = bCalm ? FMath::Clamp(Shape.TurnRate * Seconds, FMath::Min(0.0, ToTurn), FMath::Max(0.0, ToTurn))
				: FMath::Clamp(ToTurn * FMath::Min(1.0, 9.0 * Seconds), -TurnPerSecond * Seconds, TurnPerSecond * Seconds);
			Shape.ToTurn = bCalm ? ToTurn - Turn : 0.0;
			Shape.Yaw = FRotator::NormalizeAxis(Shape.Yaw + Turn);

			const FVector Went(Place.X - Shape.Stood.X, Place.Y - Shape.Stood.Y, 0.0);
			Shape.Stood = Place;
			Shape.Behind = Went.Size2D() >= 100.0 ? FVector::ZeroVector
				: FMath::Abs(Shape.ToTurn) > SnaggleTurnsFirstFrom ? (Shape.Behind - Went).GetClampedToMaxSize(SnaggleBehindMost)
				: FMath::VInterpConstantTo(Shape.Behind, FVector::ZeroVector, DeltaSeconds, SnaggleCatchesUp);
			// Unreal's Y runs south.
			Place = ASimValleyActor::ToUnrealOnFloor(*World, Spot.Area, FVec2{Spot.Position.X + Shape.Behind.X / 100.0, Spot.Position.Y - Shape.Behind.Y / 100.0}, 0.0);
			const double Walked = FVector::Dist2D(Place, Shape.LastPlace) / 100.0;
			const double Now = FMath::Max(Walked, FMath::DegreesToRadians(FMath::Abs(Turn)) * SnaggleTurnMetres) / Seconds;
			Shape.Speed = FMath::FInterpTo(Shape.Speed, Walked / Seconds > 10.0 ? 0.0 : Now, Seconds, 14.0);
		}
		else
		{
			Place = Shape.LastPlace;
		}
		Shape.LastPlace = Place;
		Place.Z += 100.0 * Valley->FindBedUnder(Place, World->GetFloorHeight(Spot.Area, Spot.Position), 0.45);
		Shape.Model->SetWorldLocationAndRotation(Place, FRotator(0.0, Shape.Yaw + SnaggleModelYaw, 0.0));
		ShowTouches(Shape, World->GetSnaggleAt(Id), DeltaSeconds);
		ShowIdling(Shape, World->GetSnaggleAt(Id), DeltaSeconds);
		ShowMoves(Shape, World->GetSnaggleAt(Id), DeltaSeconds);
		ShowMouth(Shape, World->GetSnaggleAt(Id), DeltaSeconds);
		SayWhereItsJawsAre(Id, Shape);
		PlacePaws(Shape, DeltaSeconds);
	}
}
