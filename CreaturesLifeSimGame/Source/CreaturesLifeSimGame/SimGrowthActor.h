#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SimWorld.h"
#include "SimShownThing.h"
#include "SimGrowthActor.generated.h"

class ASimValleyActor;
class ASimWembitActor;
class UInstancedStaticMeshComponent;
class UStaticMesh;

// Draws the fruit bushes, the fruit, the made food and the toys.
UCLASS()
class CREATURESLIFESIMGAME_API ASimGrowthActor : public AActor
{
	GENERATED_BODY()

public:
	ASimGrowthActor();
	virtual void Tick(float DeltaSeconds) override;

	void SetValley(ASimValleyActor* InValley) { Valley = InValley; }
	void SetWembits(const ASimWembitActor* InWembits) { Wembits = InWembits; } // They hold what they eat and carry.

protected:
	virtual void BeginPlay() override;

private:
	void BuildPlants(const FWorld& World);   // Once for each world shown.
	void DrawLoose(const FWorld& World, double Seconds); // Every frame.

	UPROPERTY()
	TObjectPtr<ASimValleyActor> Valley;

	UPROPERTY()
	TObjectPtr<const ASimWembitActor> Wembits;

	// One for each row of the part table.
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Parts;

	UPROPERTY()
	TObjectPtr<UStaticMesh> LeafMesh;

	TMap<int, FShownThing> Shown;

	int BuiltFor = 0;       // The valley's count of worlds shown when the plants were built.
};
