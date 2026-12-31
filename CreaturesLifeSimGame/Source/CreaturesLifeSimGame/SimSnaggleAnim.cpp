#include "SimSnaggleAnim.h"

// The model looks along Y with Z up, so X is its left. Its bones have no turn of
// their own when it stands. A turn about X lifts the nose, one about Y leans it to
// its left, and one about Z turns it to its right. No bone ever leaves its place in
// its parent, except the pelvis, which the legs carry.

namespace
{
	constexpr double GroundedWalking = 0.64;  // The part of a round that a foot is on the ground.
	constexpr double GroundedGalloping = 0.45;
	constexpr double SleepDrop = 0.13;        // Metres it lies lower.
	constexpr double StandsTall = 0.030;      // Metres it stretches its legs to look bigger.
	constexpr double BiteLean = 0.21;         // Metres it leans ahead over its front paws for a bite.
	constexpr double BiteNeck = 13.0;         // Degrees more that its neck reaches down, with its head less bent.
	constexpr double LegStraight = 0.985;     // As far as a leg goes. All the way it would snap straight.

	struct FSnaggleLeg
	{
		FName Thigh;
		FName Shin;
		FName Paw;
		FVector Rests;    // Centimetres.
		double WalkAt;    // Where in the round it is set down.
		double GallopAt;
		double KneeAhead; // A hind knee points ahead, and an elbow back.
		bool bFront;
		bool bLeft;
	};

	const FSnaggleLeg& SnaggleLeg(int32 Leg)
	{
		static const FSnaggleLeg Legs[] =
		{
			{ "thigh_bl", "shin_bl", "paw_bl", FVector(24.0, -39.6, 9.66), 0.00, 0.00, 1.0, false, true },
			{ "thigh_fl", "shin_fl", "paw_fl", FVector(24.0, 25.2, 9.66), 0.25, 0.45, -1.0, true, true },
			{ "thigh_br", "shin_br", "paw_br", FVector(-24.0, -39.6, 9.66), 0.50, 0.12, 1.0, false, false },
			{ "thigh_fr", "shin_fr", "paw_fr", FVector(-24.0, 25.2, 9.66), 0.75, 0.57, -1.0, true, false }
		};
		return Legs[Leg];
	}

	// To warn it rears up and comes down hard on its front feet, and stamps with one of them before the next time.
	double SnaggleRears(const FSnagglePose& Pose)
	{
		return Pose.Warn * FMath::SmoothStep(0.0, 0.8, FMath::Sin(UE_DOUBLE_TWO_PI * 0.7 * Pose.WarnTime));
	}

	double SnaggleBows(const FSnagglePose& Pose)
	{
		return FMath::Max(Pose.Bow, 0.75 * Pose.Crouch);
	}

