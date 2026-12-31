#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SimWembitActor.generated.h"

class ASimValleyActor;
class FWorld;
class UGroomAsset;
class UGroomBindingAsset;
class UMeshComponent;
class UAnimSequence;
class UMaterialInterface;
class USkeletalMesh;
class USkeletalMeshComponent;
struct FUtterance;
struct FWorldCreature;
struct FWorldObject;

// What a wembit shows on its face and in how it stands.
enum class EWembitMood : uint8 { Calm, Happy, Sleepy, Hungry, Bored, Sad, Scared, Cross, Asleep, Curious, Count };

// One foot on screen, in the world.
struct FShownFoot
{
	FVector At = FVector::ZeroVector;
	FVector Home = FVector::ZeroVector;  // Below its hip, in the last frame.
	FVector Speed = FVector::ZeroVector; // Of that place, in centimetres per second.
	FVector From = FVector::ZeroVector;  // Where it was lifted.
	double Yaw = 0.0;
	double FromYaw = 0.0;
	double Part = 0.0;       // Share of its step.
	double Heel = 0.0;       // Share: its heel is up.
	bool bDown = true;
	bool bOnTheSpot = false; // A small step that does not go with the walk.
};

// One body that a wembit can have, and how it stands in each mood.
USTRUCT()
struct FWembitBody
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<USkeletalMesh> Mesh;

	UPROPERTY()
	TArray<TObjectPtr<UAnimSequence>> Stands; // In the order of EWembitMood.

	UPROPERTY()
	TObjectPtr<UGroomAsset> Fur;

	UPROPERTY()
	TObjectPtr<UGroomBindingAsset> FurBinding;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> FurLook;

	UPROPERTY()
	TObjectPtr<USkeletalMesh> FurLayers; // Thin layers over the body with the tips of hairs on them. With these it has no hair.
};

