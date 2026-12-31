#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "SimWembitAnim.generated.h"

class UAnimSequence;

// The side of a thing that the hands lie on. Face is its own.
enum class EWembitGripShape : uint8 { Round, Upright, Flat, Face, Belly };

// The measures of one body, in the model's own centimetres. The first is the wembit that the animations were made for.
struct FWembitBuild
{
	FVector Hips = FVector(0.0, -8.6, 3.5); // From the root, as that bone sees it, where the animations have them when it stands.
	double Leg = 8.63;           // From the hip down to the ankle. The foot below it stays flat.
	double AnkleAhead = 0.8;     // Of the hip.
	FVector2D Foot = FVector2D(4.1, 4.2); // Where the left one stands: to its left, and ahead.
	double StepsDownMost = 2.6;  // A long step lets the hips down so far at most,
	double CrouchesMost = 4.2;   // and the knees so far for a low thing.
	double StepsHigh = 1.0;      // Share of the height that a foot is lifted and the body hops. Short legs do less.

	double BellyAhead = 7.55;    // From the chest bone to the fur in front.
	double HugsBelow = 1.2;      // The middle of what it hugs, below the chest bone.
	double ChinAbove = 8.1;      // Nothing that it carries comes higher than this above the chest bone.
	double MouthAhead = 9.2;     // From the head bone to the lips.
	double MouthAbove = 3.0;
	double FaceRound = 9.2;      // Its face is a part of a round thing, so wide,
	double FaceTall = 7.0;       // so high,
	double FaceAbove = 4.6;      // and with its middle so far above the bone of the head.

	// Of each hand, as the hand bone sees it: the middle of the palm, the way the palm faces, and the way the fingers point.
	FVector PalmAt[2] = { FVector(-1.516, -1.079, -1.024), FVector(1.825, -1.507, -0.996) };
	FVector PalmFaces[2] = { FVector(-0.862, 0.397, -0.315), FVector(0.891, 0.247, -0.382) };
	FVector FingersPoint[2] = { FVector(-0.208, -0.963, -0.144), FVector(0.144, -0.965, -0.202) };
	double FingerThick = 0.46;   // From its middle to its skin.
	double TorsoRound = 8.2;     // Where others lay their hands on it: from its middle to its side,
	double TorsoAhead = 0.0;     // and its middle, from the chest bone.
	double BellyRound = 9.5;     // The same as TorsoRound where it rubs its own belly.
	double SideRound = 5.2;      // So much wider it is at its left side, where it holds itself when it is hurt.
	double TempleIn = 0.0;       // Its head is so much narrower below the ears than its face is round.
	double TorsoNarrows = 0.9;   // Near its shoulders, where the highest hands of others lie, it is so much less round than TorsoRound.
	double LiesLower = 1.2;      // Asleep on its side it lies so much lower than LyingLift has it,
	double HeadRests = 4.0;      // and its head leans so many degrees more to that side, until it rests on the ground.
	double TailCurls = 16.0;     // Degrees that each part of its tail turns aside then. Below 0 is towards the ground.
	FVector2D LidsPast = FVector2D::ZeroVector; // Shut, its upper and its lower lids turn so much farther than in the blink, as a share. Then no eye shows.
	double ArmsHang = 0.0;       // Degrees that its arms hang nearer to its sides than the animations have them, when they have nothing to do,
	double ArmsBend = 0.0;       // and that the elbows bend then.

	static const FWembitBuild& Old();
	static const FWembitBuild& Russet();
	static const FWembitBuild& Cream();
};

// What to show in one frame. Times are in seconds, metres at the model's own size, and a share is from 0 to 1.
struct FWembitPose
{
	const FWembitBuild* Build = &FWembitBuild::Old(); // The body it has. Never null.

	const UAnimSequence* Stand = nullptr;    // How it stands, with its mood.
	const UAnimSequence* OldStand = nullptr; // What it is easing out of, if anything.
	double StandTime = 0.0;
	double OldStandTime = 0.0;
	float NewShare = 1.0f;                   // Of Stand, against OldStand.

	const UAnimSequence* Blink = nullptr;    // Shows how the eyes close.
	double Lids = 0.0;                       // Share: from as open as its mood has them, to shut.
	double Breath = 0.0;                     // From -1, breathed out, to 1.
	double Deep = 0.0;                       // Share: how deep it breathes.

