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

	// How a plant is drawn, in centimetres. Its crown is round from above: X is how far it goes aside, Y how far up.
	struct FPlantShape
	{
		FVector Middle = FVector::ZeroVector; // Of the crown.
		FVector2D Leaves = FVector2D::ZeroVector;
		FVector2D Core = FVector2D::ZeroVector; // What is dense inside of the leaves.
		double Trunk = 0.0;
		FVector Stones = FVector::XAxisVector; // A stone lies at its foot on this side, and one on the other.
	};
	static FPlantShape FindShape(const FWorld& World, const FWorldObject& Plant);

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
