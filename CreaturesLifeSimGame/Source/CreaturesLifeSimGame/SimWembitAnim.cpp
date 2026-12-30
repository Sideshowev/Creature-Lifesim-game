#include "SimWembitAnim.h"
#include "Animation/AnimationPoseData.h"
#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"

namespace
{
	constexpr double StandEaseSeconds = 0.4;
	constexpr double WalkEaseSeconds = 0.2;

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

	// The same turn away from the middle, only further.
	FQuat Further(const FQuat& Middle, const FQuat& Turn, double Times)
	{
		FQuat Away = Middle.Inverse() * Turn;
		if (Away.W < 0.0)
		{
			Away = Away * -1.0;
		}
		FVector Axis;
		double Angle = 0.0;
		Away.ToAxisAndAngle(Axis, Angle);
		return (Middle * FQuat(Axis, Angle * Times)).GetNormalized();
	}
}

void FSimWembitAnimProxy::PreUpdate(UAnimInstance* Instance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(Instance, DeltaSeconds);
	Pose = CastChecked<USimWembitAnim>(Instance)->GetPose();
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

	if (Pose.Walk && Pose.WalkShare > 0.0f)
	{
		FPoseContext Walking(Output);
		FPoseContext OtherFoot(Output); // Half a round later, when each leg is at the other end of its swing.
		Read(*Pose.Walk, Pose.WalkTime, Walking);
		Read(*Pose.Walk, Wrap(Pose.WalkTime + 0.5 * Pose.Walk->GetPlayLength(), Pose.Walk), OtherFoot);

		static const FName Legs[] = { "thigh_l", "thigh_r", "calf_l", "calf_r", "foot_l", "foot_r" };
		static const FName Lids[] = { "eyelid_upper_l", "eyelid_upper_r", "eyelid_lower_l", "eyelid_lower_r" };
		const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
		const auto Find = [&Bones](const FName& Name)
		{
			const int32 Bone = Bones.GetPoseBoneIndexForBoneName(Name);
			return Bone == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Bone));
		};
		for (const FName& Name : Legs)
		{
			const FCompactPoseBoneIndex Bone = Find(Name);
			if (Bone != INDEX_NONE)
			{
				const FQuat Turn = Walking.Pose[Bone].GetRotation();
				const FQuat Middle = FQuat::Slerp(Turn, OtherFoot.Pose[Bone].GetRotation(), 0.5);
				Walking.Pose[Bone].SetRotation(Further(Middle, Turn, USimWembitAnim::Stride));
			}
		}
		// The mood stays on the face.
		for (const FName& Name : Lids)
		{
			const FCompactPoseBoneIndex Bone = Find(Name);
			if (Bone != INDEX_NONE)
			{
				Walking.Pose[Bone] = Output.Pose[Bone];
			}
		}
		Walking.Curve.CopyFrom(Output.Curve);

		FAnimationPoseData Data(Output);
		FAnimationRuntime::BlendTwoPosesTogetherInPlace(Data, FAnimationPoseData(Walking), 1.0f - Pose.WalkShare);
	}
	return true;
}

void USimWembitAnim::SetWalk(UAnimSequence* InWalk, double Start)
{
	Walk = InWalk;
	Pose.Walk = InWalk;
	Pose.WalkTime = Wrap(Start, InWalk);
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

void USimWembitAnim::Advance(double Seconds, bool bWalking, double WalkRate)
{
	Pose.StandTime = Wrap(Pose.StandTime + Seconds * Rate, Stand);
	Pose.OldStandTime = Wrap(Pose.OldStandTime + Seconds * OldRate, OldStand);
	Pose.WalkTime = Wrap(Pose.WalkTime + Seconds * WalkRate, Walk);
	Pose.NewShare = FMath::Min(1.0f, Pose.NewShare + static_cast<float>(Seconds / StandEaseSeconds));
	Pose.WalkShare = FMath::Clamp(Pose.WalkShare + static_cast<float>((bWalking ? Seconds : -Seconds) / WalkEaseSeconds), 0.0f, 1.0f);
}