	// The walk and all below it are worked out in code, on top of the stand.
	double Round = 0.0;      // Rounds of the two feet so far. It goes with the ground covered, so that no foot slides.
	double Move = 0.0;       // Share: standing to walking.
	double Scamper = 0.0;    // Share: walking to scampering, with both feet off the ground between steps.
	double HalfStep = 0.0;   // Metres a foot is set down ahead of its hip.
	// Where each foot is, left and right. One that is down stays where it is on the ground while the body goes on.
	FVector FootGoes[2] = { FVector::ZeroVector, FVector::ZeroVector }; // Centimetres from where it stands at rest, as the model sees it.
	double FootPitch[2] = { 0.0, 0.0 };  // Degrees: its toes up, or its heel.
	double FootTurn[2] = { 0.0, 0.0 };   // Degrees from the way the body faces.
	double LookLeft = 0.0;   // Degrees that the head turns from straight ahead.
	double LookDown = 0.0;
	FVector Swing[6];        // How far both ears, both feelers, the tail and the upper body swing: an axis as the whole body sees it, as long as the angle in radians.
	double Thrown = 0.0;     // Share: knocked off its feet.
	double Sit = 0.0;        // Share: on its bottom with its legs ahead of it.
	double Curl = 0.0;       // Share: curled up, on its side.
	double Stretch = 0.0;    // Share: after a sleep.

	// What it is doing with a thing in reach, as shares.
	double Holds = 0.0;     // Share: it eats from its paws, and does not bend down to the ground.
	double EatsLow = 0.0;   // Share: it eats from the ground, which is far down for it.
	double Eat = 0.0;
	double Push = 0.0;
	double Pull = 0.0;
	double Grab = 0.0;       // Picks it up or puts it down.
	double Crouch = 0.0;     // Bends deep, for a thing that lies low.
	double Hit = 0.0;
	double Carry = 0.0;      // Hugs a thing to its belly.
	double CarryWide = 0.0;  // Of that thing: 0 is a fruit, 1 a ball.
	double Grip = 0.0;       // Share: both palms lie on the thing it holds.
	double GripAtMouth = 0.0; // Share: it holds the thing up to its mouth, against before its belly.
	double GripAway = 0.0;   // Share: the thing is where it lies on the ground, against in its arms.
	FVector GripLies = FVector::ZeroVector; // The middle of the thing there, as the model sees it.
	FVector GripAside = FVector::ZeroVector; // The hands are still so far from there, on their way from the last thing they did.
	double GripRound = 6.0;  // Of that thing, from its middle to its side, in the model's own centimetres.
	double GripTall = 6.0;   // And to its top.
	double GripLeft = 1.0;   // Share: the left hand is on it too. It strikes with its right one.
	double GripEar = 0.0;    // At its own head: 1, only the left hand is there, below its ear. -1, only the right one.
	double GripWithin = 88.0; // Degrees round it that the hands go at most, from the side that is towards the body.
	double GripAt[2] = { 0.0, 0.0 };   // On its own belly: degrees from straight ahead to its left for the left hand, and to its right for the right one,
	double GripLow[2] = { 0.0, 0.0 };  // and how far below the middle of that, as GripUnder.
	double GripOut[2] = { 0.0, 0.0 };  // The body bulges so much there, against how it stands at rest.
	double GripUnder = 0.0;  // The hands are so far below the middle of a thing that stays: 1 is as far down as aside.
	bool bGripStays = false; // The thing does not come to hands that are too far off.
	EWembitGripShape GripShape = EWembitGripShape::Round;
	FVector GripFaces = FVector::ZeroVector; // The way a flat side faces, as the model sees it. GripLies is on that side then.
	double Talk = 0.0;
	double Pant = 0.0;       // Stands and catches its breath.
	double Effort = 0.0;     // Share: up and down again with each bite, push, pull or blow.

	// With nothing to do, as shares.
	double Wash = 0.0;       // Rubs its face with both hands.
	double ScratchEar = 0.0;
	double EarSide = 1.0;    // 1 its left ear, -1 its right.
	double Sniff = 0.0;      // At the ground.
	double Peckish = 0.0;    // Rubs its empty belly.
	double Fidget = 0.0;     // Bored: rocks from side to side, lolls its head and kicks its feet.
	double Yawn = 0.0;       // Sleepy: throws back its head.
	double Nod = 0.0;        // Sleepy: its head sinks, and jerks up again.
	double Nurse = 0.0;      // Hurt: holds its side, bent over to it, and keeps still.
	double Cower = 0.0;      // Scared: ducks and trembles, ears flat, and looks about.

