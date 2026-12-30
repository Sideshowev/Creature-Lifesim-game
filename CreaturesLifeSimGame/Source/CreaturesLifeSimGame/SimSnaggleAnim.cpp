#include "SimSnaggleAnim.h"

// The model looks along Y with Z up, so X is its left. Its bones have no turn of
// their own when it stands. A turn about X lifts the nose, one about Y leans it to
// its left, and one about Z turns it to its right.

namespace
{
	constexpr double LegMetres = 0.276;       // From the shoulder to the ankle. The foot below it stays flat.
	constexpr double GroundedWalking = 0.64;  // The part of a round that a foot is on the ground.
	constexpr double GroundedGalloping = 0.45;
	constexpr double SleepDrop = 0.17;        // Metres it lies lower.

	struct FSnaggleLeg
	{
		FName Leg;
		FName Foot;
		double WalkAt;    // Where in the round it is set down.
		double GallopAt;
	};

	double GroundedShare(double Gallop)
	{
		return FMath::Lerp(GroundedWalking, GroundedGalloping, Gallop);
	}

	FQuat About(const FVector& Axis, double Degrees)
	{
		return FQuat(Axis, FMath::DegreesToRadians(Degrees));
	}
}

double USimSnaggleAnim::MetresPerRound(double HalfStep, double Gallop)
{
	// While it is on the ground a foot goes from one end of its step to the other.
	return 2.0 * HalfStep / GroundedShare(Gallop);
}

void FSimSnaggleAnimProxy::PreUpdate(UAnimInstance* Instance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(Instance, DeltaSeconds);
	Pose = CastChecked<USimSnaggleAnim>(Instance)->Pose;
}

