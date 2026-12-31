#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "SimSnaggleAnim.generated.h"

// What to show in one frame. A share is from 0, not at all, to 1.
struct FSnagglePose
{
	double Time = 0.0;      // Seconds.
	double Round = 0.0;     // Rounds of the four feet so far. It goes with the ground covered, so that no foot slides.
	double Move = 0.0;      // Share: standing to walking.
	double Gallop = 0.0;    // Share: walking to galloping.
	double HalfStep = 0.0;  // Metres a foot is set down ahead of its shoulder, at the model's own size.
	FVector PawGoes[4];     // Centimetres each paw is from where it stands at rest. In the order of PawRests.
	double PawPitch[4] = {}; // Degrees its toes are up.
	double PawTurn[4] = {};  // Degrees it is turned from the way the body faces.
	double Sleep = 0.0;
	double Warn = 0.0;
	double WarnTime = 0.0;  // Seconds since it began to warn.
	double Eat = 0.0;
	double Raid = 0.0;      // Runs in low, with its ears back.
	double Loot = 0.0;      // Holds what it took up out of reach.
	double Charge = 0.0;
	double Bite = 0.0;      // Share: its mouth is down at the food.
	double Prowl = 0.0;     // Share: looks for food, its nose sweeping over the ground.
	double Creep = 0.0;     // Share: steals up on an egg, low and with its ears back.
	double Enjoy = 0.0;     // Share: a scratch from a hand it trusts.
	double Flinch = 0.0;    // Share: a slap, or a touch it did not expect.
	double Dream = 0.0;     // Share: its paws and ears twitch in its sleep.
	double Shake = 0.0;     // Share: shakes itself after a sleep.

	// With nothing to do, as shares.
	double SniffAir = 0.0;
	double SniffGround = 0.0;
	double HindScratch = 0.0; // Scratches its neck with a hind foot.
	double ScratchSide = 1.0; // 1 with its left one, -1 with its right.
	double Bow = 0.0;         // Stretches: front down, rear up.

	// At play with a ball.
	double Crouch = 0.0;      // Share: front down and rump up, about to strike.
	double Bat = 0.0;         // Share: a front paw is out.

	double FromLeft = 0.0;  // Where that hand is. -1 is its right.
	double FromFront = 0.0; // -1 is behind it.
	double Lids = 0.0;      // 0 open, 1 shut.
	double LookLeft = 0.0;  // Degrees that the head turns from straight ahead.
	double LookDown = 0.0;
};

// Works out the bones, on Unreal's own threads.
struct FSimSnaggleAnimProxy : public FAnimInstanceProxy
{
	FSimSnaggleAnimProxy() = default;
	explicit FSimSnaggleAnimProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}

	virtual void PreUpdate(UAnimInstance* Instance, float DeltaSeconds) override;
	virtual bool Evaluate(FPoseContext& Output) override;

private:
	void SetPaws(FPoseContext& Output) const; // Bends every leg at the hip and the knee, so that its paw is where it should be.

	FSnagglePose Pose;
};

// Moves a Snaggle. There are no recorded animations: every bone is worked out from the pose.
UCLASS(Transient, NotBlueprintable)
class CREATURESLIFESIMGAME_API USimSnaggleAnim : public UAnimInstance
{
	GENERATED_BODY()

public:
	FSnagglePose Pose; // Set by whoever shows it, each frame.

	// How far it gets, at the model's own size, while each foot goes round once.
	static double MetresPerRound(double HalfStep, double Gallop);

	// The four legs: hind left, front left, hind right, front right.
	static FVector PawRests(int32 Leg);                       // Where the ankle is when it stands, in the model.
	static double PawSetDownAt(int32 Leg, double Gallop);     // Where in the round of its feet.
	static FVector PawWants(const FSnagglePose& Pose, int32 Leg); // Centimetres from there, for what it does now with all four on the ground.

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FSimSnaggleAnimProxy(this); }
};
