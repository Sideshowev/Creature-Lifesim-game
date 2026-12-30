#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "SimWembitAnim.generated.h"

class UAnimSequence;

// What to show in one frame. Times are in seconds.
struct FWembitPose
{
	const UAnimSequence* Stand = nullptr;    // How it stands, with its mood.
	const UAnimSequence* OldStand = nullptr; // What it is easing out of, if anything.
	const UAnimSequence* Walk = nullptr;
	double StandTime = 0.0;
	double OldStandTime = 0.0;
	double WalkTime = 0.0;
	float NewShare = 1.0f;                   // Of Stand, against OldStand.
	float WalkShare = 0.0f;                  // 0 standing, 1 walking.
};

// Works out the bones, on Unreal's own threads.
struct FSimWembitAnimProxy : public FAnimInstanceProxy
{
	FSimWembitAnimProxy() = default;
	explicit FSimWembitAnimProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}

	virtual void PreUpdate(UAnimInstance* Instance, float DeltaSeconds) override;
	virtual bool Evaluate(FPoseContext& Output) override;

private:
	FWembitPose Pose;
};

// Moves one wembit: a stand with a mood, a walk on top of it, and easing between them.
UCLASS(Transient, NotBlueprintable)
class CREATURESLIFESIMGAME_API USimWembitAnim : public UAnimInstance
{
	GENERATED_BODY()

public:
	static constexpr double Stride = 1.8; // How much further than the model's own walk the legs swing.

	void SetWalk(UAnimSequence* InWalk, double Start);

	// Eases into it. Refused, with false, while it is still easing into the last one.
	bool SetStand(UAnimSequence* InStand, double Start, double InRate);

	void Advance(double Seconds, bool bWalking, double WalkRate);
	const FWembitPose& GetPose() const { return Pose; }

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FSimWembitAnimProxy(this); }

private:
	// These keep the animations in memory. The pose only points at them.
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> Stand;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> OldStand;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> Walk;

	FWembitPose Pose;
	double Rate = 1.0;
	double OldRate = 1.0;
};
