#include "SimWembitAnim.h"
#include "Animation/AnimationPoseData.h"
#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"

namespace
{
	constexpr double SitKick = 75.0; // Degrees that its legs come up when it sits.
	constexpr double BottomGap = 0.015; // Metres that are left below its bottom then.
	constexpr double ShutAt = 0.133; // Seconds into the blink, where the eyes are shut.
	constexpr double StandEaseSeconds = 0.4;
	constexpr double LegNearlyStraight = 0.985;
	constexpr double KneesSoft = 0.25;           // Centimetres that the hips hang lower than on stiff legs.
	constexpr double FoldsMost = 55.0;           // Degrees that hips and back bend together to reach a thing,
	constexpr double TurnsMost = 30.0;           // and degrees that it turns the shoulder of one hand ahead.
	constexpr double BodyFollows = 26.0;         // How fast it comes to that. More is faster.
	constexpr double NodsMost = 20.0;            // The head comes down to the hands so far.
	constexpr double BitesAhead = 0.45;          // It holds its food under its chin: the middle is this far before its lips,
	constexpr double BitesBelow = 0.85;          // and this far below them, as shares of its size.
	constexpr double StandingWalking = 0.60;     // The part of a round that a foot is on the ground.
	constexpr double StandingScampering = 0.27;

	// For holding, in the model's own centimetres.
	constexpr double SinksIn = 0.08;             // Share of its own size that a thing sinks into that fur.
	constexpr double BetweenBites = 2.2;         // So much lower it holds its food while it chews.
	constexpr double FarRound = 88.0;            // Degrees round the thing that a hand goes, from the side that is towards the body,
	constexpr double LeastRound = 34.0;          // and that it must go to hold it at all.
	constexpr double PushRound = 20.0;           // The same for one that it only pushes.
	constexpr double FlatApart = 3.6;            // From the middle to each hand on a flat side.
	constexpr double UnderIt = 0.22;             // The hands are a little below the middle.
	constexpr double EarRound = 76.0;               // Where it scratches below its ear: degrees round the head from its nose,
	constexpr double EarHighest = -0.2;             // and how far below the middle of the head, as GripUnder.
	constexpr double EarLowest = 1.0;
	constexpr double OwnTorsoTall = 11.0;           // Of its own body, from the middle to the top of that part,
	constexpr double OwnTorsoBelow = 2.4;           // and its middle below the chest bone.
	constexpr double ArmNearlyStraight = 0.985;
	constexpr double WristEasy = 26.0;           // Degrees: a wrist that bends so far costs as much as
	constexpr double TwistEasy = 60.0;           // an arm that twists so far,
	constexpr double RollEasy = 45.0;            // a hand that lies so far from the way it would like to,
	constexpr double SwivelEasy = 45.0;          // or an elbow so far from where it hangs.
	constexpr double WristGives = 55.0;          // A wrist never bends further than this.

	// Two bones in each finger and in the thumb. At rest they are turned as the hand is.
	const FName FingerNames[2][4][2] = {
		{ { "thumb_01_l", "thumb_02_l" }, { "index_01_l", "index_02_l" }, { "middle_01_l", "middle_02_l" }, { "ring_01_l", "ring_02_l" } },
		{ { "thumb_01_r", "thumb_02_r" }, { "index_01_r", "index_02_r" }, { "middle_01_r", "middle_02_r" }, { "ring_01_r", "ring_02_r" } }
	};
	constexpr double FingerOpens = -45.0;        // Degrees at most that each joint bends back,
	constexpr double FingerCloses = 80.0;        // and towards the palm.

	void CurlFinger(FPoseContext& Output, const FName (&Names)[2], const FVector& Palm, double First, double Second)
	{
		const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
		const int32 Found[2] = { Bones.GetPoseBoneIndexForBoneName(Names[0]), Bones.GetPoseBoneIndexForBoneName(Names[1]) };
		if (Found[0] == INDEX_NONE || Found[1] == INDEX_NONE)
		{
			return;
		}
		const FCompactPoseBoneIndex Knuckle = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Found[0]));
		const FCompactPoseBoneIndex TipBone = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Found[1]));
		if (Knuckle == INDEX_NONE || TipBone == INDEX_NONE)
		{
			return;
		}
		const FVector Hinge = FVector::CrossProduct(Output.Pose[TipBone].GetTranslation(), Palm).GetSafeNormal();
		Output.Pose[Knuckle].SetRotation((FQuat(Hinge, FMath::DegreesToRadians(First)) * Output.Pose[Knuckle].GetRotation()).GetNormalized());
		Output.Pose[TipBone].SetRotation((FQuat(Hinge, FMath::DegreesToRadians(Second)) * Output.Pose[TipBone].GetRotation()).GetNormalized());
	}
	// An empty hand: the fingers lie side by side and not spread, and are closed a little.
	void RestFingers(FPoseContext& Output, const FName (&Names)[4][2], const FVector& Palm, double Together, double Close)
	{
		const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
		FCompactPoseBoneIndex Knuckles[4] = { FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE) };
		FVector Ways[4];
		for (int32 Finger = 0; Finger < 4; ++Finger)
		{
			const int32 Found[2] = { Bones.GetPoseBoneIndexForBoneName(Names[Finger][0]), Bones.GetPoseBoneIndexForBoneName(Names[Finger][1]) };
			if (Found[0] == INDEX_NONE || Found[1] == INDEX_NONE)
			{
				return;
			}
			Knuckles[Finger] = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Found[0]));
			const FVector Tip = Output.Pose[Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Found[1]))].GetTranslation();
			Ways[Finger] = FVector::VectorPlaneProject(Output.Pose[Knuckles[Finger]].GetRotation().RotateVector(Tip), Palm);
		}
		for (int32 Finger = 0; Finger < 4; ++Finger)
		{
			FTransform& At = Output.Pose[Knuckles[Finger]];
			const double Share = Finger == 0 ? 0.5 * Together : Together; // The thumb stays a little apart.
			At.SetRotation((FQuat::Slerp(FQuat::Identity, FQuat::FindBetweenVectors(Ways[Finger], Ways[2]), Share) * At.GetRotation()).GetNormalized());
			CurlFinger(Output, Names[Finger], Palm, (Finger == 0 ? 0.5 : 1.0) * Close, 1.2 * (Finger == 0 ? 0.5 : 1.0) * Close);
		}
	}


	FCompactPoseBoneIndex FindBone(const FPoseContext& Output, const FName& Name)
	{
		const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
		const int32 Found = Bones.GetPoseBoneIndexForBoneName(Name);
		return Found == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Found));
	}

	// Where a bone is, as the whole model sees it.
	FTransform WholeOf(const FPoseContext& Output, FCompactPoseBoneIndex Bone)
	{
		const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
		FTransform At = Output.Pose[Bone];
		for (FCompactPoseBoneIndex Parent = Bones.GetParentBoneIndex(Bone); Parent != INDEX_NONE; Parent = Bones.GetParentBoneIndex(Parent))
		{
			At = At * Output.Pose[Parent];
		}
		return At;
	}

	FVector RestOf(const FPoseContext& Output, FCompactPoseBoneIndex Bone)
	{
		const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
		FTransform At = Bones.GetRefPoseTransform(Bone);
		for (FCompactPoseBoneIndex Parent = Bones.GetParentBoneIndex(Bone); Parent != INDEX_NONE; Parent = Bones.GetParentBoneIndex(Parent))
		{
			At = At * Bones.GetRefPoseTransform(Parent);
		}
		return At.GetLocation();
	}

	FQuat AboveOf(const FPoseContext& Output, FCompactPoseBoneIndex Bone)
	{
		const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
		FQuat Above = FQuat::Identity;
		for (FCompactPoseBoneIndex Parent = Bones.GetParentBoneIndex(Bone); Parent != INDEX_NONE; Parent = Bones.GetParentBoneIndex(Parent))
		{
			Above = Output.Pose[Parent].GetRotation() * Above;
		}
		return Above;
	}

	// Turns a bone, and all that hangs on it, the way the whole model sees it.
	void TurnWhole(FPoseContext& Output, FCompactPoseBoneIndex Bone, const FQuat& Turn)
	{
		if (Bone != INDEX_NONE)
		{
			const FQuat Above = AboveOf(Output, Bone);
			Output.Pose[Bone].SetRotation((Above.Inverse() * Turn * Above * Output.Pose[Bone].GetRotation()).GetNormalized());
		}
	}

	double StandingShare(double Scamper)
	{
		return FMath::Lerp(StandingWalking, StandingScampering, Scamper);
	}

	FQuat Around(const FVector& Axis, double Degrees)
	{
		return FQuat(Axis, FMath::DegreesToRadians(Degrees));
	}

	double Wrap(double Time, const UAnimSequence* Sequence)
	{
		const double Length = Sequence ? Sequence->GetPlayLength() : 0.0;
		return Length > 0.0 ? FMath::Fmod(Time, Length) : 0.0;
	}

	void Read(const UAnimSequence& Sequence, double Time, FPoseContext& Out)
	{
		FAnimationPoseData Data(Out);
		Sequence.GetAnimationPose(Data, FAnimExtractContext(Time, false, {}, true));
	}
}

void FSimWembitAnimProxy::PreUpdate(UAnimInstance* Instance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(Instance, DeltaSeconds);
	Pose = CastChecked<USimWembitAnim>(Instance)->Pose;
	Seconds += DeltaSeconds;
}