bool FSimSnaggleAnimProxy::Evaluate(FPoseContext& Output)
{
	Output.ResetToRefPose();
	const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
	// Turns a bone on top of what it has, moves it (in metres) and scales it.
	const auto Bend = [&Output, &Bones](const FName& Name, const FQuat& Turn, const FVector& Metres = FVector::ZeroVector, double Scale = 1.0)
	{
		const int32 Found = Bones.GetPoseBoneIndexForBoneName(Name);
		const FCompactPoseBoneIndex Bone = Found == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Found));
		if (Bone != INDEX_NONE)
		{
			FTransform& At = Output.Pose[Bone];
			At.SetRotation((Turn * At.GetRotation()).GetNormalized());
			At.AddToTranslation(Metres * 100.0);
			At.SetScale3D(At.GetScale3D() * Scale);
		}
	};
	static const FName Pelvis("pelvis"), Spine("spine"), Chest("chest"), Neck("neck"), Head("head"), EarL("ear_l"), EarR("ear_r"), LidL("lid_l"), LidR("lid_r");
	static const FSnaggleLeg Legs[] =
	{
		{ "leg_bl", "foot_bl", 0.00, 0.00 },
		{ "leg_fl", "foot_fl", 0.25, 0.45 },
		{ "leg_br", "foot_br", 0.50, 0.12 },
		{ "leg_fr", "foot_fr", 0.75, 0.57 }
	};
	const FVector X = FVector::XAxisVector;
	const FVector Y = FVector::YAxisVector;
	const FVector Z = FVector::ZAxisVector;
	const double Circle = UE_DOUBLE_TWO_PI;
	const double Time = Pose.Time;

	// The feet. On the ground each goes straight back as fast as the ground does. Then it is lifted forward.
	const double Grounded = GroundedShare(Pose.Gallop);
	// To warn it rears up and comes down hard on its front feet, and stamps with one of them before the next time.
	const double Rears = Pose.Warn * FMath::SmoothStep(0.0, 0.8, FMath::Sin(Circle * 0.7 * Pose.WarnTime));
	const double RearUp = 15.0 * Rears;
	const double Stamp = (Pose.Warn - Rears) * FMath::Max(0.0, FMath::Sin(Circle * 2.1 * Pose.WarnTime));
	const double Claw = FMath::Sin(Circle * 5.0 * Time);
	const double Bows = FMath::Max(Pose.Bow, 0.75 * Pose.Crouch);
	const double Wags = Pose.Crouch * FMath::Sin(Circle * 3.0 * Time); // The rump, before it pounces.
	for (const FSnaggleLeg& Leg : Legs)
	{
		const double At = FMath::Frac(Pose.Round - FMath::Lerp(Leg.WalkAt, Leg.GallopAt, Pose.Gallop));
		double Ahead = Pose.HalfStep;
		double Up = 0.0;
		double Toe = 0.0;
		if (At < Grounded)
		{
			Ahead *= 1.0 - 2.0 * At / Grounded;
		}
		else
		{
			const double Swing = (At - Grounded) / (1.0 - Grounded);
			Ahead *= -FMath::Cos(UE_DOUBLE_PI * Swing);
			Up = FMath::Lerp(0.055, 0.10, Pose.Gallop) * FMath::Sin(UE_DOUBLE_PI * Swing);
			Toe = -22.0 * FMath::Sin(Circle * Swing); // Heel first off the ground, toe up before it is set down.
		}
		Ahead *= Pose.Move;
		Up *= Pose.Move;
		if (Leg.WalkAt == 0.75)
		{
			Up += 0.11 * Stamp + 0.13 * Pose.Bat;
			Ahead += 0.05 * Stamp + 0.20 * Pose.Bat;
		}
		if (Leg.WalkAt == 0.0)
		{
			Up += 0.05 * Pose.Enjoy * FMath::Max(0.0, FMath::Sin(Circle * 4.5 * Time)); // It thumps along with a good scratch.
		}
		// It runs in its dreams. The paws hardly leave the ground.
		const double Runs = Pose.Dream * FMath::Max(0.0, FMath::Sin(Circle * (3.1 * Time + Leg.WalkAt)));
		Up += 0.035 * Runs;
		Ahead += 0.05 * Runs;
		Ahead += (Leg.WalkAt == 0.25 || Leg.WalkAt == 0.75 ? 0.12 : 0.05) * Pose.Sleep;
		double Aside = 0.0;
		const bool bFront = Leg.WalkAt == 0.25 || Leg.WalkAt == 0.75;
		if (bFront)
		{
			Ahead += 0.13 * Bows + 0.10 * Rears;
		}
		else if ((Leg.WalkAt == 0.0) == (Pose.ScratchSide > 0.0))
		{
			Up += (0.13 + 0.035 * Claw) * Pose.HindScratch;
			Ahead += (0.15 + 0.03 * Claw) * Pose.HindScratch;
			Aside = 0.15 * Pose.HindScratch * Pose.ScratchSide;
		}
		const double Tipped = bFront ? 0.0 : RearUp; // The hind feet stay flat where they are.
		Ahead -= LegMetres * FMath::Sin(FMath::DegreesToRadians(Tipped));
		const double Swung = FMath::Asin(FMath::Clamp(Ahead / LegMetres, -0.9, 0.9));
		Bend(Leg.Leg, FQuat(X, Swung), FVector(Aside, 0.0, Up - LegMetres * (1.0 - FMath::Cos(Swung))));
		Bend(Leg.Foot, FQuat(X, -Swung) * About(X, Toe * Pose.Move - Tipped - 12.0 * Stamp + 300.0 * FMath::Abs(Aside)));
	}

	// The body rocks over the feet that carry it.
	const double Walk = Pose.Move * (1.0 - Pose.Gallop);
	const double Run = Pose.Move * Pose.Gallop;
	const double Beat = Circle * Pose.Round;
	const double Bob = Walk * 0.012 * FMath::Cos(2.0 * Beat) + Run * 0.045 * FMath::Sin(Beat);
	const double Rock = Walk * 4.5 * FMath::Sin(Beat);
	const double Sway = Walk * 5.0 * FMath::Cos(Beat);
	const double Pitch = Run * 7.0 * FMath::Cos(Beat);

	const double BreathSeconds = FMath::Lerp(3.2, 4.8, Pose.Sleep);
	const double Breath = FMath::Lerp(0.018, 0.035, Pose.Sleep) * FMath::Sin(Circle * Time / BreathSeconds);
	const double Shake = Pose.Warn * FMath::Sin(Circle * 7.0 * Time);
	const double Chew = (Pose.Eat - Pose.Bite) * FMath::Sin(Circle * 2.6 * Time);
	const double Coat = Pose.Shake * FMath::Sin(Circle * 6.0 * Time);
	const double Wiggle = Pose.Enjoy * FMath::Sin(Circle * 2.25 * Time);
	const double Leans = Pose.Enjoy * Pose.FromLeft;     // Into the hand that scratches it.
	const double Shies = Pose.Flinch * Pose.FromLeft;    // Away from one that slaps it.
	const double Whiff = FMath::Sin(Circle * 3.0 * Time);
	const double Itches = Pose.HindScratch * Pose.ScratchSide;
	const double Swell = 1.0 + Breath + 0.11 * Pose.Warn + 0.05 * Pose.Charge; // Bristling makes it bigger.

	Bend(Pelvis, About(Z, Sway + 2.0 * Wiggle + 6.0 * Wags) * About(Y, Rock + 5.0 * Leans - 6.0 * Shies + 6.0 * Coat + 3.0 * Pose.Sleep - 5.0 * Itches) * About(X, Pitch - 4.0 * Pose.Eat - 3.0 * (Pose.Warn - Rears) + RearUp + 9.0 * Pose.HindScratch - 13.0 * Bows - 7.0 * Pose.SniffGround),
		FVector(0.03 * Leans - 0.05 * Shies, 0.03 * Pose.Warn * FMath::Sin(Circle * 0.85 * Time) - 0.06 * Pose.Flinch * Pose.FromFront + 0.16 * Pose.Bat - 0.05 * Pose.Crouch, Bob - SleepDrop * Pose.Sleep - 0.05 * Pose.Flinch - 0.06 * Pose.HindScratch - 0.03 * Bows - 0.04 * Pose.SniffGround - 0.05 * Pose.Creep));
	Bend(Spine, About(Z, -Sway) * About(X, -Pitch), FVector::ZeroVector, Swell);
	Bend(Chest, About(Z, -0.8 * Sway) * About(Y, -0.6 * Rock) * About(X, -0.6 * Pitch - 3.0 * Pose.Eat));

	// The head stays level while the body rocks, and looks where it wants to.
	const double Low = 16.0 * Pose.Sleep + 12.0 * Pose.Warn - 20.0 * Rears + 15.0 * Pose.Prowl + 12.0 * Pose.Creep + 8.0 * Pose.Eat + 16.0 * Pose.Bite + 9.0 * Pose.Charge + 8.0 * Pose.Flinch - 15.0 * Pose.Enjoy + 10.0 * Pose.Raid - 6.0 * Pose.Loot
		- (15.0 + 2.0 * Whiff) * Pose.SniffAir + (19.0 + 2.5 * Whiff) * Pose.SniffGround + 5.0 * Pose.HindScratch - 21.0 * Bows;
	const double Sweep = 24.0 * Pose.Prowl * FMath::Sin(Circle * 0.45 * Time);
	Bend(Neck, About(Z, 0.8 * Sway - 0.4 * Pose.LookLeft + 0.5 * Sweep) * About(Y, -0.4 * Rock + 2.5 * Shake + 8.0 * Leans - 9.0 * Coat) * About(X, 0.4 * Pitch - Low - 0.4 * Pose.LookDown), FVector(0.0, 0.0, -0.05 * Pose.Sleep - 0.03 * Pose.Bite), 1.0 / Swell);
	Bend(Head, About(Z, 0.5 * Sweep - 0.6 * Pose.LookLeft + 3.0 * Shake + 22.0 * Shies + 8.0 * Coat - 14.0 * Itches) * About(Y, 5.0 * Pose.Sleep + (17.0 + 2.5 * Claw) * Itches + 17.0 * Leans + 3.0 * Wiggle - 8.0 * Coat) * About(X, 0.2 * Pitch - 0.7 * Low - 0.6 * Pose.LookDown + 4.0 * Chew));

	// The ears go back when it is cross, hang when it sleeps, and flick now and then.
	const double Back = 24.0 * FMath::Max3(FMath::Max(Pose.Warn, 0.8 * FMath::Max3(Pose.Raid, Pose.Loot, Pose.Creep)), Pose.Charge, Pose.Flinch) + 14.0 * FMath::Max3(Pose.Sleep, Pose.Enjoy, FMath::Max(Pose.HindScratch, Bows)) + 14.0 * Coat;
	const auto Flick = [Time, Circle](double Every, double Start)
	{
		const double Now = FMath::Fmod(Time + Start, Every);
		return Now < 0.35 ? 16.0 * FMath::Sin(Circle * Now / 0.35) : 0.0;
	};
	const double Twitch = 13.0 * Pose.Dream;
	Bend(EarL, About(X, Back + Flick(5.3, 0.0) + Twitch * FMath::Sin(Circle * 2.7 * Time)));
	Bend(EarR, About(X, Back + Flick(7.9, 2.0) + Twitch * FMath::Sin(Circle * 3.4 * Time)));

	// The lids lie shut in the model. Open, they are turned up into the brow.
	const FQuat Open = About(X, 88.0 * (1.0 - Pose.Lids));
	Bend(LidL, Open);
	Bend(LidR, Open);
	return true;
}