// One wembit on screen.
USTRUCT()
struct FShownWembit
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<USkeletalMeshComponent> Model;

	UPROPERTY()
	TObjectPtr<UMeshComponent> Fur; // Only the new ones have any: textured layers over the body, or hair.

	int32 Body = 0; // Which of the bodies it has.
	float FurShare = 1.0f; // Of its full length.
	double FurGlow = -1.0;
	FVector SwingAt[6];    // Where the tips of its ears, its feelers and its tail, and its chest are, as they swing,
	FVector SwingSpeed[6]; // how fast they go there, in centimetres per second,
	FVector SwingRest[6];  // and where they would be if they did not.
	bool bSwings = false;
	double FurPaler = -1.0;
	double YawnIn = 6.0; // Seconds. Below zero it yawns.
	double YawnCaught = 0.0; // Chance that the yawn it caught from another goes on to a third. None: it caught no yawn.
	double YawnedSeconds = 60.0; // Since its last yawn.
	bool bYawnSeen = false; // The others have seen this one.
	double Face[8] = {}; // Shares of the shapes of its face, for the new ones. The old one has them in its animations.

	FVector LastPlace = FVector::ZeroVector;
	double Yaw = 0.0;          // The way the model faces. It turns after the wembit itself, which can turn at once.
	double Speed = 0.0;        // Metres per second, smoothed. Turning on the spot counts too.
	double TurnedAside = 0.0;  // Degrees that it stands turned from where the wembit itself faces, to see somebody behind it.
	double FacedLast = 0.0;    // The way the wembit itself faced in the last frame.
	double TurnSpeed = 0.0;    // Degrees per second, smoothed.
	double TurnRate = 0.0;     // Degrees per second, now.
	double ToTurn = 0.0;       // Degrees it still has to go round.
	FVector Stood = FVector::ZeroVector;  // Where the world had it a frame ago.
	FVector Behind = FVector::ZeroVector; // It turns round first, and then makes up the few centimetres.
	FVector ThrownFrom = FVector::ZeroVector;
	double ThrownSeconds = 1000.0; // Since a Snaggle ran into it.
	int64 HurtUntil = 0;       // As the wembit had it in the last frame.
	int ActWait = 0;           // The same.
	double EffortSeconds = 1000.0; // Since its last bite, push, pull or blow.
	int64 TouchedAt = 0;       // As the wembit had them in the last frame.
	int64 StruckUntil = 0;
	double ScratchSeconds = 1000.0; // Since the hand scratched it.
	double FlinchSeconds = 1000.0;  // Since the hand slapped it or another wembit struck it.
	FVector TouchedFrom = FVector::ZeroVector;
	double CourtSeconds = 1000.0;   // Since it last stood close to one it wants to mate with.
	int CourtsId = -1;
	double HopSeconds = 0.0;   // In play. 0 when it does not hop.
	FVector AsideStep = FVector::ZeroVector;  // Round a small thing or another wembit that the world lets it walk through.
	FVector BedStep = FVector::ZeroVector;    // From the edge of a bed to where it lies in it.
	FVector BedGoal = FVector::ZeroVector;
	FVector SleepsAt = FVector::ZeroVector;   // Where the world has it, when that was worked out.
	bool bWasLying = false;    // In the last frame.
		bool bLiesInBed = false;   // Then others in it do not push it over the rim.
	FVector HoldStep = FVector::ZeroVector;   // How far it leans in to the one it holds.
	int ScoldsId = -1;         // The Snaggle it scolds.
	int HoldsId = -1;          // The baby it comforts, or the parent that comforts it.
	bool bFond = false;        // Beside its mother, or its egg.
	FVector FondAt = FVector::ZeroVector;
	int MournsId = -1;         // The one that died, close to it.
	TMap<int32, double> Met;   // Those that are about, or were lately, and when it last greeted each.
	TSet<int32> Beside;        // Those it has not been away from since.
	bool bMetAll = false;      // It has looked about once. Who was there already is not greeted.
	int GreetsId = -1;
	double GreetSeconds = 1000.0; // Since it met that one.
	bool bWaves = false;       // To one it is fond of.
	int WatchesId = -1;        // The Snaggle whose ball game it watches.
	double WatchSeconds = 0.0; // For so long now. Below zero it has seen enough for a while.
	int WoosId = -1;           // The one it shows itself off to.
	double WooSeconds = 0.0;   // For so long now. Below zero it takes a break.
	double CourtStep = 0.0;    // Share: a step towards the other.
	int EggsLaid = 0;          // As the wembit had it in the last frame.
	double LaidSeconds = 1000.0; // Since she laid an egg.
	FVector LaidAt = FVector::ZeroVector;
	FVector StepWay = FVector::ZeroVector; // Off her egg.
	double StepOff = 0.0;      // Share.
	double Settle = 0.0;       // Share: down on the ground to lay.
	double StillSeconds = 0.0; // It stands about with nothing to do.
	double SitsAfter = 5.0;    // Seconds of that.
	double Rests = 0.0;        // Share: sits down meanwhile.
	int IdleAct = 0;           // 0 none, 1 washes, 2 scratches an ear, 3 sniffs, 4 stretches.
	double IdleSeconds = 0.0;  // Until that ends, or until the next one.
	int FoodId = -1;               // What it eats from its paws, or -1.
	int InHandsId = -1;            // What its two hands are on, or -1.
	int HadId = -1;                // What it carried or ate from its hands in the last frame.
	int PutsId = -1;               // What it puts down now. In the world it lies there already.
	double FetchSeconds = 1000.0;  // Since it took something up, or began to put it down.
	double FetchLean = 0.0;        // Share: bent over the thing on the ground.
	double FetchFree = 0.0;        // Share: the thing still lies, or lies again, whatever the hands do.
	FVector FetchAt = FVector::ZeroVector;   // The middle of the thing on the ground.
	FVector PutDownAt = FVector::ZeroVector; // Where the world laid it down, to see whether somebody moves it.
	FVector FetchStep = FVector::ZeroVector; // How far it steps up to it.
	int WorksAct = -1;             // What it does to a thing or to another now, as an EAction: pushes, pulls or hits it. Or -1.
	int WorksId = -1;              // That thing, or -1.
	int WorksOther = -1;           // That other wembit, or -1.
	FVector GripFrom = FVector::ZeroVector; // Where its hands were when it began, against where they go.
	double GripSlides = 0.0;       // Share of that way that is left.
	bool bArrived = true;          // It has come near enough since it began.
	bool bStepsUp = false;         // It is on its way to the thing, and its hands wait.
	double StepsSeconds = 0.0;     // For so long.
	FShownFoot Feet[2];            // Left and right.
	double WorksSeconds = 1000.0;  // Since it began.
	FVector WorksFrom = FVector::ZeroVector; // Where the middle of the thing was then.
		FVector PlantMiddle = FVector::ZeroVector; // The part of a plant that it pushes, pulls or hits,
		FVector2D PlantHalf = FVector2D::ZeroVector; // from there to its side and to its top,
		double PlantUnder = 0.0;     // where on it the hands lie (see FWembitPose::GripUnder),
		FVector PlantStands = FVector::ZeroVector; // and where it stands.
	double BlinkIn = 1.0;      // Seconds until it blinks, and below zero while it does.
	FVector2D ToGaze = FVector2D::ZeroVector; // Degrees to its left and down, from where its head points to what it looks at.
	FVector2D Eyes = FVector2D::ZeroVector;   // Where its eyes are turned: 1 is as far to its left, or down, as they go.
	FVector2D EyesRoam = FVector2D::ZeroVector; // They never rest for long. This is added.
	double EyesRoamIn = 1.0;                  // Seconds until they jump on.
	double LidsHeld = 0.0;     // Share: shut for longer than a blink.
	double BreathRound = 0.0;
	double OutOfBreath = 0.0;  // Share: after a run or a fright.
	EWembitMood Mood = EWembitMood::Count; // None yet.
	double MoodSeconds = 0.0;  // How long it has had it.
	double Lying = 0.0;        // 0 on its feet, 1 on its side.
	double Dead = 0.0;         // Share: limp, and not curled up as in sleep.
	double Sunk = 0.0;         // Share: a body that will soon be gone sinks into the ground.
	double WokeSeconds = 1000.0; // Since it got back on its feet.
	double HatchedSeconds = 1000.0; // Since it came out of its egg.
	double Perch = 0.0;        // Share: it still stands in its shell, which holds it up.
	double Size = 0.0;         // It grows on screen over a while, where the wembit itself grows at once.
	double Youth = 0.0;        // Share: a hatchling's shape.
	double Age = 0.0;          // Share: bent and grey.
	double AgeDressed = 0.0;   // The share of grey that its coat has now.
	bool bSeen = false;        // Still in the world in this frame.
};