bool FSimWembitAnimProxy::Evaluate(FPoseContext& Output)
{
	if (!Pose.Stand)
	{
		Output.ResetToRefPose();
		return true;
	}

	Read(*Pose.Stand, Pose.StandTime, Output);
	if (Pose.OldStand && Pose.NewShare < 1.0f)
	{
		FPoseContext Old(Output);
		Read(*Pose.OldStand, Pose.OldStandTime, Old);
		FAnimationPoseData Data(Output);
		FAnimationRuntime::BlendTwoPosesTogetherInPlace(Data, FAnimationPoseData(Old), Pose.NewShare);
	}

	// The model's animations were made for another build. Their turns hold, but only the hips keep the way they move.
	const FBoneContainer& AllBones = Output.Pose.GetBoneContainer();
	for (const FCompactPoseBoneIndex Joint : Output.Pose.ForEachBoneIndex())
	{
		const FVector Belongs = AllBones.GetRefPoseTransform(Joint).GetTranslation();
		const bool bHips = AllBones.GetReferenceSkeleton().GetBoneName(AllBones.MakeMeshPoseIndex(Joint).GetInt()) == TEXT("pelvis");
		Output.Pose[Joint].SetTranslation(bHips ? Belongs + Output.Pose[Joint].GetTranslation() - Pose.Build->Hips : Belongs);
	}

	// The model looks along Y with Z up, so X is its left. A turn about X lifts the
	// nose, one about Y leans it to its left, and one about Z turns it to its right.
	// The bones have turns of their own, so each turn is made as the whole body sees it.
	const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
	const auto Bend = [&Output, &Bones](const FName& Name, const FQuat& Turn, const FVector& Metres = FVector::ZeroVector)
	{
		const int32 Found = Bones.GetPoseBoneIndexForBoneName(Name);
		const FCompactPoseBoneIndex Bone = Found == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Found));
		if (Bone == INDEX_NONE)
		{
			return;
		}
		FQuat Above = FQuat::Identity;
		for (FCompactPoseBoneIndex Parent = Bones.GetParentBoneIndex(Bone); Parent != INDEX_NONE; Parent = Bones.GetParentBoneIndex(Parent))
		{
			Above = Output.Pose[Parent].GetRotation() * Above;
		}
		FTransform& At = Output.Pose[Bone];
		At.SetRotation((Above.Inverse() * Turn * Above * At.GetRotation()).GetNormalized());
		At.AddToTranslation(Above.UnrotateVector(Metres * 100.0));
	};
	// Turns a bone until the next one lies in that direction from it, as the whole body sees it. So a raised arm ends
	// at the same place however the arm was held before, and on every build.
	const auto Aim = [&Output, &Bones, &Bend](const FName& Name, const FName& Next, const FVector& Way, double Share)
	{
		const int32 Found = Bones.GetPoseBoneIndexForBoneName(Next);
		const FCompactPoseBoneIndex Bone = Found == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Found));
		if (Bone == INDEX_NONE || Share < 0.001)
		{
			return;
		}
		FVector Lies = Output.Pose[Bone].GetTranslation();
		for (FCompactPoseBoneIndex Parent = Bones.GetParentBoneIndex(Bone); Parent != INDEX_NONE; Parent = Bones.GetParentBoneIndex(Parent))
		{
			Lies = Output.Pose[Parent].GetRotation().RotateVector(Lies);
		}
		Bend(Name, FQuat::Slerp(FQuat::Identity, FQuat::FindBetweenVectors(Lies, Way), FMath::Min(1.0, Share)));
	};
	static const FName Pelvis("pelvis"), Spine("spine_01"), Chest("spine_02"), Neck("neck_01"), Head("head");
	static const FName Eyelids[] = { "eyelid_upper_l", "eyelid_upper_r", "eyelid_lower_l", "eyelid_lower_r" };
	static const FName Thighs[] = { "thigh_l", "thigh_r" };
	static const FName Feet[] = { "foot_l", "foot_r" };
	static const FName Arms[] = { "upperarm_l", "upperarm_r" };
	static const FName Hands[] = { "lowerarm_l", "lowerarm_r" };
	static const FName Palms[] = { "hand_l", "hand_r" };
	static const FName Ears[] = { "ear_01_l", "ear_01_r", "ear_02_l", "ear_02_r" };
	static const FName Feelers[] = { "antenna_01_l", "antenna_01_r", "antenna_02_l", "antenna_02_r" };
	static const FName Tail[] = { "tail_01", "tail_02", "tail_03", "tail_04" };
	// A raised arm: where its upper half points, and its lower half with the hand.
	const auto Raise = [&Aim](int32 Side, const FVector& Upper, const FVector& Lower, double Share)
	{
		Aim(Arms[Side], Hands[Side], Upper, Share);
		Aim(Hands[Side], Palms[Side], Lower, Share);
		Aim(Palms[Side], FingerNames[Side][1][0], Lower, 0.8 * Share);
	};
	const FVector X = FVector::XAxisVector;
	const FVector Y = FVector::YAxisVector;
	const FVector Z = FVector::ZAxisVector;

	// The model's animations blink at the same moment of every round. Each begins with the
	// eyes as open as its mood has them, so they are taken from there, and shut from here.
	if (Pose.Blink)
	{
		const auto LidAt = [](const UAnimSequence& Sequence, double Time, FSkeletonPoseBoneIndex Lid)
		{
			FTransform At;
			Sequence.GetBoneTransform(At, Lid, FAnimExtractContext(Time, false, {}, true), false);
			return At.GetRotation();
		};
		for (const FName& Name : Eyelids)
		{
			const int32 Found = Bones.GetPoseBoneIndexForBoneName(Name);
			const FCompactPoseBoneIndex Bone = Found == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Found));
			if (Bone == INDEX_NONE)
			{
				continue;
			}
			const FSkeletonPoseBoneIndex Lid = Bones.GetSkeletonPoseIndexFromCompactPoseIndex(Bone);
			FQuat Open = LidAt(*Pose.Stand, 0.0, Lid);
			if (Pose.OldStand && Pose.NewShare < 1.0f)
			{
				Open = FQuat::Slerp(LidAt(*Pose.OldStand, 0.0, Lid), Open, Pose.NewShare);
			}
			const double Past = Name == Eyelids[0] || Name == Eyelids[1] ? Pose.Build->LidsPast.X : Pose.Build->LidsPast.Y;
			Output.Pose[Bone].SetRotation(FQuat::Slerp(Open, LidAt(*Pose.Blink, ShutAt, Lid), Pose.Lids * (1.0 + Past * FMath::Pow(Pose.Lids, 6.0))).GetNormalized());
		}
	}

	const double Beat = UE_DOUBLE_TWO_PI * Pose.Round;
	const double Walk = Pose.Move * (1.0 - Pose.Scamper);
	const double Run = Pose.Move * Pose.Scamper;
	const double Standing = StandingShare(Pose.Scamper);

	// Each foot lands a half round after the other. While it is up in between, so is the body when it scampers.
	const double SinceLanding = FMath::Frac(2.0 * Pose.Round) * 0.5;
	const double InAir = SinceLanding > Standing ? FMath::Sin(UE_DOUBLE_PI * (SinceLanding - Standing) / FMath::Max(0.5 - Standing, 0.01)) : 0.0;
	const double Hop = 0.022 * Pose.Build->StepsHigh * Run * InAir;
	const double Rock = (Walk * (7.0 + 5.0 * Pose.Stoop) + Run * 4.0) * FMath::Sin(Beat); // An old one waddles.
	const double Sway = (Walk * 6.0 + Run * 9.0) * FMath::Cos(Beat);
	const double Lean = Walk * 3.0 + Run * 11.0;

	// Where each foot goes, in centimetres from where it stands. On the ground it keeps still while the body passes over it.
	const double Planted = 1.0 - FMath::Clamp(FMath::Max3(Pose.Sit, Pose.Thrown, Pose.Curl), 0.0, 1.0);
	FVector FootGoes[2];
	const double LegLong = FMath::Sqrt(FMath::Square(Pose.Build->Leg) + FMath::Square(Pose.Build->AnkleAhead));
	double HipsHigh = 1000.0;
	for (int32 Side = 0; Side < 2; ++Side)
	{
		FootGoes[Side] = Pose.FootGoes[Side];
		const double High = FootGoes[Side].Z;
		const double Aside = FMath::Min(FVector2D(FootGoes[Side].X, FootGoes[Side].Y + Pose.Build->AnkleAhead).Size(), 0.9 * LegLong);
		FootGoes[Side].Z += 100.0 * Hop;
		HipsHigh = FMath::Min(HipsHigh, High + FMath::Sqrt(FMath::Square(LegNearlyStraight * LegLong) - FMath::Square(Aside)));
	}
	// The hips come down as far as the longer of the two steps needs, and up again over the leg that stands.
	const double Drop = Planted * FMath::Clamp(Pose.Build->Leg - HipsHigh, KneesSoft, Pose.Build->StepsDownMost);
	HipsDrop = Drop;
	const double Bob = Hop - 0.01 * Drop;

	// It stands with its weight on one leg for a while, and then on the other. Walking, its hips go over the foot that is down.
	const double Rests = Planted * (1.0 - Pose.Move) * (1.0 - Pose.Grip) * (1.0 - Pose.Cower);
	const double OnLeg = Rests * FMath::Tanh(2.4 * FMath::Sin(UE_DOUBLE_TWO_PI * 0.085 * Pose.Clock));
	const double Follows = Rests * FMath::Tanh(2.4 * FMath::Sin(UE_DOUBLE_TWO_PI * (0.085 * Pose.Clock - 0.035))); // The chest comes after the hips.
	const double OverFoot = Walk * FMath::Cos(UE_DOUBLE_TWO_PI * (Pose.Round - 0.5 * Standing));
	Bend(Pelvis, Around(Z, Sway) * Around(Y, Rock - 3.5 * OnLeg) * Around(X, 28.0 * Pose.Thrown), FVector(0.01 * (0.75 * OnLeg + 0.7 * OverFoot), 0.0, Bob));
	Bend(Spine, Around(Y, 2.0 * OnLeg + 1.5 * Follows));
	Bend(Chest, Around(Y, 2.5 * Follows) * Around(Z, 3.0 * Follows));
	Bend(Head, Around(Y, -2.5 * Follows));
	Bend(Spine, Around(Z, -Sway) * Around(X, -Lean - 20.0 * Pose.Stoop));
	Bend(Chest, Around(Z, -0.8 * Sway) * Around(Y, -0.6 * Rock));

	// When it starts, stops or turns, its upper body comes after its hips. The head stays more level, and the hands keep their hold.
	const auto Swings = [this](int32 Which, double Share)
	{
		return FQuat::MakeFromRotationVector(Share * (1.0 - Pose.Curl) * Pose.Swing[Which]); // The ground holds what swings when it lies.
	};
	const double Loose = (1.0 - Pose.Grip) * (1.0 - Pose.Carry);
	Bend(Spine, Swings(5, 0.6 * Loose));
	Bend(Chest, Swings(5, 0.4 * Loose));
	Bend(Head, Swings(5, -0.5 * Loose));

	// It looks round with its shoulders too, unless its hands have hold of something, or are on its own head.
	const double Shoulders = 0.34 * Loose * (1.0 - FMath::Max(FMath::Max3(Pose.Curl, Pose.Eat, Pose.Hug), FMath::Max(Pose.Wash, Pose.ScratchEar)));
	Bend(Spine, Around(Z, -0.4 * Shoulders * Pose.LookLeft));
	Bend(Chest, Around(Z, -0.6 * Shoulders * Pose.LookLeft));

	for (int32 Side = 0; Side < 2; ++Side)
	{
		// Sitting or thrown it has its legs out. Else they are set at the end, when the hips are where they will be.
		const double Kick = Pose.Thrown * (Side == 0 ? 50.0 : 35.0) + Pose.Sit * SitKick;
		Bend(Thighs[Side], Around(X, Kick) * (Around(Z, Sway) * Around(Y, Rock) * Around(X, 28.0 * Pose.Thrown)).Inverse());

		// Each arm goes with the other side's leg, and both fly up when it is thrown.
		const double Out = Side == 0 ? 1.0 : -1.0;
		const double Swing = -(1.0 - Pose.Carry) * (Walk * (16.0 - 9.0 * Pose.Stoop) + Run * 34.0) * FMath::Cos(UE_DOUBLE_TWO_PI * (Pose.Round + 0.5 * Side) - 0.5);
		Bend(Arms[Side], Around(X, Swing + 6.0 * Run) * Around(Y, -Out * (Run * 14.0 + Pose.Thrown * 75.0)));
		Bend(Hands[Side], Around(X, Run * 22.0));
		RestFingers(Output, FingerNames[Side], Pose.Build->PalmFaces[Side], 0.85, FMath::Lerp(16.0, 45.0, Run) * (Side == 1 ? 1.0 - Pose.Scold : 1.0));
	}

	// With nothing to do for them its arms hang down by its sides, with a soft bend.
	const double Busy = FMath::Max3(FMath::Max3(Pose.Grip, Pose.Carry, FMath::Max3(Pose.Eat, Pose.Push, Pose.Pull)), FMath::Max3(Pose.Grab, Pose.Hit, FMath::Max3(Pose.Talk, Pose.Wash, Pose.ScratchEar)),
		FMath::Max3(FMath::Max3(Pose.Peckish, Pose.Nurse, Pose.Cower), FMath::Max3(Pose.Court, Pose.Hug, FMath::Max3(Pose.Scold, Pose.Cheer, Pose.Wave)), FMath::Max3(Pose.Woo, Pose.Mourn, FMath::Max3(Pose.Thrown, Pose.Curl, Pose.Stretch))));
	const double Hang = (1.0 - FMath::Min(1.0, Busy)) * (1.0 - Run);
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const double Out = Side == 0 ? 1.0 : -1.0;
		Bend(Arms[Side], Around(Y, Out * Pose.Build->ArmsHang * Hang) * Around(X, -0.3 * Pose.Build->ArmsBend * Hang));
		Bend(Hands[Side], Around(X, Pose.Build->ArmsBend * Hang));
	}

	// The head stays level, and looks where its mind is.
	Bend(Neck, Around(Z, 0.8 * Sway - 0.35 * (1.0 - Shoulders) * Pose.LookLeft) * Around(Y, -0.4 * Rock) * Around(X, 0.6 * Lean + 17.0 * Pose.Stoop - 0.35 * Pose.LookDown));
	Bend(Head, Around(Z, -0.65 * (1.0 - Shoulders) * Pose.LookLeft) * Around(X, 0.4 * Lean - 0.65 * Pose.LookDown - 14.0 * Pose.Thrown));

	// What it does with its hands and its mouth.
	const double Chew = FMath::Sin(UE_DOUBLE_TWO_PI * 2.6 * Pose.Clock);
	const double Chat = FMath::Sin(UE_DOUBLE_TWO_PI * 3.1 * Pose.Clock);
	const double Puff = FMath::Sin(UE_DOUBLE_TWO_PI * 1.9 * Pose.Clock);
	const double Down = Pose.Eat * FMath::Lerp(16.0 + 14.0 * Pose.Effort, 3.0, Pose.Holds) + Pose.EatsLow * 12.0 * (1.0 - Pose.Effort) + Pose.Push * (8.0 + 14.0 * Pose.Effort) - Pose.Pull * (4.0 + 18.0 * Pose.Effort)
		+ Pose.Grab * (26.0 + 14.0 * Pose.Effort) + 30.0 * Pose.Crouch + Pose.Hit * 14.0 * Pose.Effort + Pose.Pant * (14.0 + 3.0 * Puff);
	Bend(Spine, Around(X, -0.6 * Down + 7.0 * Pose.Carry)); // It leans back against what it carries.
	Bend(Chest, Around(X, -0.4 * Down) * Around(Z, -22.0 * Pose.Hit * Pose.Effort));
	Bend(Head, Around(X, 0.45 * Down * (1.0 - Pose.Eat) + 3.5 * Pose.Eat * Chew - Pose.Holds * (6.0 + 9.0 * Pose.Effort) + 5.0 * Pose.Talk * Chat + 4.0 * Pose.Pant * Puff) * Around(Y, 4.0 * Pose.Talk * FMath::Sin(UE_DOUBLE_TWO_PI * 0.9 * Pose.Clock)));
	const double Both = Pose.Eat * FMath::Lerp(72.0 + 6.0 * Chew, 48.0 + 8.0 * Pose.Effort, Pose.Holds) - Pose.EatsLow * 34.0 + Pose.Push * (62.0 + 22.0 * Pose.Effort) + Pose.Pull * (80.0 - 26.0 * Pose.Effort) + Pose.Grab * (46.0 + 14.0 * Pose.Effort)
		+ Pose.Talk * (22.0 + 10.0 * Chat) + Pose.Pant * 12.0;
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const double Out = Side == 0 ? 1.0 : -1.0;
		// It strikes with its right hand, from above.
		const double Blow = Side == 1 ? Pose.Hit * (20.0 + 100.0 * Pose.Effort) : 0.0;
		Bend(Arms[Side], Around(Z, Out * (14.0 * (Pose.Eat + Pose.Grab) * (1.0 - Pose.Carry) + FMath::Lerp(42.0, 22.0, Pose.CarryWide) * Pose.Carry)) * Around(X, FMath::Lerp(Both + Blow, 62.0, Pose.Carry)));
		Bend(Hands[Side], Around(X, 38.0 * Pose.Eat * (1.0 - 0.8 * Pose.Holds) + 12.0 * Pose.Talk));
	}

	// Curled up to sleep, and a good stretch after it.
	Bend(Spine, Around(X, 10.0 * Pose.Stretch - 20.0 * Pose.Curl + 5.0 * Pose.Sit * (1.0 - Pose.Curl)));
	Bend(Chest, Around(X, 9.0 * Pose.Stretch - 14.0 * Pose.Curl));
	Bend(Head, Around(X, 14.0 * Pose.Stretch - 12.0 * Pose.Curl - 16.0 * Pose.Sit * (1.0 - Pose.Curl)) * Around(Y, -Pose.Build->HeadRests * Pose.Curl));
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const double Out = Side == 0 ? 1.0 : -1.0;
		Bend(Arms[Side], Around(Z, Out * 45.0 * Pose.Curl) * Around(X, 55.0 * Pose.Curl));
		Raise(Side, FVector(0.9 * Out, 0.05, 0.45), FVector(0.6 * Out, 0.05, 0.8), Pose.Stretch);
		Bend(Hands[Side], Around(X, 40.0 * Pose.Curl));
		Bend(Ears[Side], Around(Y, Out * (14.0 * Pose.Curl - 12.0 * Pose.Stretch)));
	}
	for (const FName& Part : Tail)
	{
		Bend(Part, Around(Z, Pose.Build->TailCurls * Pose.Curl) * Around(X, -8.0 * Pose.Stretch));
	}
	// It lies on its right side. That ear folds back along the ground, and does not go into it.
	Aim(Ears[1], Ears[3], FVector(0.1, -0.55, 0.8), Pose.Curl);

	// With nothing to do it washes its face, scratches an ear or sniffs at the ground.
	const double Scrub = FMath::Sin(UE_DOUBLE_TWO_PI * 1.6 * Pose.Clock);
	const double Itch = FMath::Sin(UE_DOUBLE_TWO_PI * 5.5 * Pose.Clock);
	const double Whiff = FMath::Sin(UE_DOUBLE_TWO_PI * 3.2 * Pose.Clock);
	Bend(Spine, Around(X, -5.0 * Pose.Wash - 17.0 * Pose.Sniff));
	Bend(Head, Around(X, -(9.0 + 3.0 * Scrub) * Pose.Wash - (15.0 - 3.0 * Whiff) * Pose.Sniff) * Around(Y, 4.0 * Scrub * Pose.Wash + Pose.EarSide * (20.0 + 1.5 * Itch) * Pose.ScratchEar));
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const double Out = Side == 0 ? 1.0 : -1.0;
		const double Itches = Out == Pose.EarSide ? Pose.ScratchEar : 0.0;
		Bend(Arms[Side], Around(Z, Out * 35.0 * Pose.Wash) * Around(X, (76.0 + 12.0 * Out * Scrub) * Pose.Wash - 14.0 * Pose.Sniff));
		Bend(Hands[Side], Around(X, 46.0 * Pose.Wash));
		Bend(Ears[Side], Around(Y, Out * (14.0 * Pose.Wash + (10.0 + 7.0 * Itch) * Itches - 8.0 * Pose.Sniff)));
		Bend(Feelers[Side], Around(X, -(14.0 + 5.0 * Whiff) * Pose.Sniff));
	}

	// These two show from far off what it wants.
	const double Rubs = UE_DOUBLE_TWO_PI * 0.9 * Pose.Clock;
	const double Loll = UE_DOUBLE_TWO_PI * 0.42 * Pose.Clock;
	const double Pang = Pose.Peckish * FMath::SmoothStep(0.1, 0.8, FMath::Sin(UE_DOUBLE_TWO_PI * 0.3 * Pose.Clock)); // It doubles over, and comes up again.
	Bend(Spine, Around(X, 6.0 * Pose.Peckish - 28.0 * Pang) * Around(Y, 5.0 * Pose.Peckish * FMath::Sin(Rubs) + 11.0 * Pose.Fidget * FMath::Sin(Loll)));
	Bend(Head, Around(X, 4.0 * Pose.Peckish - 8.0 * Pang + 12.0 * Pose.Fidget) * Around(Y, 15.0 * Pose.Fidget * FMath::Sin(Loll - 0.7)));
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const double Out = Side == 0 ? 1.0 : -1.0;
		const double Kicks = FMath::Max(0.0, Out * FMath::Sin(2.0 * Loll));
		Bend(Arms[Side], Around(Z, Pose.Peckish * (Out * 12.0 + 14.0 * FMath::Cos(Rubs))) * Around(X, Pose.Peckish * (14.0 + 13.0 * FMath::Sin(Rubs))));
		Bend(Ears[Side], Around(Y, Out * (10.0 * Pose.Peckish + 16.0 * Pang)));
		Bend(Thighs[Side], Around(X, 26.0 * Pose.Fidget * Pose.Sit * Kicks));
	}
	for (int32 Part = 0; Part < 4; ++Part)
	{
		Bend(Tail[Part], Around(Z, 14.0 * Pose.Fidget * FMath::Sin(2.0 * Loll - 0.6 * Part)));
	}

	// Sleepy it nods off, slowly down and quickly up.
	const double Dozing = FMath::Frac(Pose.Clock / 3.8);
	const double Sunk = Dozing < 0.85 ? FMath::SmoothStep(0.1, 0.8, Dozing) : 1.0 - FMath::SmoothStep(0.85, 0.93, Dozing);
	Bend(Spine, Around(X, Pose.Nod * (26.0 - 12.0 * Sunk)));
	Bend(Head, Around(X, Pose.Nod * (42.0 - 30.0 * Sunk)) * Around(Y, 9.0 * Pose.Nod * Sunk));

	Bend(Spine, Around(X, 5.0 * Pose.Yawn));
	Bend(Head, Around(X, 17.0 * Pose.Yawn));
	for (int32 Side = 0; Side < 2; ++Side)
	{
		Bend(Ears[Side], Around(Y, (Side == 0 ? -12.0 : 12.0) * Pose.Yawn));
	}

	// Hurt it holds its left side.
	Bend(Spine, Around(Y, 17.0 * Pose.Nurse));
	Bend(Chest, Around(Y, 9.0 * Pose.Nurse));
	Bend(Head, Around(X, 8.0 * Pose.Nurse) * Around(Y, 10.0 * Pose.Nurse));

	// Scared it looks one way, waits, and looks the other way.
	const double Glance = FMath::Clamp(3.0 * FMath::Sin(UE_DOUBLE_TWO_PI * 0.38 * Pose.Clock), -1.0, 1.0);
	const double Tremble = Pose.Cower * FMath::Sin(UE_DOUBLE_TWO_PI * 10.0 * Pose.Clock);
	Bend(Spine, Around(X, -20.0 * Pose.Cower) * Around(Y, 1.5 * Tremble));
	Bend(Chest, Around(X, -10.0 * Pose.Cower) * Around(Y, 1.5 * Tremble));
	Bend(Head, Around(Z, 34.0 * Pose.Cower * Glance) * Around(X, 22.0 * Pose.Cower));
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const double Out = Side == 0 ? 1.0 : -1.0;
		const double Holds = Side == 1 ? Pose.Nurse : 0.4 * Pose.Nurse;
		Bend(Arms[Side], Around(Z, Out * 52.0 * Holds) * Around(X, 40.0 * Holds));
		Bend(Ears[Side], Around(Y, Out * (20.0 * Pose.Nurse + 46.0 * Pose.Cower + 8.0 * Pose.Nod * Sunk)));
		Bend(Feelers[Side], Around(X, 24.0 * Pose.Cower));
	}

	// It rises a little with each breath.
	const double Rise = Pose.Breath * FMath::Lerp(2.4, 4.5, Pose.Deep);
	Bend(Chest, Around(X, Rise));
	Bend(Head, Around(X, -0.7 * Rise));

	// Towards the hand that scratches it, and away from one that slaps.
	const double Rub = FMath::Sin(UE_DOUBLE_TWO_PI * 1.3 * Pose.Clock);
	const double Shiver = Pose.Flinch * 2.0 * FMath::Sin(UE_DOUBLE_TWO_PI * 9.0 * Pose.Clock);
	Bend(Spine, Around(X, Pose.FromFront * (18.0 * Pose.Flinch - 5.0 * Pose.Enjoy)) * Around(Y, Pose.FromLeft * (9.0 * Pose.Enjoy - 12.0 * Pose.Flinch)));
	Bend(Chest, Around(X, -12.0 * Pose.Flinch) * Around(Y, Pose.FromLeft * (5.0 * Pose.Enjoy - 6.0 * Pose.Flinch) + Shiver));
	Bend(Head, Around(X, 9.0 * Pose.Enjoy - 20.0 * Pose.Flinch) * Around(Y, (Pose.FromLeft >= 0.0 ? 1.0 : -1.0) * Pose.Enjoy * (13.0 + 5.0 * Rub) + 9.0 * Pose.Listen)
		* Around(Z, 22.0 * Pose.FromLeft * Pose.Flinch));
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const double Out = Side == 0 ? 1.0 : -1.0;
		const double Free = 1.0 - Pose.Carry;
		Raise(Side, FVector(0.5 * Out, 0.95, 0.1), FVector(-0.1 * Out, 0.85, 0.6), Free * Pose.Flinch); // Both before its face.
		// Flat against a slap, loose under a scratch, up to listen.
		Bend(Ears[Side], Around(Y, Out * (48.0 * Pose.Flinch + 12.0 * Pose.Enjoy - 16.0 * Pose.Listen)));
		Bend(Feelers[Side], Around(X, 28.0 * Pose.Flinch - 10.0 * Pose.Listen));
	}
	for (int32 Part = 0; Part < 4; ++Part)
	{
		Bend(Tail[Part], Around(Z, 13.0 * Pose.Enjoy * FMath::Sin(UE_DOUBLE_TWO_PI * 2.2 * Pose.Clock - 0.6 * Part)));
	}

	// Two that court hold out their hands and sway together, nose to nose.
	Bend(Spine, Around(Y, 9.0 * Pose.Court * Pose.CourtSway) * Around(X, -5.0 * Pose.Court));
	Bend(Head, Around(Y, 12.0 * Pose.Court * Pose.CourtSway) * Around(X, 7.0 * Pose.Court));
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const double Out = Side == 0 ? 1.0 : -1.0;
		Bend(Arms[Side], Around(X, (1.0 - Pose.Carry) * Pose.Court * (58.0 + 9.0 * Out * Pose.CourtSway)));
		Bend(Ears[Side], Around(Y, -Out * 12.0 * Pose.Court));
		Bend(Feelers[Side], Around(X, -20.0 * Pose.Court));
	}
	for (int32 Part = 0; Part < 4; ++Part)
	{
		Bend(Tail[Part], Around(Z, 15.0 * Pose.Court * FMath::Sin(UE_DOUBLE_TWO_PI * 2.0 * Pose.Clock - 0.6 * Part)));
	}

	// A parent bends over its baby with its arms round it. The baby reaches up and buries its face.
	const double Over = Pose.Hug * Pose.HugDown;
	const double Under = Pose.Hug * (1.0 - Pose.HugDown);
	const double Pat = FMath::Sin(UE_DOUBLE_TWO_PI * 1.1 * Pose.Clock);
	Bend(Spine, Around(X, 6.0 * Over));
	Bend(Head, Around(X, 26.0 * Over - 4.0 * Under) * Around(Y, 17.0 * Over + 14.0 * Under)); // Cheek to cheek, and not one head in the other.
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const double Out = Side == 0 ? 1.0 : -1.0;
		const double Free = 1.0 - Pose.Carry;
		Bend(Arms[Side], Around(Z, Out * Free * (26.0 * Over + 14.0 * Under)) * Around(X, Free * ((52.0 + (Side == 0 ? 7.0 * Pat : 0.0)) * Over + 88.0 * Under)));
		Bend(Ears[Side], Around(Y, Out * 22.0 * Pose.Hug));
	}

	// It leans at a thief, shakes a fist and nods hard with every word.
	const double Shaken = FMath::Sin(UE_DOUBLE_TWO_PI * 3.4 * Pose.Clock);
	const double Scolds = Pose.Scold * (1.0 - Pose.Carry);
	Bend(Spine, Around(X, -9.0 * Pose.Scold));
	Bend(Head, Around(X, Pose.Scold * (5.0 + 5.0 * Shaken)));
	Raise(1, FVector(-0.95, 0.35, 0.1 + 0.1 * Shaken), FVector(-0.6, 0.4 + 0.35 * Shaken, 0.7), Scolds); // Beside its big head, not before its mouth, with the fist up.
	Bend(Arms[0], Around(Y, -26.0 * Scolds));
	for (const FName (&Names)[2] : FingerNames[1]) // The hand it shakes is a fist.
	{
		CurlFinger(Output, Names, Pose.Build->PalmFaces[1], 62.0 * Scolds, 78.0 * Scolds);
	}
	for (int32 Side = 0; Side < 2; ++Side)
	{
		Bend(Ears[Side], Around(Y, (Side == 0 ? -10.0 : 10.0) * Pose.Scold));
		Bend(Feelers[Side], Around(X, -16.0 * Pose.Scold));
	}

	// In play it throws out its arms.
	Bend(Head, Around(X, 8.0 * Pose.Cheer));
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const double Out = Side == 0 ? 1.0 : -1.0;
		Raise(Side, FVector(0.8 * Out, 0.35, 0.5), FVector(0.6 * Out, 0.3, 0.75), Pose.Cheer); // Beside its big head, and never before its face.
		Bend(Ears[Side], Around(Y, -Out * 14.0 * Pose.Cheer));
	}

	// It meets another: ears and feelers up, a quick nod or two, and a wave with a wagging tail for one it is fond of.
	const double Nods = 0.5 - 0.5 * FMath::Cos(UE_DOUBLE_TWO_PI * 1.6 * Pose.Clock);
	const double Waves = FMath::Sin(UE_DOUBLE_TWO_PI * 2.4 * Pose.Clock);
	Bend(Spine, Around(X, Pose.Greet * (2.0 - 7.0 * Nods)));
	Bend(Head, Around(X, Pose.Greet * (6.0 - 12.0 * Nods)) * Around(Y, 7.0 * Pose.Wave));
	const double Paw = Pose.Wave * (1.0 - Pose.Carry);
	Raise(1, FVector(-0.85, 0.35, 0.3 + 0.08 * Waves), FVector(-0.45 - 0.4 * Waves, 0.3, 0.85), Paw); // Beside its big head.
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const double Out = Side == 0 ? 1.0 : -1.0;
		Bend(Ears[Side], Around(Y, -Out * 18.0 * Pose.Greet));
		Bend(Feelers[Side], Around(X, -14.0 * Pose.Greet));
	}
	for (int32 Part = 0; Part < 4; ++Part)
	{
		Bend(Tail[Part], Around(Z, 15.0 * Pose.Wave * FMath::Sin(UE_DOUBLE_TWO_PI * 2.6 * Pose.Clock - 0.6 * Part)));
	}

	// It shows itself off: chest out, head high, ears and feelers wide, and struts on the spot with a sweeping tail.
	const double Struts = FMath::Sin(UE_DOUBLE_TWO_PI * 0.9 * Pose.Clock);
	Bend(Spine, Around(X, 9.0 * Pose.Woo) * Around(Y, 7.0 * Pose.Woo * Struts));
	Bend(Head, Around(X, 5.0 * Pose.Woo) * Around(Y, -10.0 * Pose.Woo * Struts));
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const double Out = Side == 0 ? 1.0 : -1.0;
		Bend(Arms[Side], Around(Y, -Out * (34.0 + 8.0 * Out * Struts) * Pose.Woo * (1.0 - Pose.Carry)));
		Bend(Ears[Side], Around(Y, -Out * 20.0 * Pose.Woo));
		Bend(Feelers[Side], Around(Y, Out * 12.0 * Pose.Woo) * Around(X, -12.0 * Pose.Woo));
	}
	for (int32 Part = 0; Part < 4; ++Part)
	{
		Bend(Tail[Part], Around(Z, 17.0 * Pose.Woo * FMath::Sin(UE_DOUBLE_TWO_PI * 0.9 * Pose.Clock - 0.5 * Part)));
	}

	// Old ears and feelers hang. When it walks it nods with every step.
	Bend(Head, Around(X, Pose.Stoop * (6.0 + 0.4 * FMath::Max(Pose.LookDown, 0.0) - 3.5 * Walk * (1.0 + FMath::Cos(2.0 * Beat)))));
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const double Out = Side == 0 ? 1.0 : -1.0;
		const double Hangs = Pose.Stoop * (1.0 - 0.7 * FMath::Max3(Pose.Listen, Pose.Greet, Pose.Flinch));
		Bend(Ears[Side], Around(Y, Out * 26.0 * Hangs));
		Bend(Feelers[Side], Around(X, 24.0 * Hangs));
	}

	// Over one that died its ears and feelers hang, and it holds its hands together. Its face still shows.
	Bend(Spine, Around(X, -4.0 * Pose.Mourn));
	Bend(Head, Around(X, 6.0 * Pose.Mourn));
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const double Out = Side == 0 ? 1.0 : -1.0;
		Bend(Arms[Side], Around(Z, Out * 38.0 * Pose.Mourn * (1.0 - Pose.Carry)) * Around(X, 34.0 * Pose.Mourn * (1.0 - Pose.Carry)));
		Bend(Ears[Side], Around(Y, Out * 30.0 * Pose.Mourn));
		Bend(Feelers[Side], Around(X, 30.0 * Pose.Mourn));
	}

	// What hangs or stands on it comes after.
	for (int32 Part = 0; Part < 4; ++Part)
	{
		const double Out = Part % 2 == 0 ? 1.0 : -1.0;
		Bend(Ears[Part], Swings(Part % 2, 0.5) * Around(Y, -Out * 10.0 * Pose.Thrown) * Around(X, 6.0 * Run));
		Bend(Feelers[Part], Swings(2 + Part % 2, 0.5) * Around(X, 7.0 * Run));
		Bend(Tail[Part], Swings(4, 0.1 + 0.1 * Part) * Around(Z, (Walk * 4.0 + Run * 3.0) * FMath::Sin(Beat - 0.7 * Part)));
	}

	// Whatever hangs on a bone grows with it.
	const auto Grow = [&Output, &Bones](const FName& Name, const FVector& Size)
	{
		const int32 Found = Bones.GetPoseBoneIndexForBoneName(Name);
		const FCompactPoseBoneIndex Bone = Found == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Found));
		if (Bone != INDEX_NONE)
		{
			Output.Pose[Bone].SetScale3D(Output.Pose[Bone].GetScale3D() * Size);
		}
	};
	for (int32 Side = 0; Side < 2; ++Side)
	{
		Grow(Ears[Side], FVector(Pose.EarSize));
		Grow(Feelers[Side], FVector(Pose.FeelerSize));
	}

	// The body's own bones stand with their Y up, so this is to the sides and to front and back.
	// Whatever hangs on the body, but for the legs, keeps its shape.
	const double Hips = Pose.Width * (1.0 + 0.07 * Pose.Belly);
	const FVector Wide(Hips, 1.0, Hips);
	const double Swell = 1.0 + 0.17 * Pose.Belly + Pose.Breath * FMath::Lerp(0.035, 0.065, Pose.Deep);
	const FVector Chestful(Swell, 1.0, Swell);
	const FVector Back = FVector::OneVector / (Wide * Chestful);
	Grow(Spine, Chestful);
	Grow(Pelvis, Wide);
	Grow(Neck, Back);
	Grow(Arms[0], Back);
	Grow(Arms[1], Back);
	Grow(Tail[0], FVector::OneVector / Wide * Pose.TailSize);
	Grow(Head, FVector(Pose.HeadSize));
	if (const double OnBelly = FMath::Max3(Pose.Peckish, Pose.Nurse, Pose.Cower); Pose.Grip <= 0.001 && OnBelly > FMath::Max(Pose.Wash, 0.001))
	{
		// Hungry it rubs its empty belly round and round with both hands. Hurt it holds its left side, the right hand laid across.
		// Scared it clutches both hands to its chest, one above the other.
		const double Hurts = Pose.Nurse / (Pose.Peckish + Pose.Nurse + Pose.Cower);
		const double Clutches = Pose.Cower / (Pose.Peckish + Pose.Nurse + Pose.Cower);
		Pose.Grip = OnBelly;
		Pose.GripLeft = 1.0;
		Pose.GripShape = EWembitGripShape::Belly;
		Pose.GripRound = Pose.Build->BellyRound;
		Pose.GripTall = OwnTorsoTall;
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const double Goes = Rubs + (Side == 0 ? 0.0 : UE_DOUBLE_PI);
			Pose.GripAt[Side] = FMath::Lerp(FMath::Lerp(30.0 + 9.0 * FMath::Cos(Goes), Side == 0 ? 46.0 : 12.0, Hurts), 24.0, Clutches);
			Pose.GripOut[Side] = (Side == 0 ? Pose.Build->SideRound : -0.8) * Hurts - 1.7 * Clutches; // Up there the body is not so wide.
			Pose.GripLow[Side] = FMath::Lerp(FMath::Lerp(0.30 + 0.17 * FMath::Sin(Goes), Side == 0 ? 0.36 : 0.24, Hurts), Side == 0 ? -0.30 : -0.16, Clutches);
		}
		Pose.GripAway = 0.0;
		Pose.GripAtMouth = 0.0;
		Pose.bGripStays = true;
	}
	else if (const double OnHead = FMath::Max(Pose.Wash, Pose.ScratchEar); Pose.Grip <= 0.001 && OnHead > 0.001)
	{
		// Both hands wash its face, or one scratches below an ear.
		Pose.Grip = OnHead;
		Pose.GripEar = Pose.ScratchEar > Pose.Wash ? Pose.EarSide : 0.0;
		Pose.GripLeft = Pose.GripEar < 0.0 ? 0.0 : 1.0;
		Pose.GripShape = EWembitGripShape::Face;
		Pose.GripRound = Pose.Build->FaceRound * Pose.HeadSize;
		Pose.GripTall = Pose.Build->FaceTall * Pose.HeadSize;
		Pose.GripAway = 0.0;
		Pose.GripAtMouth = 0.0;
		Pose.bGripStays = true;
	}
	if (Pose.Grip > 0.001)
	{
		TakeHold(Output);
	}
	else
	{
		Folds = 0.0;
		Crouches = 0.0;
		Turns = 0.0;
	}
	Seconds = 0.0;
	PlantFeet(Output, FootGoes, Planted);
	return true;
}

