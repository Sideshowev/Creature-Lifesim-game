#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SimWorld.h"
#include "SimShownThing.h"
#include "SimEggActor.generated.h"

class ASimValleyActor;
class ASimWembitActor;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

USTRUCT()
struct FShownEgg
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Cup;   // The lower half of the shell.

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Cap;

	FVector Foot = FVector::ZeroVector;     // Where it stands, in Unreal units.
	FShownThing Moves;                      // When it is taken and let go.
	double Floor = 0.0;                     // The height of the ground there.
	double Yaw = 0.0;
	double Bitten = 0.0;                    // Share: a Snaggle has it by its thin end.
	FQuat Lies = FQuat::Identity;           // How it lies in that mouth.
	double Time = 0.0;                      // Seconds. Each egg starts elsewhere in its rocking.
	double WaitedSeconds = 0.0;             // Ready to hatch, but there was no room for one more.
	double Crack = 0.0;                     // Share.
	double OpenSeconds = -1.0;              // Since it hatched. Below 0 it has not.
	int ChildId = SimWorld::NoCreature;
	FVector Ahead = FVector::ForwardVector; // The way the hatchling leaves.
	double Tipped = 0.0;                    // Share: the lower half has fallen over behind it.
	bool bSeen = false;                     // Still in the world in this frame.
};

// Draws the eggs. An egg has the colours of the wembit inside it. It rocks when
// it will hatch soon, cracks, and leaves its shell behind for a while.
UCLASS()
class CREATURESLIFESIMGAME_API ASimEggActor : public AActor
{
	GENERATED_BODY()

public:
	ASimEggActor();
	virtual void Tick(float DeltaSeconds) override;

	void SetValley(ASimValleyActor* InValley);
	void SetWembits(const ASimWembitActor* InWembits) { Wembits = InWembits; } // They carry eggs.

	// From its middle to its side and to its top, in centimetres, as it is drawn now.
	static FVector2D GetHalfSize(const FWorld& World, int ObjectId);

private:
	void AddShell(FShownEgg& Egg, const FWorldEgg& Inside);
	static void ShowWhole(FShownEgg& Egg, double SecondsLeft, double Seconds);
	bool ShowOpen(FShownEgg& Egg, double Seconds) const;   // False when the shell is gone.
	static void TakeAway(FShownEgg& Egg);

	UPROPERTY()
	TObjectPtr<ASimValleyActor> Valley;

	UPROPERTY()
	TObjectPtr<const ASimWembitActor> Wembits;

	UPROPERTY()
	TMap<int32, FShownEgg> Shown;           // By the id of the egg object.

	UPROPERTY()
	TObjectPtr<UStaticMesh> CupMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CapMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> BaseMaterial;

	int WorldsShown = 0;
};
