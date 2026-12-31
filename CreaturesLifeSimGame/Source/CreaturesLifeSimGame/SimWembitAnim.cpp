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
	constexpr double WembitLegMetres = 0.0863;   // From the hip down to the ankle. The foot below it stays flat.
	const FVector HipsWere(0.0, -8.6, 3.5);      // From the root, where the animations have them when it stands.
	constexpr double AnkleAhead = 0.008;         // Metres that the ankle stands ahead of the hip.
	constexpr double StandingWalking = 0.60;     // The part of a round that a foot is on the ground.
	constexpr double StandingScampering = 0.27;

	// For holding, in the model's own centimetres.
	constexpr double BellyAhead = 7.55;          // From the chest bone to the fur in front.
	constexpr double SinksIn = 0.08;             // Share of its own size that a thing sinks into that fur.
	constexpr double HugsBelow = 1.2;            // The middle of the thing, below the chest bone.
	constexpr double ChinAbove = 8.1;            // Nothing that it carries comes higher than this above the chest bone.
	constexpr double MouthAhead = 9.2;           // From the head bone to the lips.
	constexpr double MouthAbove = 3.0;
	constexpr double BetweenBites = 2.2;         // So much lower it holds its food while it chews.
	constexpr double FarRound = 88.0;            // Degrees round the thing that a hand goes, from the side that is towards the body,
	constexpr double LeastRound = 34.0;          // and that it must go to hold it at all.
	constexpr double PushRound = 20.0;           // The same for one that it only pushes.
	constexpr double FlatApart = 3.6;            // From the middle to each hand on a flat side.
	constexpr double UnderIt = 0.22;             // The hands are a little below the middle.
	constexpr double ShoulderGives = 1.6;
	constexpr double ArmStretches = 1.2;         // Its arms are short and soft.
	constexpr double ArmNearlyStraight = 0.97;
	constexpr double WristEasy = 26.0;           // Degrees: a wrist that bends so far costs as much as
	constexpr double TwistEasy = 60.0;           // an arm that twists so far,
	constexpr double RollEasy = 45.0;            // a hand that lies so far from the way it would like to,
	constexpr double SwivelEasy = 45.0;          // or an elbow so far from where it hangs.
	constexpr double WristGives = 55.0;          // A wrist never bends further than this.

	// Of each hand, as the hand bone sees it: the middle of the palm, the way the palm faces, and the way the fingers point.
	const FVector PalmAt[] = { FVector(-1.516, -1.079, -1.024), FVector(1.825, -1.507, -0.996) };
	const FVector PalmFaces[] = { FVector(-0.862, 0.397, -0.315), FVector(0.891, 0.247, -0.382) };
	const FVector FingersPoint[] = { FVector(-0.208, -0.963, -0.144), FVector(0.144, -0.965, -0.202) };

	// Two bones in each finger and in the thumb. At rest they are turned as the hand is.
	const FName FingerNames[2][4][2] = {
		{ { "thumb_01_l", "thumb_02_l" }, { "index_01_l", "index_02_l" }, { "middle_01_l", "middle_02_l" }, { "ring_01_l", "ring_02_l" } },
		{ { "thumb_01_r", "thumb_02_r" }, { "index_01_r", "index_02_r" }, { "middle_01_r", "middle_02_r" }, { "ring_01_r", "ring_02_r" } }
	};
	constexpr double FingerThick = 0.46;         // From its middle to its skin.
	constexpr double FingerOpens = -45.0;        // Degrees at most that each joint bends back,
	constexpr double FaceRound = 9.2;            // Its face is a part of a round thing, so wide,
	constexpr double FaceTall = 7.0;             // so high,
	constexpr double FaceAbove = 4.6;            // and with its middle so far above the bone of the head.
	constexpr double KnuckleGives = 1.05;        // The hand cups itself round a thing that a finger is too short for.
	constexpr double KnuckleYields = 1.0;        // It spreads as far for one that would be inside the thing.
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
		Output.Pose[Joint].SetTranslation(bHips ? Belongs + Output.Pose[Joint].GetTranslation() - HipsWere : Belongs);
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
	static const FName Pelvis("pelvis"), Spine("spine_01"), Chest("spine_02"), Neck("neck_01"), Head("head");
	static const FName Eyelids[] = { "eyelid_upper_l", "eyelid_upper_r", "eyelid_lower_l", "eyelid_lower_r" };
	static const FName Thighs[] = { "thigh_l", "thigh_r" };
	static const FName Feet[] = { "foot_l", "foot_r" };
	static const FName Arms[] = { "upperarm_l", "upperarm_r" };
	static const FName Hands[] = { "lowerarm_l", "lowerarm_r" };
	static const FName Ears[] = { "ear_01_l", "ear_01_r", "ear_02_l", "ear_02_r" };
	static const FName Feelers[] = { "antenna_01_l", "antenna_01_r", "antenna_02_l", "antenna_02_r" };
	static const FName Tail[] = { "tail_01", "tail_02", "tail_03", "tail_04" };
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
			Output.Pose[Bone].SetRotation(FQuat::Slerp(Open, LidAt(*Pose.Blink, ShutAt, Lid), Pose.Lids).GetNormalized());
		}
	}

	const double Beat = UE_DOUBLE_TWO_PI * Pose.Round;
	const double Walk = Pose.Move * (1.0 - Pose.Scamper);
	const double Run = Pose.Move * Pose.Scamper;
	const double Standing = StandingShare(Pose.Scamper);

	// Each foot lands a half round after the other. While it is up in between, so is the body when it scampers.
	const double SinceLanding = FMath::Frac(2.0 * Pose.Round) * 0.5;
	const double InAir = SinceLanding > Standing ? FMath::Sin(UE_DOUBLE_PI * (SinceLanding - Standing) / FMath::Max(0.5 - Standing, 0.01)) : 0.0;
	const double Hop = 0.022 * Run * InAir;
	const double Bob = Walk * 0.004 * FMath::Cos(2.0 * Beat) + Hop - Run * 0.006 * (1.0 - InAir);
	const double Rock = (Walk * (7.0 + 5.0 * Pose.Stoop) + Run * 4.0) * FMath::Sin(Beat); // An old one waddles.
	const double Sway = (Walk * 6.0 + Run * 9.0) * FMath::Cos(Beat);
	const double Lean = Walk * 3.0 + Run * 11.0;

	Bend(Pelvis, Around(Z, Sway) * Around(Y, Rock) * Around(X, 28.0 * Pose.Thrown), FVector(0.0, 0.0, Bob));
	Bend(Spine, Around(Z, -Sway) * Around(X, -Lean - 20.0 * Pose.Stoop));
	Bend(Chest, Around(Z, -0.8 * Sway) * Around(Y, -0.6 * Rock));

	for (int32 Side = 0; Side < 2; ++Side)
	{
		const double At = FMath::Frac(Pose.Round + 0.5 * Side);
		double Ahead = Pose.HalfStep;
		double Up = 0.0;
		double Toe = 0.0;
		if (At < Standing)
		{
			Ahead *= 1.0 - 2.0 * At / Standing; // Straight back, as fast as the ground goes.
		}
		else
		{
			const double Swing = (At - Standing) / (1.0 - Standing);
			Ahead *= -FMath::Cos(UE_DOUBLE_PI * Swing);
			Up = FMath::Lerp(0.014, 0.024, Pose.Scamper) * FMath::Sin(UE_DOUBLE_PI * Swing);
			Toe = -30.0 * FMath::Sin(UE_DOUBLE_TWO_PI * Swing);
		}
		Ahead *= Pose.Move;
		// The turn that puts the ankle that far ahead of where it stands, and what that does to its height.
		const double Long = FMath::Sqrt(FMath::Square(WembitLegMetres) + FMath::Square(AnkleAhead));
		const double Swung = FMath::Asin(FMath::Clamp((Ahead + AnkleAhead) / Long, -0.95, 0.95)) - FMath::Atan2(AnkleAhead, WembitLegMetres);
		const double Raised = WembitLegMetres * (1.0 - FMath::Cos(Swung)) + AnkleAhead * FMath::Sin(Swung);
		// The hip has gone where the body went. The foot has not.
		const double Kick = Pose.Thrown * (Side == 0 ? 50.0 : 35.0) + Pose.Sit * SitKick;
		const FQuat Leg = Around(X, Kick) * FQuat(X, Swung) * (Around(Z, Sway) * Around(Y, Rock) * Around(X, 28.0 * Pose.Thrown)).Inverse();
		Bend(Thighs[Side], Leg, FVector(0.0, 0.0, Up * Pose.Move - Bob - Raised));
		Bend(Feet[Side], Around(X, Toe * Pose.Move) * FQuat(X, -Swung));

		// Each arm goes with the other side's leg, and both fly up when it is thrown.
		const double Out = Side == 0 ? 1.0 : -1.0;
		const double Swing = -(1.0 - Pose.Carry) * (Walk * (16.0 - 9.0 * Pose.Stoop) + Run * 34.0) * FMath::Cos(UE_DOUBLE_TWO_PI * (Pose.Round + 0.5 * Side) - 0.5);
		Bend(Arms[Side], Around(X, Swing + 6.0 * Run) * Around(Y, -Out * (Run * 14.0 + Pose.Thrown * 75.0)));
		Bend(Hands[Side], Around(X, Run * 22.0));
	}

	// The head stays level, and looks where its mind is.
	Bend(Neck, Around(Z, 0.8 * Sway - 0.35 * Pose.LookLeft) * Around(Y, -0.4 * Rock) * Around(X, 0.6 * Lean + 17.0 * Pose.Stoop - 0.35 * Pose.LookDown));
	Bend(Head, Around(Z, -0.65 * Pose.LookLeft) * Around(X, 0.4 * Lean - 0.65 * Pose.LookDown - 14.0 * Pose.Thrown));

	// What it does with its hands and its mouth.
	const double Chew = FMath::Sin(UE_DOUBLE_TWO_PI * 2.6 * Pose.Clock);
	const double Chat = FMath::Sin(UE_DOUBLE_TWO_PI * 3.1 * Pose.Clock);
	const double Puff = FMath::Sin(UE_DOUBLE_TWO_PI * 1.9 * Pose.Clock);
	const double Down = Pose.Eat * FMath::Lerp(16.0 + 14.0 * Pose.Effort, 3.0, Pose.Holds) + Pose.EatsLow * 12.0 * (1.0 - Pose.Effort) + Pose.Push * (8.0 + 14.0 * Pose.Effort) - Pose.Pull * (4.0 + 18.0 * Pose.Effort)
		+ Pose.Grab * (26.0 + 14.0 * Pose.Effort) + 30.0 * Pose.Crouch + Pose.Hit * 14.0 * Pose.Effort + Pose.Pant * (14.0 + 3.0 * Puff);
	Bend(Spine, Around(X, -0.6 * Down + 7.0 * Pose.Carry)); // It leans back against what it carries.
	Bend(Chest, Around(X, -0.4 * Down) * Around(Z, 22.0 * Pose.Hit * Pose.Effort));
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
	Bend(Head, Around(X, 14.0 * Pose.Stretch - 12.0 * Pose.Curl - 16.0 * Pose.Sit * (1.0 - Pose.Curl)));
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const double Out = Side == 0 ? 1.0 : -1.0;
		Bend(Arms[Side], Around(Y, -Out * 40.0 * Pose.Stretch) * Around(Z, Out * 45.0 * Pose.Curl) * Around(X, 130.0 * Pose.Stretch + 55.0 * Pose.Curl));
		Bend(Hands[Side], Around(X, 40.0 * Pose.Curl));
		Bend(Ears[Side], Around(Y, Out * (14.0 * Pose.Curl - 12.0 * Pose.Stretch)));
	}
	for (const FName& Part : Tail)
	{
		Bend(Part, Around(Z, 16.0 * Pose.Curl) * Around(X, -8.0 * Pose.Stretch));
	}

	// With nothing to do it washes its face, scratches an ear or sniffs at the ground.
	const double Scrub = FMath::Sin(UE_DOUBLE_TWO_PI * 1.6 * Pose.Clock);
	const double Itch = FMath::Sin(UE_DOUBLE_TWO_PI * 5.5 * Pose.Clock);
	const double Whiff = FMath::Sin(UE_DOUBLE_TWO_PI * 3.2 * Pose.Clock);
	Bend(Spine, Around(X, -5.0 * Pose.Wash - 17.0 * Pose.Sniff));
	Bend(Head, Around(X, -(9.0 + 3.0 * Scrub) * Pose.Wash - (15.0 - 3.0 * Whiff) * Pose.Sniff) * Around(Y, 4.0 * Scrub * Pose.Wash + Pose.EarSide * (15.0 + 1.5 * Itch) * Pose.ScratchEar));
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const double Out = Side == 0 ? 1.0 : -1.0;
		const double Itches = Out == Pose.EarSide ? Pose.ScratchEar : 0.0;
		Bend(Arms[Side], Around(Z, Out * 35.0 * Pose.Wash) * Around(Y, -Out * 68.0 * Itches) * Around(X, (76.0 + 12.0 * Out * Scrub) * Pose.Wash + 100.0 * Itches - 14.0 * Pose.Sniff));
		Bend(Hands[Side], Around(X, 46.0 * Pose.Wash + (12.0 + 13.0 * Itch) * Itches));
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
		Bend(Arms[Side], Around(Z, Out * (52.0 * Holds + 24.0 * Pose.Cower)) * Around(X, 40.0 * Holds + 36.0 * Pose.Cower));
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
		Bend(Arms[Side], Around(Z, Out * 55.0 * Pose.Flinch * Free) * Around(X, Free * 95.0 * Pose.Flinch));
		Bend(Hands[Side], Around(X, Free * 45.0 * Pose.Flinch));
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
	Bend(Spine, Around(X, -15.0 * Over - 9.0 * Under));
	Bend(Head, Around(X, -8.0 * Over) * Around(Y, 9.0 * Over + 6.0 * Under));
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
	Bend(Arms[1], Around(Z, -(22.0 - 12.0 * Shaken) * Scolds) * Around(Y, (52.0 + 8.0 * Shaken) * Scolds)); // Beside its big head, not before its mouth.
	Bend(Hands[1], Around(Y, (58.0 + 20.0 * Shaken) * Scolds)); // From the elbow, with the fist up.
	Bend(Arms[0], Around(Y, -26.0 * Scolds));
	for (const FName (&Names)[2] : FingerNames[1]) // The hand it shakes is a fist.
	{
		CurlFinger(Output, Names, PalmFaces[1], 62.0 * Scolds, 78.0 * Scolds);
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
		Bend(Arms[Side], Around(Y, -Out * 62.0 * Pose.Cheer) * Around(X, 20.0 * Pose.Cheer));
		Bend(Ears[Side], Around(Y, -Out * 14.0 * Pose.Cheer));
	}

	// It meets another: ears and feelers up, a quick nod or two, and a wave with a wagging tail for one it is fond of.
	const double Nods = 0.5 - 0.5 * FMath::Cos(UE_DOUBLE_TWO_PI * 1.6 * Pose.Clock);
	const double Waves = FMath::Sin(UE_DOUBLE_TWO_PI * 2.4 * Pose.Clock);
	Bend(Spine, Around(X, Pose.Greet * (2.0 - 7.0 * Nods)));
	Bend(Head, Around(X, Pose.Greet * (6.0 - 12.0 * Nods)) * Around(Y, 7.0 * Pose.Wave));
	const double Paw = Pose.Wave * (1.0 - Pose.Carry); // Ahead of its big head, not behind it.
	Bend(Arms[1], Around(Z, -38.0 * Paw) * Around(Y, Paw * (62.0 + 7.0 * Waves)));
	Bend(Hands[1], Around(Y, Paw * (46.0 + 26.0 * Waves)));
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
	const double Bounce = Pose.Flop + Run * 9.0 * FMath::Sin(2.0 * Beat - 1.2) + Walk * 2.5 * FMath::Sin(2.0 * Beat - 0.8);
	for (int32 Part = 0; Part < 4; ++Part)
	{
		const double Out = Part % 2 == 0 ? 1.0 : -1.0;
		Bend(Ears[Part], Around(Z, -0.5 * Pose.Trail) * Around(Y, -Out * (0.8 * Bounce + 10.0 * Pose.Thrown)) * Around(X, 6.0 * Run));
		Bend(Feelers[Part], Around(Y, 0.7 * Pose.Trail) * Around(X, 0.9 * Bounce + 7.0 * Run));
		Bend(Tail[Part], Around(Z, 0.45 * Pose.Trail + (Walk * 4.0 + Run * 3.0) * FMath::Sin(Beat - 0.7 * Part)) * Around(X, -0.35 * Bounce));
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
	if (Pose.Grip <= 0.001 && Pose.Wash > 0.001)
	{
		Pose.Grip = Pose.Wash;
		Pose.GripLeft = 1.0;
		Pose.GripShape = EWembitGripShape::Face;
		Pose.GripRound = FaceRound * Pose.HeadSize;
		Pose.GripTall = FaceTall * Pose.HeadSize;
		Pose.GripAway = 0.0;
		Pose.GripAtMouth = 0.0;
		Pose.bGripStays = true;
	}
	if (Pose.Grip > 0.001)
	{
		TakeHold(Output);
	}
	return true;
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
	const FVector Up = FVector::ZAxisVector;
	const FTransform ChestAt = Whole(Chest);
	const FTransform HeadAt = Whole(Head);
	FVector Ahead = ChestAt.GetUnitAxis(EAxis::Z).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::YAxisVector);
	const double Round = FMath::Max(Pose.GripRound, 1.0);
	const double Tall = FMath::Max(Pose.GripTall, 1.0);

	// Before the belly, or with its upper edge at the lips.
	FVector Middle = ChestAt.GetLocation() + Ahead * (BellyAhead * ChestAt.GetScale3D().Z + (1.0 - SinksIn) * Round) - Up * HugsBelow;
	Middle.Z = FMath::Max(FMath::Min(Middle.Z, ChestAt.GetLocation().Z + ChinAbove - Tall), Tall + 0.6); // A baby holds a big one just off the ground.
	const FVector Lips = HeadAt.GetLocation() + Pose.HeadSize * (MouthAhead * HeadAt.GetUnitAxis(EAxis::Z) - MouthAbove * HeadAt.GetUnitAxis(EAxis::Y));
	const FVector Eats = Lips + Ahead * 0.72 * Round - Up * (0.62 * Tall + BetweenBites * (1.0 - Pose.Effort));
	Middle = FMath::Lerp(Middle, Eats, Pose.GripAtMouth);
	if (Pose.GripAway > 0.0)
	{
		// Up first, and then in to the body. It turns to a thing that does not lie straight ahead.
		const FVector Lies = Pose.GripLies;
		const double Rise = Pose.GripAway * Pose.GripAway * (3.0 - 2.0 * Pose.GripAway);
		Middle = FVector(FMath::Lerp(Middle.X, Lies.X, Pose.GripAway), FMath::Lerp(Middle.Y, Lies.Y, Pose.GripAway), FMath::Lerp(Middle.Z, Lies.Z, Rise));
		Ahead = (Middle - ChestAt.GetLocation()).GetSafeNormal2D(UE_SMALL_NUMBER, Ahead);
	}
	const bool bFlat = Pose.GripShape == EWembitGripShape::Flat;
	if (bFlat)
	{
		Ahead = -Pose.GripFaces.GetSafeNormal2D(UE_SMALL_NUMBER, -Ahead);
	}
	const FVector Left = FVector::CrossProduct(Ahead, Up);
	const bool bFace = Pose.GripShape == EWembitGripShape::Face;
	if (bFace)
	{
		Middle = HeadAt.GetLocation() - Pose.HeadSize * FaceAbove * HeadAt.GetUnitAxis(EAxis::Y);
		Ahead = -HeadAt.GetUnitAxis(EAxis::Z).GetSafeNormal2D(UE_SMALL_NUMBER, Ahead); // It is reached from the front.
	}
	const double Rubs = FMath::Sin(UE_DOUBLE_TWO_PI * 1.6 * Pose.Clock);
	const double Least = bFace ? 24.0 : FMath::Min(LeastRound, Pose.GripWithin < FarRound ? PushRound : LeastRound);
	const double UnderAll = Pose.bGripStays || Pose.GripShape != EWembitGripShape::Round ? 0.0 : UnderIt;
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
	for (int32 Side = 0; Side < 2; ++Side)
	{
		Shoulder[Side] = Whole(Arm[Side][0]);
		Elbow[Side] = Whole(Arm[Side][1]);
		Wrist[Side] = Whole(Arm[Side][2]);
		UpperLong[Side] = FVector::Dist(Shoulder[Side].GetLocation(), Elbow[Side].GetLocation());
		LowerLong[Side] = FVector::Dist(Elbow[Side].GetLocation(), Wrist[Side].GetLocation());
		Most[Side] = (UpperLong[Side] + LowerLong[Side]) * ArmNearlyStraight * ArmStretches + ShoulderGives;
	}
	// The hand that lies on the thing so many degrees round from the body.
	const auto Lay = [&](int32 Side, double Degrees, double Roll = 0.0)
	{
		const double Out = Side == 0 ? 1.0 : -1.0;
		const double Turn = FMath::DegreesToRadians(Degrees);
		const double Under = bFace ? 0.38 + 0.2 * Out * Rubs : UnderAll; // One hand rubs up while the other rubs down.
		const FVector Way = (Left * Out * FMath::Sin(Turn) - Ahead * FMath::Cos(Turn) - Up * Under).GetSafeNormal();
		const FVector Touch = Middle + (bFlat ? Left * Out * FlatApart : FVector(Way.X * Round, Way.Y * Round, Way.Z * Tall));
		const FVector Outward = bFlat ? -Ahead : FVector(Way.X / Round, Way.Y / Round, Way.Z / Tall).GetSafeNormal();
		// The fingers go on round it, and a little up.
		const FVector Onward = Left * Out * FMath::Cos(Turn) + Ahead * FMath::Sin(Turn) + Up * (bFace || Pose.GripWithin < FarRound ? 1.6 : 0.35); // Against a thing they point up.
		const FQuat Own = FRotationMatrix::MakeFromXZ(PalmFaces[Side], FingersPoint[Side]).ToQuat();
		const FQuat Wanted = Around(Outward, Roll) * FRotationMatrix::MakeFromXZ(-Outward, Onward).ToQuat();
		FReach Reach;
		Reach.Touch = Touch;
		Reach.Outward = Outward;
		Reach.Hand = (Wanted * Own.Inverse()).GetNormalized();
		Reach.Wrist = Touch - Reach.Hand.RotateVector(PalmAt[Side]);
		Reach.Far = FVector::Dist(Reach.Wrist, Shoulder[Side].GetLocation());
		return Reach;
	};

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
		const double Share = Side == 0 ? Pose.Grip * Pose.GripLeft : Pose.Grip;
		if (Share < 0.001)
		{
			continue;
		}
		double Low = Least;
		double High = bFace ? 39.0 + 7.0 * (Side == 0 ? Rubs : -Rubs) : Pose.GripWithin;
		for (int32 Try = 0; Try < 12; ++Try)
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
			// First the arm goes straight, then the shoulder comes along, and then the arm grows longer.
			Made.From = Shoulder[Side].GetLocation();
			const double Straight = (UpperLong[Side] + LowerLong[Side]) * ArmNearlyStraight;
			Made.From += (To - Made.From).GetSafeNormal() * FMath::Clamp(FVector::Dist(To, Made.From) - Straight, 0.0, ShoulderGives);
			const double Far = FMath::Max(FVector::Dist(To, Made.From), 0.1);
			const double Longer = FMath::Max(1.0, Far / Straight);
			const double Upper = UpperLong[Side] * Longer;
			const double Lower = LowerLong[Side] * Longer;
			const double Reached = FMath::Clamp(Far, FMath::Abs(Upper - Lower) + 0.05, Upper + Lower - 0.01);
			const FVector Line = (To - Made.From).GetSafeNormal();
			const FVector Hangs = Left * (Side == 0 ? 1.0 : -1.0) - Up * 0.8 - Ahead * 0.3; // The elbow is out and down.
			const FVector Was = Elbow[Side].GetLocation() - Shoulder[Side].GetLocation();
			const FVector Bent = FMath::Lerp((Was - Line * (Was | Line)).GetSafeNormal(), Around(Line, Swivel).RotateVector((Hangs - Line * (Hangs | Line)).GetSafeNormal()), Share).GetSafeNormal();
			const double Along = (FMath::Square(Upper) - FMath::Square(Lower) + FMath::Square(Reached)) / (2.0 * Reached);
			Made.Joint = Made.From + Line * Along + Bent * FMath::Sqrt(FMath::Max(0.0, FMath::Square(Upper) - FMath::Square(Along)));

			const FVector UpperWay = (Made.Joint - Made.From).GetSafeNormal();
			const FVector LowerWay = (To - Made.Joint).GetSafeNormal();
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
			Reach.Wrist = Reach.Touch - Reach.Hand.RotateVector(PalmAt[Side]);
		}
		GripFromHands[Side] = Reach.Hand.UnrotateVector(Middle - Reach.Wrist);
		const FVector To = FMath::Lerp(Wrist[Side].GetLocation(), Reach.Wrist, Share);
		const FQuat Hand = FQuat::Slerp(Wrist[Side].GetRotation(), Reach.Hand, Share).GetNormalized();
		const FArm Made = Bring(To, Hand, Swivel, 0.5 * Bring(To, Hand, Swivel, 0.0).Twist); // The whole arm shares the twist.
		const FQuat LowerTurn = (Around((To - Made.Joint).GetSafeNormal(), Made.Twist) * Made.Lower).GetNormalized();
		const FTransform ArmsAt[3] = { FTransform(Made.Upper, Made.From, Shoulder[Side].GetScale3D()), FTransform(LowerTurn, Made.Joint, Elbow[Side].GetScale3D()), FTransform(Hand, To, Wrist[Side].GetScale3D()) };
		for (int32 Part = 0; Part < 3; ++Part)
		{
			const FTransform Above = Part == 0 ? Whole(Bones.GetParentBoneIndex(Arm[Side][0])) : ArmsAt[Part - 1];
			FTransform& At = Output.Pose[Arm[Side][Part]];
			At.SetTranslation(Above.InverseTransformPosition(ArmsAt[Part].GetLocation()));
			At.SetRotation((Above.GetRotation().Inverse() * ArmsAt[Part].GetRotation()).GetNormalized());
		}

		// Each finger closes until it meets the thing: first at its knuckle, and then its tip.
		const auto OffSkin = [&](const FVector& InHand)
		{
			const FVector At = Reach.Wrist + Reach.Hand.RotateVector(InHand * Wrist[Side].GetScale3D()) - Middle;
			if (bFlat)
			{
				return -(At | Ahead) - FingerThick;
			}
			const FVector Part(At.X / Round, At.Y / Round, At.Z / Tall);
			const double Size = FMath::Max(Part.Size(), 0.01);
			return Size * (Size - 1.0) / FVector(Part.X / Round, Part.Y / Round, Part.Z / Tall).Size() - FingerThick;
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
			FVector Root = Output.Pose[Knuckle].GetTranslation();
			const FVector Along2 = Output.Pose[TipBone].GetTranslation();
			const FVector Tip = Along2.GetSafeNormal() * FMath::Max(Along2.Size() - FingerThick, 0.1);
			const FVector Hinge = FVector::CrossProduct(Along2, PalmFaces[Side]).GetSafeNormal();
			// As far as it is out of reach when it points straight at the thing.
			const FQuat AtIt = Around(Hinge, FingerCloses);
			const double Short = OffSkin(Root + AtIt.RotateVector(Along2 + Tip)) / Wrist[Side].GetScale3D().X + 0.25;
			const double Inside = -FMath::Min(OffSkin(Root), OffSkin(Root + Around(Hinge, FingerOpens).RotateVector(Along2))) / Wrist[Side].GetScale3D().X;
			const double Gives = Inside > 0.0 ? -FMath::Min(Inside, KnuckleYields) : FMath::Clamp(Short, 0.0, KnuckleGives);
			Root += PalmFaces[Side] * Gives;
			Output.Pose[Knuckle].AddToTranslation(PalmFaces[Side] * Gives * Share);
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
			CurlFinger(Output, Names, PalmFaces[Side], First * Share, Second * Share);
		}
	}
}

double USimWembitAnim::MetresPerRound(double HalfStep, double Scamper)
{
	// While it is on the ground a foot goes from one end of its step to the other.
	return 2.0 * HalfStep / StandingShare(Scamper);
}

double USimWembitAnim::SitsDown(double Sit)
{
	return WembitLegMetres * (1.0 - FMath::Cos(FMath::DegreesToRadians(Sit * SitKick))) + BottomGap * Sit * Sit;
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