void FSimWembitAnimProxy::PlantFeet(FPoseContext& Output, const FVector (&Goes)[2], double Planted) const
{
	static const FName LegNames[2][3] = { { "thigh_l", "calf_l", "foot_l" }, { "thigh_r", "calf_r", "foot_r" } };
	if (Planted < 0.001)
	{
		return;
	}
	const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const FCompactPoseBoneIndex Thigh = FindBone(Output, LegNames[Side][0]);
		const FCompactPoseBoneIndex Calf = FindBone(Output, LegNames[Side][1]);
		const FCompactPoseBoneIndex Foot = FindBone(Output, LegNames[Side][2]);
		if (Thigh == INDEX_NONE || Calf == INDEX_NONE || Foot == INDEX_NONE)
		{
			continue;
		}
		const FVector Hip = WholeOf(Output, Thigh).GetLocation();
		const FTransform Was = WholeOf(Output, Foot);
		FVector Rest = RestOf(Output, Foot);
		Rest.X *= Pose.Width;
		const FVector Goal = FMath::Lerp(Was.GetLocation(), Rest + Goes[Side], Planted);
		FQuat Flat = FQuat::Identity; // As the foot stands at rest.
		for (FCompactPoseBoneIndex Bone = Foot; Bone != INDEX_NONE; Bone = Bones.GetParentBoneIndex(Bone))
		{
			Flat = Bones.GetRefPoseTransform(Bone).GetRotation() * Flat;
		}
		const FQuat Sole = FQuat::Slerp(Was.GetRotation(), Around(FVector::ZAxisVector, Pose.FootTurn[Side]) * Around(FVector::XAxisVector, Pose.FootPitch[Side]) * Flat, Planted).GetNormalized();
		FVector To = Goal;
		for (int32 Try = 0; Try < 3; ++Try)
		{
			const FVector Knee = WholeOf(Output, Calf).GetLocation();
			const FVector Ankle = WholeOf(Output, Foot).GetLocation();
			const double Upper = FVector::Dist(Hip, Knee);
			const double Lower = FVector::Dist(Knee, Ankle);
			const FVector Line = (To - Hip).GetSafeNormal(UE_SMALL_NUMBER, -FVector::ZAxisVector);
			const double Far = FMath::Clamp(FVector::Dist(To, Hip), FMath::Abs(Upper - Lower) + 0.3, (Upper + Lower) * 0.998);
			const FVector Points = FVector(Side == 0 ? 0.25 : -0.25, 1.0, 0.0); // The knees bend ahead, and a little out.
			const FVector Bent = (Points - Line * (Points | Line)).GetSafeNormal(UE_SMALL_NUMBER, FVector::YAxisVector);
			const double Along = (FMath::Square(Upper) - FMath::Square(Lower) + FMath::Square(Far)) / (2.0 * Far);
			const FVector Joint = Hip + Line * Along + Bent * FMath::Sqrt(FMath::Max(0.0, FMath::Square(Upper) - FMath::Square(Along)));
			TurnWhole(Output, Thigh, FQuat::FindBetweenVectors(Knee - Hip, Joint - Hip));
			const FVector KneeNow = WholeOf(Output, Calf).GetLocation();
			const FVector AnkleNow = WholeOf(Output, Foot).GetLocation();
			TurnWhole(Output, Calf, FQuat::FindBetweenVectors(AnkleNow - KneeNow, Hip + Line * Far - KneeNow));
			const FVector Missed = Goal - WholeOf(Output, Foot).GetLocation(); // A wide body bends its bones' places a little.
			if (Missed.SizeSquared() < 1.0e-4)
			{
				break;
			}
			To += Missed;
		}
		Output.Pose[Foot].SetRotation((AboveOf(Output, Foot).Inverse() * Sole).GetNormalized());
	}
}