	double Clock = 0.0;      // Seconds, for chewing, talking and panting.

	// What is done to it, as shares.
	double Enjoy = 0.0;      // Leans into a scratch.
	double Flinch = 0.0;     // Shrinks from a slap or a blow.
	double Listen = 0.0;     // Pricks up its ears at somebody who speaks.
	double Mourn = 0.0;      // Hangs its head over one that died.
	double Scold = 0.0;      // Shakes a fist at a thief.
	double Hug = 0.0;        // Holds another close.
	double HugDown = 0.0;    // Share: bends down to a small one, against reaching up to a big one.
	double Cheer = 0.0;      // Throws out its arms in play.
	double Greet = 0.0;      // Pricks up its ears and nods to one it meets.
	double Wave = 0.0;       // Share: waves to it as well.
	double Woo = 0.0;        // Shows itself off to one it would like to mate with.
	double Court = 0.0;      // Sways with the one it wants to mate with.
	double CourtSway = 0.0;  // From -1 to 1, towards its left. The two of a pair have it the other way round.
	double Belly = 0.0;      // Share: round with an egg.
	double FromFront = 0.0;  // Where the touch comes from: 1 ahead, -1 behind.
	double FromLeft = 0.0;   // 1 on its left, -1 on its right.

	// How it is made. 1 is the model's own.
	double EarSize = 1.0;
	double FeelerSize = 1.0;
	double TailSize = 1.0;
	double HeadSize = 1.0;
	double Width = 1.0;      // Of the body and legs, against their height.
	double Stoop = 0.0;      // Share: bent with age.
};

// Works out the bones, on Unreal's own threads.
struct FSimWembitAnimProxy : public FAnimInstanceProxy
{
	FSimWembitAnimProxy() = default;
	explicit FSimWembitAnimProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}

	virtual void PreUpdate(UAnimInstance* Instance, float DeltaSeconds) override;
	virtual bool Evaluate(FPoseContext& Output) override;
	virtual void PostEvaluate(UAnimInstance* Instance) override;

private:
	void TakeHold(FPoseContext& Output); // Brings the thing before the body and both palms onto it. The body bends for it; no arm grows.
	void PlantFeet(FPoseContext& Output, const FVector (&Goes)[2], double Planted) const; // Bends hips and knees, so that each foot is where it goes.

	FWembitPose Pose;
	double Seconds = 0.0;  // Since the bones were last worked out.
	// How the body bends to a thing. It has weight, so it comes there and back in its own time.
	double Folds = 0.0;    // Degrees, at the hips and the back.
	double Crouches = 0.0; // Centimetres.
	double HipsDrop = 0.0; // Centimetres that its step has let it down already.
	double Turns = 0.0;    // Degrees.
	FVector FoldsTo = FVector::YAxisVector;
	FVector GripMiddle = FVector::ZeroVector;
	FVector GripFromHands[2] = { FVector::ZeroVector, FVector::ZeroVector };
};

// Moves one wembit: a stand with a mood from the model's animations, and steps, looks and lag on top of it.
UCLASS(Transient, NotBlueprintable)
class CREATURESLIFESIMGAME_API USimWembitAnim : public UAnimInstance
{
	GENERATED_BODY()

public:
	FWembitPose Pose; // The part below the stand is set by whoever shows it, each frame.
	FVector GripMiddle = FVector::ZeroVector; // Where the middle of the thing was when the bones were last worked out, as the model sees it.
	FVector GripFromHands[2] = { FVector::ZeroVector, FVector::ZeroVector }; // The same, as the bone of each hand sees it.

	// How far it gets while each foot goes round once.
	static FVector FootRests(const FWembitBuild& Build, int32 Side, double Width); // On the ground below its ankle, as the model sees it.
	static double MetresPerRound(double HalfStep, double Scamper);

	// How far its body comes down when it sits, in metres at the model's own size.
	static double SitsDown(const FWembitBuild& Build, double Sit);

	// Eases into it. Refused, with false, while it is still easing into the last one.
	bool SetStand(UAnimSequence* InStand, double Start, double InRate);

	void Advance(double Seconds);

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FSimWembitAnimProxy(this); }

private:
	// These keep the animations in memory. The pose only points at them.
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> Stand;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> OldStand;

	double Rate = 1.0;
	double OldRate = 1.0;
};
