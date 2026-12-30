#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SimWorld.h"
#include "SimGrowthActor.generated.h"

class ASimValleyActor;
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

protected:
	virtual void BeginPlay() override;

private:
	void BuildPlants(const FWorld& World);   // Once for each world shown.
	void DrawLoose(const FWorld& World, double Seconds); // Every frame.

	UPROPERTY()
	TObjectPtr<ASimValleyActor> Valley;

	// One for each row of the part table.
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Parts;

	UPROPERTY()
	TObjectPtr<UStaticMesh> LeafMesh;

	// Where each loose thing was drawn last. One that is taken or let go moves there in a moment.
	struct FShownThing
	{
		FVector Foot = FVector::ZeroVector;
		FVector From = FVector::ZeroVector;
		double Seconds = 1000.0; // Since it was taken or let go.
		int Holder = -1;         // The wembit, or below -1 a Snaggle.
	};
	TMap<int, FShownThing> Shown;

	int BuiltFor = 0;       // The valley's count of worlds shown when the plants were built.
};