void FSimWembitAnimProxy::PostEvaluate(UAnimInstance* Instance)
{
	FAnimInstanceProxy::PostEvaluate(Instance);
	USimWembitAnim* Anim = CastChecked<USimWembitAnim>(Instance);
	Anim->GripMiddle = GripMiddle;
	Anim->GripFromHands[0] = GripFromHands[0];
	Anim->GripFromHands[1] = GripFromHands[1];
}

void FSimWembitAnimProxy::TakeHold(FPoseContext& Output)
{
	static const FName ArmNames[2][3] = { { "upperarm_l", "lowerarm_l", "hand_l" }, { "upperarm_r", "lowerarm_r", "hand_r" } };
	const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
	const auto Find = [&Bones](const FName& Name)
	{
		const int32 Found = Bones.GetPoseBoneIndexForBoneName(Name);
		return Found == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Found));
	};
	const auto Whole = [&Output, &Bones](FCompactPoseBoneIndex Bone)
	{
		FTransform At = Output.Pose[Bone];
		for (FCompactPoseBoneIndex Parent = Bones.GetParentBoneIndex(Bone); Parent != INDEX_NONE; Parent = Bones.GetParentBoneIndex(Parent))
		{
			At = At * Output.Pose[Parent];
		}
		return At;
	};
	const FCompactPoseBoneIndex Chest = Find("spine_02");
	const FCompactPoseBoneIndex Head = Find("head");
	FCompactPoseBoneIndex Arm[2][3] = { { Find(ArmNames[0][0]), Find(ArmNames[0][1]), Find(ArmNames[0][2]) }, { Find(ArmNames[1][0]), Find(ArmNames[1][1]), Find(ArmNames[1][2]) } };
	if (Chest == INDEX_NONE || Head == INDEX_NONE || Arm[0][0] == INDEX_NONE || Arm[0][1] == INDEX_NONE || Arm[0][2] == INDEX_NONE
		|| Arm[1][0] == INDEX_NONE || Arm[1][1] == INDEX_NONE || Arm[1][2] == INDEX_NONE)
	{
		return;
	}

	// The model stands with its Z up. The Z of its chest and of its head points ahead.
	FVector Up = FVector::ZAxisVector;
	const FTransform ChestAt = Whole(Chest);
	FTransform HeadAt = Whole(Head);
	FVector Ahead = ChestAt.GetUnitAxis(EAxis::Z).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::YAxisVector);
	const bool bBelly = Pose.GripShape == EWembitGripShape::Belly;
	const double Swells = bBelly ? ChestAt.GetScale3D().Z : 1.0;
	const double Round = FMath::Max(Pose.GripRound * Swells, 1.0);
	const double Tall = FMath::Max(Pose.GripTall, 1.0);

	// Before the belly, or with its upper edge at the lips.
	FVector Middle = ChestAt.GetLocation() + Ahead * (Pose.Build->BellyAhead * ChestAt.GetScale3D().Z + (1.0 - SinksIn) * Round) - Up * Pose.Build->HugsBelow;
	Middle.Z = FMath::Max(FMath::Min(Middle.Z, ChestAt.GetLocation().Z + Pose.Build->ChinAbove - Tall), Tall + 0.6); // A baby holds a big one just off the ground.
	const FVector Belly = Middle;
	const FVector Lips = HeadAt.GetLocation() + Pose.HeadSize * (Pose.Build->MouthAhead * HeadAt.GetUnitAxis(EAxis::Z) - Pose.Build->MouthAbove * HeadAt.GetUnitAxis(EAxis::Y));
	const FVector Eats = Lips + Ahead * BitesAhead * Round - Up * (BitesBelow * Tall + BetweenBites * (1.0 - Pose.Effort));
	Middle = FMath::Lerp(Middle, Eats, Pose.GripAtMouth);
	if (Pose.GripAway > 0.0)
	{
		// Up first, and then in to the body. It turns to a thing that does not lie straight ahead.
		const FVector Lies = Pose.GripLies + Pose.GripAside;
		const double Rise = Pose.GripAway * Pose.GripAway * (3.0 - 2.0 * Pose.GripAway);
		Middle = FVector(FMath::Lerp(Middle.X, Lies.X, Pose.GripAway), FMath::Lerp(Middle.Y, Lies.Y, Pose.GripAway), FMath::Lerp(Middle.Z, Lies.Z, Rise));
		Ahead = (Middle - ChestAt.GetLocation()).GetSafeNormal2D(UE_SMALL_NUMBER, Ahead);
	}
	const bool bFlat = Pose.GripShape == EWembitGripShape::Flat;
	if (bFlat)
	{
		Ahead = -Pose.GripFaces.GetSafeNormal2D(UE_SMALL_NUMBER, -Ahead);
	}
	if (bBelly)
	{
		// Its own body leans, and the hands go with it.
		Up = -ChestAt.GetUnitAxis(EAxis::Y);
		Ahead = ChestAt.GetUnitAxis(EAxis::Z);
		Middle = ChestAt.GetLocation() - Up * OwnTorsoBelow + Ahead * Pose.Build->TorsoAhead * Swells;
	}
	const FVector Left = FVector::CrossProduct(Ahead, Up);
	if (bBelly)
	{
		Ahead = -Ahead; // It is reached from the front.
	}
	const bool bFace = Pose.GripShape == EWembitGripShape::Face;
	if (bFace)
	{
		Middle = HeadAt.GetLocation() - Pose.HeadSize * Pose.Build->FaceAbove * HeadAt.GetUnitAxis(EAxis::Y);
		Ahead = -HeadAt.GetUnitAxis(EAxis::Z).GetSafeNormal2D(UE_SMALL_NUMBER, Ahead); // It is reached from the front.
	}
	const double Ear = bFace ? Pose.GripEar : 0.0;
	const double Rubs = FMath::Sin(UE_DOUBLE_TWO_PI * (Ear != 0.0 ? 5.5 : 1.6) * Pose.Clock);
	double EarLow = EarLowest; // As GripUnder. The hand goes as high as its arm gets it.
	const double Least = bFace ? 24.0 : FMath::Min3(LeastRound, Pose.GripWithin < FarRound ? PushRound : LeastRound, 0.7 * Pose.GripWithin);
	const double UnderAll = Pose.bGripStays ? Pose.GripUnder : Pose.GripShape != EWembitGripShape::Round ? 0.0 : UnderIt;
	struct FReach
	{
		FVector Touch;
		FVector Outward;
		FVector Wrist;
		FQuat Hand;
		double Far = 0.0; // From the shoulder to the wrist.
	};
	FTransform Shoulder[2], Elbow[2], Wrist[2];
	double UpperLong[2], LowerLong[2], Most[2];
	const auto FindArms = [&]()
	{
	for (int32 Side = 0; Side < 2; ++Side)
	{
		Shoulder[Side] = Whole(Arm[Side][0]);
		Elbow[Side] = Whole(Arm[Side][1]);
		Wrist[Side] = Whole(Arm[Side][2]);
		UpperLong[Side] = FVector::Dist(Shoulder[Side].GetLocation(), Elbow[Side].GetLocation());
		LowerLong[Side] = FVector::Dist(Elbow[Side].GetLocation(), Wrist[Side].GetLocation());
		Most[Side] = (UpperLong[Side] + LowerLong[Side]) * ArmNearlyStraight;
	}
	};
	FindArms();
	// The hand that lies on the thing so many degrees round from the body.
	const auto Lay = [&](int32 Side, double Degrees, double Roll = 0.0)
	{
		const double Out = Side == 0 ? 1.0 : -1.0;
		const double Turn = FMath::DegreesToRadians(Degrees);
		const double Under = Ear != 0.0 ? EarLow + 0.07 * Rubs : bFace ? 0.38 + 0.2 * Out * Rubs : bBelly ? Pose.GripLow[Side] : UnderAll; // One hand rubs up while the other rubs down.
		const FVector Way = (Left * Out * FMath::Sin(Turn) - Ahead * FMath::Cos(Turn) - Up * Under).GetSafeNormal();
		const double Wide = Round + (bBelly ? Pose.GripOut[Side] : Ear != 0.0 ? -Pose.Build->TempleIn : 0.0);
		const FVector Touch = Middle + (bFlat ? Left * Out * FlatApart : FVector(Way.X * Wide, Way.Y * Wide, Way.Z * Tall));
		const FVector Outward = bFlat ? -Ahead : FVector(Way.X / Round, Way.Y / Round, Way.Z / Tall).GetSafeNormal();
		// The fingers go on round it, and a little up.
		const FVector Onward = bBelly ? Up * 0.5 - Left * Out * FMath::Cos(Turn) - Ahead * FMath::Sin(Turn) // Across the belly they point to each other.
			: Left * Out * FMath::Cos(Turn) + Ahead * FMath::Sin(Turn) + Up * (Ear != 0.0 ? 0.5 : bFace || Pose.GripWithin < FarRound ? 1.6 : 0.35); // Against a thing they point up, and at its own head back to the ear.
		const FQuat Own = FRotationMatrix::MakeFromXZ(Pose.Build->PalmFaces[Side], Pose.Build->FingersPoint[Side]).ToQuat();
		const FQuat Wanted = Around(Outward, Roll) * FRotationMatrix::MakeFromXZ(-Outward, Onward).ToQuat();
		FReach Reach;
		Reach.Touch = Touch;
		Reach.Outward = Outward;
		Reach.Hand = (Wanted * Own.Inverse()).GetNormalized();
		Reach.Wrist = Touch - Reach.Hand.RotateVector(Pose.Build->PalmAt[Side]);
		Reach.Far = FVector::Dist(Reach.Wrist, Shoulder[Side].GetLocation());
		return Reach;
	};

	// What is out of reach it bends to: it folds at the hips and the back, lets itself down on its knees and turns
	// the shoulder of a single hand ahead. To its own face and mouth the head comes down.
	const FCompactPoseBoneIndex Trunk[3] = { Find("pelvis"), Find("spine_01"), Chest };
	const FCompactPoseBoneIndex Nape = Find("neck_01");
	const bool bBodyGoes = !bFace && !bBelly && (Pose.bGripStays || Pose.GripAway > 0.0) && Trunk[0] != INDEX_NONE && Trunk[1] != INDEX_NONE;
	double Folded = 0.0, Crouched = 0.0, Turned = 0.0, Nodded = 0.0;
	FVector FoldWay = FoldsTo;
	const auto BendBody = [&](double Fold, double Down, double Turn, const FVector& Flat)
	{
		const FVector Hinge = FVector::CrossProduct(Up, Flat);
		TurnWhole(Output, Trunk[0], Around(Hinge, 0.3 * Fold));
		TurnWhole(Output, Trunk[1], Around(Hinge, 0.4 * Fold));
		TurnWhole(Output, Chest, Around(Up, -Turn) * Around(Hinge, 0.3 * Fold)); // Its right shoulder comes ahead.
		TurnWhole(Output, Nape, Around(Hinge, -0.45 * Fold) * Around(Up, 0.6 * Turn));
		TurnWhole(Output, Head, Around(Hinge, -0.2 * Fold) * Around(Up, 0.4 * Turn));
		// The hips go back as the shoulders go ahead, or it would fall over.
		Output.Pose[Trunk[0]].AddToTranslation(AboveOf(Output, Trunk[0]).UnrotateVector(-Up * Down - Flat * 0.03 * Fold));
	};
	const FCompactPoseBoneIndex Bends[5] = { Trunk[0], Trunk[1], Chest, Nape, Head };
	FTransform Unbent[5];
	for (int32 Part = 0; Part < 5 && bBodyGoes; ++Part)
	{
		Unbent[Part] = Output.Pose[Bends[Part]];
	}
	for (int32 Try = 0; Try < 10; ++Try)
	{
		const FReach Tried[2] = { Lay(0, Least), Lay(1, Least) };
		const double Lacks[2] = { Pose.GripLeft > 0.5 ? Tried[0].Far - Most[0] : -1.0, Ear > 0.0 ? -1.0 : Tried[1].Far - Most[1] };
		const double Short = FMath::Max(Lacks[0], Lacks[1]);
		if (Short <= 0.02)
		{
			break;
		}
		if (bBodyGoes)
		{
			const FVector Way = Pose.GripLeft > 0.5 ? 0.5 * (Tried[0].Wrist + Tried[1].Wrist - Shoulder[0].GetLocation() - Shoulder[1].GetLocation()) : Tried[1].Wrist - Shoulder[1].GetLocation();
			if (Try == 0)
			{
				FoldWay = Way.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::YAxisVector);
				FoldWay = FoldWay.Y < 0.3 ? FVector::YAxisVector : FoldWay; // It never bends over backwards.
			}
			const double Low = FMath::Clamp(-Way.GetSafeNormal().Z, 0.0, 1.0);
			const double Fold = Way.Y < 0.0 ? 0.0 : FMath::Min(FMath::RadiansToDegrees(Short / 11.0), FoldsMost * Pose.Grip - Folded);
			const double Down = FMath::Min(0.6 * Short * Low, FMath::Max(0.0, Pose.Build->CrouchesMost - HipsDrop) * Pose.Grip - Crouched);
			const double Turn = Pose.GripLeft > 0.5 ? 0.0 : FMath::Min(FMath::RadiansToDegrees(0.5 * Short / 5.5), TurnsMost * Pose.Grip - Turned);
			if (Fold < 0.05 && Down < 0.01 && Turn < 0.05)
			{
				break; // It can do no more.
			}
			BendBody(Fold, Down, Turn, FoldWay);
			Folded += Fold;
			Crouched += Down;
			Turned += Turn;
		}
		else if ((bFace && Ear == 0.0) || Pose.GripAtMouth > 0.01)
		{
			const double Nods = FMath::Min(FMath::RadiansToDegrees(Short / 11.0), NodsMost * (bFace ? Pose.Grip : Pose.GripAtMouth) - Nodded);
			if (Nods < 0.05)
			{
				break;
			}
			TurnWhole(Output, Nape, Around(FVector::XAxisVector, -0.5 * Nods));
			TurnWhole(Output, Head, Around(FVector::XAxisVector, -0.5 * Nods));
			Nodded += Nods;
			HeadAt = Whole(Head);
			if (bFace)
			{
				Middle = HeadAt.GetLocation() - Pose.HeadSize * Pose.Build->FaceAbove * HeadAt.GetUnitAxis(EAxis::Y);
				Ahead = -HeadAt.GetUnitAxis(EAxis::Z).GetSafeNormal2D(UE_SMALL_NUMBER, Ahead);
			}
			else
			{
				const FVector LipsNow = HeadAt.GetLocation() + Pose.HeadSize * (Pose.Build->MouthAhead * HeadAt.GetUnitAxis(EAxis::Z) - Pose.Build->MouthAbove * HeadAt.GetUnitAxis(EAxis::Y));
				Middle = FMath::Lerp(Belly, LipsNow + Ahead * BitesAhead * Round - Up * (BitesBelow * Tall + BetweenBites * (1.0 - Pose.Effort)), Pose.GripAtMouth);
			}
		}
		else
		{
			break;
		}
		FindArms();
	}

	if (bBodyGoes)
	{
		for (int32 Part = 0; Part < 5; ++Part)
		{
			Output.Pose[Bends[Part]] = Unbent[Part];
		}
		Folds = FMath::FInterpTo(Folds, Folded, Seconds, BodyFollows);
		Crouches = FMath::FInterpTo(Crouches, Crouched, Seconds, BodyFollows);
		Turns = FMath::FInterpTo(Turns, Turned, Seconds, BodyFollows);
		FoldsTo = FMath::VInterpTo(FoldsTo, FoldWay, Seconds, BodyFollows).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::YAxisVector);
		BendBody(Folds, Crouches, Turns, FoldsTo);
		FindArms();
	}

	// What its arms cannot get round comes to them, deeper into the fur.
	for (int32 Try = 0; Try < 4 && !Pose.bGripStays; ++Try)
	{
		const double Short = FMath::Max(Lay(0, Least).Far - Most[0], Lay(1, Least).Far - Most[1]);
		if (Short <= 0.0)
		{
			break;
		}
		const FVector Between = 0.5 * (Shoulder[0].GetLocation() + Shoulder[1].GetLocation());
		Middle += (Between - Middle).GetSafeNormal() * Short * 1.15;
	}
	GripMiddle = Middle;

	for (int32 Side = 0; Side < 2; ++Side)
	{
		// As far round as this arm gets without much of a stretch.
		const double Share = Side == 0 ? Pose.Grip * Pose.GripLeft : Ear > 0.0 ? 0.0 : Pose.Grip;
		if (Share < 0.001)
		{
			continue;
		}
		double Low = bBelly ? FMath::Max(Pose.GripAt[Side], 45.0) : Least; // From its side towards the front, as far as the arm gets.
		if (Ear != 0.0)
		{
			double Highest = EarHighest;
			for (int32 Try = 0; Try < 10; ++Try)
			{
				const double Now = EarLow;
				EarLow = 0.5 * (Now + Highest);
				if (Lay(Side, EarRound).Far > Most[Side])
				{
					Highest = EarLow;
					EarLow = Now;
				}
			}
			Low = EarRound;
		}
		double High = bBelly ? Pose.GripAt[Side] : bFace ? 39.0 + 7.0 * (Side == 0 ? Rubs : -Rubs) : Pose.GripWithin;
		for (int32 Try = 0; Try < 12 && Ear == 0.0; ++Try)
		{
			const double Half = 0.5 * (Low + High);
			(Lay(Side, Half).Far <= Most[Side] ? Low : High) = Half;
		}
		// The arm that brings the hand there, with the elbow swung round by so many degrees.
		struct FArm
		{
			FVector From;
			FVector Joint;
			FQuat Upper;
			FQuat Lower;  // As the elbow alone would have it.
			FVector To;   // Where the hand comes. That is as far as the arm is long.
			double Twist; // Degrees that the hand is turned further about the forearm,
			double Bent;  // and that the wrist bends.
			FQuat Hand;   // With no more than a wrist gives.
		};
		const FQuat LowerRest = Bones.GetRefPoseTransform(Arm[Side][1]).GetRotation();
		const FQuat HandRest = Bones.GetRefPoseTransform(Arm[Side][2]).GetRotation();
		const FVector UpperAlong = Bones.GetRefPoseTransform(Arm[Side][1]).GetTranslation().GetSafeNormal();
		const FVector LowerAlong = Bones.GetRefPoseTransform(Arm[Side][2]).GetTranslation().GetSafeNormal();
		const auto Bring = [&](const FVector& To, const FQuat& Hand, double Swivel, double UpperTwist)
		{
			FArm Made;
			Made.From = Shoulder[Side].GetLocation();
			const double Upper = UpperLong[Side];
			const double Lower = LowerLong[Side];
			const double Reached = FMath::Clamp(FVector::Dist(To, Made.From), FMath::Abs(Upper - Lower) + 0.05, (Upper + Lower) * ArmNearlyStraight);
			const FVector Line = (To - Made.From).GetSafeNormal();
			Made.To = Made.From + Line * Reached;
			const FVector Hangs = Left * (Side == 0 ? 1.0 : -1.0) - Up * 0.8 - Ahead * 0.3; // The elbow is out and down.
			const FVector Was = Elbow[Side].GetLocation() - Shoulder[Side].GetLocation();
			const FVector Bent = FMath::Lerp((Was - Line * (Was | Line)).GetSafeNormal(), Around(Line, Swivel).RotateVector((Hangs - Line * (Hangs | Line)).GetSafeNormal()), Share).GetSafeNormal();
			const double Along = (FMath::Square(Upper) - FMath::Square(Lower) + FMath::Square(Reached)) / (2.0 * Reached);
			Made.Joint = Made.From + Line * Along + Bent * FMath::Sqrt(FMath::Max(0.0, FMath::Square(Upper) - FMath::Square(Along)));

			const FVector UpperWay = (Made.Joint - Made.From).GetSafeNormal();
			const FVector LowerWay = (Made.To - Made.Joint).GetSafeNormal();
			Made.Upper = (Around(UpperWay, UpperTwist) * FQuat::FindBetweenNormals(Shoulder[Side].GetRotation().RotateVector(UpperAlong), UpperWay) * Shoulder[Side].GetRotation()).GetNormalized();
			const FQuat Own = Made.Upper * LowerRest;
			Made.Lower = (FQuat::FindBetweenNormals(Own.RotateVector(LowerAlong), LowerWay) * Own).GetNormalized();
			const FQuat Natural = Made.Lower * HandRest;
			FQuat Swing, Twist;
			(Hand * Natural.Inverse()).GetNormalized().ToSwingTwist(LowerWay, Swing, Twist);
			Made.Twist = FMath::RadiansToDegrees(Twist.GetTwistAngle(LowerWay));
			Made.Twist = FMath::UnwindDegrees(Made.Twist);
			Swing.EnforceShortestArcWith(FQuat::Identity);
			Made.Bent = FMath::RadiansToDegrees(Swing.GetAngle());
			Made.Hand = Hand;
			if (Made.Bent > WristGives)
			{
				Made.Hand = (FQuat::Slerp(FQuat::Identity, Swing, WristGives / Made.Bent) * Twist * Natural).GetNormalized();
			}
			return Made;
		};

		// The hand may lie turned on the thing, and the elbow may swing, for a wrist and an arm that are at ease.
		double Roll = 0.0;
		double Swivel = 0.0;
		double All = 0.0;
		for (int32 R = -4; R <= 4; ++R)
		{
			const FReach Tried = Lay(Side, Low, 18.0 * R);
			for (int32 S = -3; S <= 3; ++S)
			{
				const FArm Made = Bring(Tried.Wrist, Tried.Hand, 22.0 * S, 0.0);
				const double Cost = FMath::Square(Made.Bent / WristEasy) + FMath::Square(Made.Twist / TwistEasy) + FMath::Square(18.0 * R / RollEasy) + FMath::Square(22.0 * S / SwivelEasy);
				const double Weight = FMath::Exp(-3.0 * Cost); // All of them count a little, so that it never jumps from one to another.
				Roll += Weight * 18.0 * R;
				Swivel += Weight * 22.0 * S;
				All += Weight;
			}
		}
		Roll = All > UE_DOUBLE_SMALL_NUMBER ? Roll / All : 0.0;
		Swivel = All > UE_DOUBLE_SMALL_NUMBER ? Swivel / All : 0.0;
		FReach Reach = Lay(Side, Low, Roll);
		for (int32 Try = 0; Try < 3; ++Try)
		{
			// What the wrist does not give, the hand gives: it tips, with its palm still on the thing.
			Reach.Hand = Bring(Reach.Wrist, Reach.Hand, Swivel, 0.0).Hand;
			Reach.Wrist = Reach.Touch - Reach.Hand.RotateVector(Pose.Build->PalmAt[Side]);
		}
		GripFromHands[Side] = Reach.Hand.UnrotateVector(Middle - Reach.Wrist);
		const FVector To = FMath::Lerp(Wrist[Side].GetLocation(), Reach.Wrist, Share);
		const FQuat Hand = FQuat::Slerp(Wrist[Side].GetRotation(), Reach.Hand, Share).GetNormalized();
		const FArm Made = Bring(To, Hand, Swivel, 0.5 * Bring(To, Hand, Swivel, 0.0).Twist); // The whole arm shares the twist.
		const FQuat LowerTurn = (Around((Made.To - Made.Joint).GetSafeNormal(), Made.Twist) * Made.Lower).GetNormalized();
		const FTransform ArmsAt[3] = { FTransform(Made.Upper, Made.From, Shoulder[Side].GetScale3D()), FTransform(LowerTurn, Made.Joint, Elbow[Side].GetScale3D()), FTransform(Hand, Made.To, Wrist[Side].GetScale3D()) };
		Reach.Wrist = FMath::Lerp(Reach.Wrist, Made.To, Share);
		for (int32 Part = 0; Part < 3; ++Part)
		{
			const FTransform Above = Part == 0 ? Whole(Bones.GetParentBoneIndex(Arm[Side][0])) : ArmsAt[Part - 1];
			FTransform& At = Output.Pose[Arm[Side][Part]];
			At.SetRotation((Above.GetRotation().Inverse() * ArmsAt[Part].GetRotation()).GetNormalized());
		}

		// Each finger closes until it meets the thing: first at its knuckle, and then its tip.
		const auto OffSkin = [&](const FVector& InHand)
		{
			const FVector At = Reach.Wrist + Reach.Hand.RotateVector(InHand * Wrist[Side].GetScale3D()) - Middle;
			if (bFlat)
			{
				return -(At | Ahead) - Pose.Build->FingerThick;
			}
			const double Wide = Round + (bBelly ? Pose.GripOut[Side] : Ear != 0.0 ? -Pose.Build->TempleIn : 0.0);
			const FVector Part(At.X / Wide, At.Y / Wide, At.Z / Tall);
			const double Size = FMath::Max(Part.Size(), 0.01);
			return Size * (Size - 1.0) / FVector(Part.X / Wide, Part.Y / Wide, Part.Z / Tall).Size() - Pose.Build->FingerThick;
		};
		const auto CloseUntil = [](const auto& Off)
		{
			double Open = FingerOpens;
			double Nearest = Open;
			double Closest = Off(Open);
			while (Open < FingerCloses && Off(Open + 5.0) > 0.0)
			{
				Open += 5.0;
				if (Off(Open) < Closest)
				{
					Closest = Off(Open);
					Nearest = Open;
				}
			}
			if (Open >= FingerCloses)
			{
				return Nearest; // Too short to touch it.
			}
			double Shut = Open + 5.0;
			for (int32 Try = 0; Try < 5; ++Try)
			{
				const double Half = 0.5 * (Open + Shut);
				(Off(Half) > 0.0 ? Open : Shut) = Half;
			}
			return FMath::Min(Open, FingerCloses);
		};
		for (const FName (&Names)[2] : FingerNames[Side])
		{
			const FCompactPoseBoneIndex Knuckle = Find(Names[0]);
			const FCompactPoseBoneIndex TipBone = Find(Names[1]);
			if (Knuckle == INDEX_NONE || TipBone == INDEX_NONE)
			{
				continue;
			}
			const FVector Root = Output.Pose[Knuckle].GetTranslation();
			const FVector Along2 = Output.Pose[TipBone].GetTranslation();
			const FVector Tip = Along2.GetSafeNormal() * FMath::Max(Along2.Size() - Pose.Build->FingerThick, 0.1);
			const FVector Hinge = FVector::CrossProduct(Along2, Pose.Build->PalmFaces[Side]).GetSafeNormal();
			const double First = CloseUntil([&](double Degrees)
			{
				const FQuat Turn = Around(Hinge, Degrees);
				return FMath::Min(OffSkin(Root + Turn.RotateVector(Along2)), OffSkin(Root + Turn.RotateVector(Along2 + Around(Hinge, FingerOpens).RotateVector(Tip))));
			});
			const FQuat FirstTurn = Around(Hinge, First);
			const double Second = CloseUntil([&](double Degrees)
			{
				return OffSkin(Root + FirstTurn.RotateVector(Along2 + Around(Hinge, Degrees).RotateVector(Tip)));
			});
			// It closes from flat. A hand at rest has its fingers bent a little.
			for (const FCompactPoseBoneIndex Part : { Knuckle, TipBone })
			{
				Output.Pose[Part].SetRotation(FQuat::Slerp(Output.Pose[Part].GetRotation(), Bones.GetRefPoseTransform(Part).GetRotation(), Share).GetNormalized());
			}
			CurlFinger(Output, Names, Pose.Build->PalmFaces[Side], First * Share, Second * Share);
		}
	}
}