// The wembits, each with its own model. The model is not in the repository. Without
// it the valley goes on drawing wembits as plain shapes.
UCLASS()
class CREATURESLIFESIMGAME_API ASimWembitActor : public AActor
{
	GENERATED_BODY()

public:
	ASimWembitActor();
	virtual void Tick(float DeltaSeconds) override;

	void SetValley(ASimValleyActor* InValley); // Takes over from the plain shapes, if the model is there.

	// Tells the valley where the hands really have the things that they hold. For whoever draws those, once the bones have moved.
	void PlaceWhatIsHeld() const;

private:
	USkeletalMeshComponent* AddModel(int32 Body);
	int32 BodyOf(const FWorldCreature& Creature) const; // By its genes, so that a baby takes after its parents.
	void AddFur(FShownWembit& Wembit) const;
	void DressFur(FShownWembit& Wembit, const FWorldCreature& Creature, double Grey) const; // Of the new ones.
	void LightFur(FShownWembit& Wembit, const FWorldCreature& Creature, double Seconds) const;
	static void ShowFace(FShownWembit& Wembit, double Mouth, double Open, double Seconds);
	void Dress(USkeletalMeshComponent& Model, const FWorldCreature& Creature, double Grey) const; // In its own colours and shape.
	void Grow(FShownWembit& Wembit, const FWorldCreature& Creature, double Seconds) const;        // All at once with a negative time.
	void ShowMoves(FShownWembit& Wembit, const FWorldCreature& Creature, EWembitMood Mood, double Scale, double Seconds);
	bool HoldsFood(FShownWembit& Wembit, const FWorldCreature& Creature);
	bool HugsWhatItCarries(FShownWembit& Wembit, const FWorldCreature& Creature);
	void TakesUpOrPutsDown(FShownWembit& Wembit, const FWorldCreature& Creature, double Seconds) const; // With its hands on the thing all the way.
	static void PlaceFeet(FShownWembit& Wembit, double Seconds);
	static void SwingSoftParts(FShownWembit& Wembit, double Seconds);
	bool StepsUpTo(FShownWembit& Wembit, const FVector& Goes, double Seconds) const;
	void FindPlantHold(FShownWembit& Wembit, const FWorldObject& Plant) const;
	bool HoldsClose(FShownWembit& Wembit) const;
	void WorksAt(FShownWembit& Wembit, const FWorldCreature& Creature, bool bBegins, double Seconds) const; // Pushes, pulls or hits, with its hands on it.
	static FVector2D GetHalfSize(const FWorld& World, const FWorldObject& Thing); // To its side and to its top, in centimetres, as it is drawn.
	void TakeInHands(FShownWembit& Wembit, const FWorldObject& Thing) const; // Tells its hands how big the thing is.
	void ShowActs(FShownWembit& Wembit, const FWorldCreature& Creature, double Seconds);
	void ShowEyesAndBreath(FShownWembit& Wembit, const FWorldCreature& Creature, double Seconds);
	void SpreadYawn(const FShownWembit& From, double Chance);
	void ShowTouches(FShownWembit& Wembit, const FWorldCreature& Creature, double Seconds);
	const FUtterance* FindWhatItListensTo(const FWorldCreature& Creature) const;
	bool FindWhoWantsIt(const FShownWembit& Wembit, const FWorldCreature& Creature, FVector& Out) const;
	void ShowMourning(FShownWembit& Wembit, const FWorldCreature& Creature, double Seconds) const;
	void ShowGreeting(FShownWembit& Wembit, const FWorldCreature& Creature, double Seconds) const;
	void ShowWooing(FShownWembit& Wembit, const FWorldCreature& Creature, double Seconds) const;
	void ShowBreeding(FShownWembit& Wembit, const FWorldCreature& Creature, double Seconds) const;
	void ShowIdling(FShownWembit& Wembit, const FWorldCreature& Creature, EWembitMood Mood, double Seconds) const; // It never stands about like a statue.
	static FVector ToBody(const FShownWembit& Sleeper); // From its feet to the middle of its body, asleep on its side.
	FVector FindWayRound(const FShownWembit& Wembit, const FWorldCreature& Creature, const FVector& Place, double Size) const;
	void TurnAside(FShownWembit& Wembit, const FWorldCreature& Creature, double Facing) const;
	bool FindWhatItLooksAt(const FShownWembit& Wembit, const FWorldCreature& Creature, FVector& Out) const;
	static EWembitMood MoodOf(const FWorldCreature& Creature, int64 Step);

	UPROPERTY()
	TObjectPtr<ASimValleyActor> Valley;

	// The old wembit alone, or the two new ones.
	UPROPERTY()
	TArray<FWembitBody> Bodies;

	bool bNewLook = false;

	// The materials that take a coat's colours: body, fur and face. Without them every wembit looks alike.
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInterface>> Coats;

	// By the wembit's id.
	UPROPERTY()
	TMap<int32, FShownWembit> Shown;

	int WorldsShown = 0; // Which world the models belong to.
};
