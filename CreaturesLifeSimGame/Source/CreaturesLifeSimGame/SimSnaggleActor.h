#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SimSnaggleActor.generated.h"

class ASimValleyActor;
class UMaterialInterface;
class USkeletalMesh;
class USkeletalMeshComponent;
struct FSnaggle;

// One paw of a Snaggle on screen.
USTRUCT()
struct FShownPaw
{
	GENERATED_BODY()

	FVector At = FVector::ZeroVector;    // Where it is in the world.
	FVector Home = FVector::ZeroVector;  // Where it would stand under the body now.
	FVector Speed = FVector::ZeroVector; // Of that place, in centimetres per second.
	FVector From = FVector::ZeroVector;  // Where this step began.
	double Yaw = 0.0;
	double FromYaw = 0.0;
	double Part = 1.0;                   // Of the step. 1 is done.
	bool bDown = true;
	bool bOnTheSpot = false;             // A step that does not belong to its walk.
};

// One Snaggle on screen.
USTRUCT()
struct FShownSnaggle
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<USkeletalMeshComponent> Model;

	FVector LastPlace = FVector::ZeroVector;
	double Yaw = 0.0;       // The way the model faces. It turns after the Snaggle itself, which can turn at once.
	double Speed = 0.0;     // Metres per second, smoothed. Turning on the spot counts too.
	double TurnRate = 0.0;  // Degrees per second, now.
	double ToTurn = 0.0;    // Degrees it still has to go round.
	FVector Stood = FVector::ZeroVector;  // Where the world had it a frame ago.
	FVector Behind = FVector::ZeroVector; // It turns round first, and then makes up the few centimetres.
	int64 TouchedAt = 0;    // The step of the last touch that was shown.
	FVector TouchedFrom = FVector::ZeroVector;
	double ScratchSeconds = 1000.0;  // Since then.
	double FlinchSeconds = 1000.0;
	double FlinchShare = 1.0;
	double WokeSeconds = 1000.0;
	double LaidSeconds = 1000.0;     // Since it let go of an egg.
	double BattedSeconds = 1000.0;   // Since it struck a ball.
	int IdleAct = 0;                 // 0 none, 1 sniffs the air, 2 the ground, 3 scratches itself, 4 stretches, 5 shakes its coat.
	double IdleSeconds = 2.0;        // Until that ends, or until the next one.
	double IdleLasts = 1.0;
	double Mouth = 0.0;              // 0 shut, 1 wide open.
	FShownPaw Paws[4];
	bool bPawsKnown = false;
};

// The Snaggles, each with its own model. Without the model in Content/Snaggle the
// valley goes on drawing them from plain shapes.
UCLASS()
class CREATURESLIFESIMGAME_API ASimSnaggleActor : public AActor
{
	GENERATED_BODY()

public:
	ASimSnaggleActor();
	virtual void Tick(float DeltaSeconds) override;

	void SetValley(ASimValleyActor* InValley); // Takes over from the plain shapes, if the model is there.

private:
	USkeletalMeshComponent* AddModel();
	void ShowTouches(FShownSnaggle& Shape, const FSnaggle& Snaggle, double Seconds);
	void ShowIdling(FShownSnaggle& Shape, const FSnaggle& Snaggle, double Seconds);
	void ShowMoves(FShownSnaggle& Shape, const FSnaggle& Snaggle, double Seconds);
	void SayWhereItsJawsAre(int Id, const FShownSnaggle& Shape) const;
	static void ShowMouth(FShownSnaggle& Shape, const FSnaggle& Snaggle, double Seconds);
	static void PlacePaws(FShownSnaggle& Shape, double Seconds); // One that is on the ground stays there until it takes a step.
	bool FindWhatItLooksAt(const FSnaggle& Snaggle, FVector& Out) const;

	UPROPERTY()
	TObjectPtr<ASimValleyActor> Valley;

	UPROPERTY()
	TObjectPtr<USkeletalMesh> Mesh;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> Coat;

	// In the order of their ids.
	UPROPERTY()
	TArray<FShownSnaggle> Shown;

	int WorldsShown = 0; // Which world the models belong to.
};