const FWembitBuild& FWembitBuild::Old()
{
	static const FWembitBuild Build;
	return Build;
}

const FWembitBuild& FWembitBuild::Russet()
{
	static const FWembitBuild Build = {
		FVector(0.0, -4.9, 4.2), 7.56, 0.0, FVector2D(5.67, 4.2), 2.0, 3.0, 0.6,
		9.312, 1, 5.671, 11.25, 3.696, 11.259, 8, 5.155,
		{ FVector(1.208, -2.379, 0.227), FVector(-1.208, -2.379, 0.227) }, { FVector(0.959, -0.22, 0.18), FVector(-0.959, -0.22, 0.18) }, { FVector(0.026, -0.989, -0.144), FVector(-0.026, -0.989, -0.144) },
		0.771, 8.6, 0.35, 8.7, 2.2, 2.2, 1.1, 1.3, 9.0, 10.0, FVector2D(-0.06, 0.32), 27.0, 28.0
	};
	return Build;
}

const FWembitBuild& FWembitBuild::Cream()
{
	static const FWembitBuild Build = {
		FVector(0.0, -4.9, 4.2), 7.35, -0.63, FVector2D(5.25, 2.94), 2.0, 3.0, 0.6,
		8.723, 1, 3.782, 10.269, 2.079, 10.448, 8, 3.769,
		{ FVector(1.221, -2.021, 0.031), FVector(-1.221, -2.021, 0.031) }, { FVector(0.969, -0.245, 0.025), FVector(-0.969, -0.245, 0.025) }, { FVector(0.026, -1.0, 0.01), FVector(-0.026, -1.0, 0.01) },
		0.75, 9.25, -0.6, 9.65, 4.2, 0.6, 1.35, 0.2, 6.0, -36.0, FVector2D(-0.15, 0.55), 15.0, 22.0
	};
	return Build;
}