	bool ScratchesWith(const FSnagglePose& Pose, const FSnaggleLeg& Leg)
	{
		return !Leg.bFront && Leg.bLeft == (Pose.ScratchSide > 0.0);
	}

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

FVector USimSnaggleAnim::PawRests(int32 Leg)
{
	return SnaggleLeg(Leg).Rests;
}

double USimSnaggleAnim::PawSetDownAt(int32 Leg, double Gallop)
{
	return FMath::Lerp(SnaggleLeg(Leg).WalkAt, SnaggleLeg(Leg).GallopAt, Gallop);
}

FVector USimSnaggleAnim::PawWants(const FSnagglePose& Pose, int32 Leg)
{
	const bool bFront = SnaggleLeg(Leg).bFront;
	const double Lies = Pose.Sleep > 0.5 ? 1.0 : 0.0; // It puts its paws there first, and is down later.
	const double Bows = SnaggleBows(Pose) > 0.4 ? 1.0 : 0.0;
	return FVector(0.0, (bFront ? 12.0 : 5.0) * Lies + (bFront ? 11.0 : 0.0) * Bows, 0.0);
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
	// Turns a bone on top of what it has. Only the breath makes one bigger, and only the pelvis is moved, in metres.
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
	const FVector X = FVector::XAxisVector;
	const FVector Y = FVector::YAxisVector;
	const FVector Z = FVector::ZAxisVector;
	const double Circle = UE_DOUBLE_TWO_PI;
	const double Time = Pose.Time;

	const double Rears = SnaggleRears(Pose);
	const double RearUp = 15.0 * Rears;
	const double Claw = FMath::Sin(Circle * 5.0 * Time);
	const double Bows = SnaggleBows(Pose);
	const double Wags = Pose.Crouch * FMath::Sin(Circle * 3.0 * Time); // The rump, before it pounces.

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
	const double Swell = 1.0 + Breath;

	Bend(Pelvis, About(Z, Sway + 2.0 * Wiggle + 6.0 * Wags) * About(Y, Rock + 5.0 * Leans - 6.0 * Shies + 6.0 * Coat + 3.0 * Pose.Sleep - 5.0 * Itches) * About(X, Pitch - 4.0 * Pose.Eat - 3.0 * (Pose.Warn - Rears) + RearUp + 9.0 * Pose.HindScratch - 13.0 * Bows - 7.0 * Pose.SniffGround - 6.0 * Pose.Bite),
		FVector(0.03 * Leans - 0.05 * Shies, 0.03 * Pose.Warn * FMath::Sin(Circle * 0.85 * Time) - 0.06 * Pose.Flinch * Pose.FromFront + 0.16 * Pose.Bat - 0.05 * Pose.Crouch + BiteLean * Pose.Bite, Bob - SleepDrop * Pose.Sleep - 0.05 * Pose.Flinch - 0.06 * Pose.HindScratch - 0.03 * Bows - 0.04 * Pose.SniffGround - 0.05 * Pose.Creep + StandsTall * Pose.Warn));
	Bend(Spine, About(Z, -Sway) * About(X, -Pitch), FVector::ZeroVector, Swell);
	Bend(Chest, About(Z, -0.8 * Sway) * About(Y, -0.6 * Rock) * About(X, -0.6 * Pitch - 3.0 * Pose.Eat));

	// The head stays level while the body rocks, and looks where it wants to.
	const double Low = 21.0 * Pose.Sleep + 12.0 * Pose.Warn - 20.0 * Rears + 15.0 * Pose.Prowl + 12.0 * Pose.Creep + 8.0 * Pose.Eat + 20.0 * Pose.Bite + 9.0 * Pose.Charge + 8.0 * Pose.Flinch - 15.0 * Pose.Enjoy + 10.0 * Pose.Raid - 6.0 * Pose.Loot
		- (15.0 + 2.0 * Whiff) * Pose.SniffAir + (19.0 + 2.5 * Whiff) * Pose.SniffGround + 5.0 * Pose.HindScratch - 21.0 * Bows;
	const double Sweep = 24.0 * Pose.Prowl * FMath::Sin(Circle * 0.45 * Time);
	Bend(Neck, About(Z, 0.8 * Sway - 0.4 * Pose.LookLeft + 0.5 * Sweep) * About(Y, -0.4 * Rock + 2.5 * Shake + 8.0 * Leans - 9.0 * Coat) * About(X, 0.4 * Pitch - Low - BiteNeck * Pose.Bite - 0.4 * Pose.LookDown), FVector::ZeroVector, 1.0 / Swell);
	Bend(Head, About(Z, 0.5 * Sweep - 0.6 * Pose.LookLeft + 3.0 * Shake + 22.0 * Shies + 8.0 * Coat - 14.0 * Itches) * About(Y, 5.0 * Pose.Sleep + (17.0 + 2.5 * Claw) * Itches + 17.0 * Leans + 3.0 * Wiggle - 8.0 * Coat) * About(X, 0.2 * Pitch - 0.7 * Low + BiteNeck * Pose.Bite - 0.6 * Pose.LookDown + 4.0 * Chew));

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
	for (int32 Leg = 1; Leg < 4; Leg += 2)
	{
		Bend(SnaggleLeg(Leg).Thigh, FQuat::Identity, FVector::ZeroVector, 1.0 / Swell); // The legs do not breathe along.
	}
	SetPaws(Output);
	return true;
}

void FSimSnaggleAnimProxy::SetPaws(FPoseContext& Output) const
{
	const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
	const auto Find = [&Bones](const FName& Name)
	{
		const int32 Found = Bones.GetPoseBoneIndexForBoneName(Name);
		return Found == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Found));
	};
	// Where a bone is in the whole model.
	const auto Whole = [&Output, &Bones](FCompactPoseBoneIndex Bone)
	{
		FTransform At = Output.Pose[Bone];
		for (Bone = Bones.GetParentBoneIndex(Bone); Bone != INDEX_NONE; Bone = Bones.GetParentBoneIndex(Bone))
		{
			At = At * Output.Pose[Bone];
		}
		return At;
	};
	const auto TurnTo = [&Output, &Bones, &Whole](FCompactPoseBoneIndex Bone, const FQuat& Turn)
	{
		Output.Pose[Bone].SetRotation((Whole(Bones.GetParentBoneIndex(Bone)).GetRotation().Inverse() * Turn).GetNormalized());
	};
	const double Circle = UE_DOUBLE_TWO_PI;
	const double Time = Pose.Time;
	const double Rears = SnaggleRears(Pose);
	const double Stamp = (Pose.Warn - Rears) * FMath::Max(0.0, FMath::Sin(Circle * 2.1 * Pose.WarnTime));
	const double Claw = FMath::Sin(Circle * 5.0 * Time);

	FVector Goals[4];
	double Pitch[4];
	double Drop = 0.0;
	for (int32 Id = 0; Id < 4; ++Id)
	{
		const FSnaggleLeg& Leg = SnaggleLeg(Id);
		const FCompactPoseBoneIndex Thigh = Find(Leg.Thigh);
		const FCompactPoseBoneIndex Shin = Find(Leg.Shin);
		const FCompactPoseBoneIndex Paw = Find(Leg.Paw);
		if (Thigh == INDEX_NONE || Shin == INDEX_NONE || Paw == INDEX_NONE)
		{
			return;
		}
		FVector Goal = Leg.Rests + Pose.PawGoes[Id];
		Pitch[Id] = Pose.PawPitch[Id];
		double Hangs = 0.0;
		if (Leg.bFront)
		{
			// Reared up, its front paws hang from its chest.
			Hangs = Rears;
			Goal = FMath::Lerp(Goal, Whole(Paw).GetLocation() + FVector(0.0, 7.0, -4.0), Hangs);
			Goal.Z = FMath::Max(Goal.Z, Leg.Rests.Z);
			Pitch[Id] -= 20.0 * FMath::SmoothStep(1.0, 9.0, Goal.Z - Leg.Rests.Z); // The toes hang, once there is room for them.
			if (!Leg.bLeft)
			{
				Goal += FVector(0.0, 5.0 * Stamp + 18.0 * Pose.Bat, 11.0 * Stamp + 13.0 * Pose.Bat);
				Pitch[Id] += 14.0 * Pose.Bat - 12.0 * Stamp;
				Hangs = FMath::Max3(Hangs, Stamp, Pose.Bat);
			}
		}
		else
		{
			if (ScratchesWith(Pose, Leg))
			{
				Goal += Pose.HindScratch * FVector(11.0 * Pose.ScratchSide, 15.0 + 3.0 * Claw, 13.0 + 3.5 * Claw);
				Pitch[Id] += 45.0 * Pose.HindScratch;
				Hangs = Pose.HindScratch;
			}
			if (Leg.bLeft)
			{
				Goal.Z += 5.0 * Pose.Enjoy * FMath::Max(0.0, FMath::Sin(Circle * 4.5 * Time)); // It thumps along with a good scratch.
			}
		}
		// It runs in its dreams. The paws hardly leave the ground.
		const double Runs = Pose.Dream * FMath::Max(0.0, FMath::Sin(Circle * (3.1 * Time + Leg.WalkAt)));
		Goal += Runs * FVector(0.0, 5.0, 3.5);
		Goals[Id] = Goal;

		// The body comes down before a leg has to be longer than it is.
		const FVector Hip = Whole(Thigh).GetLocation();
		const double Long = LegStraight * (FVector::Dist(Hip, Whole(Shin).GetLocation()) + FVector::Dist(Whole(Shin).GetLocation(), Whole(Paw).GetLocation()));
		const double Tall = FMath::Sqrt(FMath::Max(1.0, FMath::Square(Long) - FVector::DistSquared2D(Hip, Goal)));
		Drop = FMath::Max(Drop, (Hip.Z - Goal.Z - Tall) * (1.0 - Hangs));
	}
	const FCompactPoseBoneIndex Pelvis = Find("pelvis");
	if (Pelvis != INDEX_NONE)
	{
		Output.Pose[Pelvis].AddToTranslation(FVector(0.0, 0.0, -Drop));
	}

	for (int32 Id = 0; Id < 4; ++Id)
	{
		const FSnaggleLeg& Leg = SnaggleLeg(Id);
		const FCompactPoseBoneIndex Thigh = Find(Leg.Thigh);
		const FCompactPoseBoneIndex Shin = Find(Leg.Shin);
		const FCompactPoseBoneIndex Paw = Find(Leg.Paw);
		const FVector Hip = Whole(Thigh).GetLocation();
		const FVector Knee = Whole(Shin).GetLocation();
		const double Upper = FVector::Dist(Hip, Knee);
		const double Lower = FVector::Dist(Knee, Whole(Paw).GetLocation());
		const FVector Line = (Goals[Id] - Hip).GetSafeNormal(UE_SMALL_NUMBER, -FVector::ZAxisVector);
		const double Far = FMath::Clamp(FVector::Dist(Goals[Id], Hip), FMath::Abs(Upper - Lower) + 1.0, LegStraight * (Upper + Lower));
		const FVector Points(0.0, Leg.KneeAhead, 0.0);
		const FVector Bent = (Points - Line * (Points | Line)).GetSafeNormal(UE_SMALL_NUMBER, FVector::ZAxisVector);
		const double Along = (FMath::Square(Upper) - FMath::Square(Lower) + FMath::Square(Far)) / (2.0 * Far);
		const FVector Joint = Hip + Line * Along + Bent * FMath::Sqrt(FMath::Max(0.0, FMath::Square(Upper) - FMath::Square(Along)));
		TurnTo(Thigh, FQuat::FindBetweenVectors(Knee - Hip, Joint - Hip) * Whole(Thigh).GetRotation());
		const FVector KneeNow = Whole(Shin).GetLocation();
		TurnTo(Shin, FQuat::FindBetweenVectors(Whole(Paw).GetLocation() - KneeNow, Hip + Line * Far - KneeNow) * Whole(Shin).GetRotation());
		TurnTo(Paw, About(FVector::ZAxisVector, Pose.PawTurn[Id]) * About(FVector::XAxisVector, Pitch[Id]));
	}
}