FVector USimWembitAnim::FootRests(const FWembitBuild& Build, int32 Side, double Width)
{
	return FVector((Side == 0 ? 1.0 : -1.0) * Build.Foot.X * Width, Build.Foot.Y, 0.0);
}

double USimWembitAnim::MetresPerRound(double HalfStep, double Scamper)
{
	// While it is on the ground a foot goes from one end of its step to the other.
	return 2.0 * HalfStep / StandingShare(Scamper);
}

double USimWembitAnim::SitsDown(const FWembitBuild& Build, double Sit)
{
	return 0.01 * Build.Leg * (1.0 - FMath::Cos(FMath::DegreesToRadians(Sit * SitKick))) + BottomGap * Sit * Sit;
}

bool USimWembitAnim::SetStand(UAnimSequence* InStand, double Start, double InRate)
{
	if (Pose.NewShare < 1.0f)
	{
		return false;
	}
	OldStand = Stand;
	OldRate = Rate;
	Pose.OldStand = Pose.Stand;
	Pose.OldStandTime = Pose.StandTime;
	Pose.NewShare = Stand ? 0.0f : 1.0f; // The first one is there at once.
	Stand = InStand;
	Rate = InRate;
	Pose.Stand = InStand;
	Pose.StandTime = Wrap(Start, InStand);
	return true;
}

void USimWembitAnim::Advance(double Seconds)
{
	Pose.StandTime = Wrap(Pose.StandTime + Seconds * Rate, Stand);
	Pose.OldStandTime = Wrap(Pose.OldStandTime + Seconds * OldRate, OldStand);
	Pose.NewShare = FMath::Min(1.0f, Pose.NewShare + static_cast<float>(Seconds / StandEaseSeconds));
}
