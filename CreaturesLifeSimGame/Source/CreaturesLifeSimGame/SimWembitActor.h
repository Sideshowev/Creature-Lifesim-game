#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SimWembitActor.generated.h"

class ASimValleyActor;
class UAnimSequence;
class USkeletalMesh;
class USkeletalMeshComponent;

// One wembit on screen.
USTRUCT()
struct FShownWembit
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<USkeletalMeshComponent> Model;

	UPROPERTY()
	TObjectPtr<UAnimSequence> Playing;

	FVector LastPlace = FVector::ZeroVector;
	double Speed = 0.0;        // Metres per second, smoothed.
	bool bWalking = false;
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

private:
	USkeletalMeshComponent* AddModel();
	void ShowMoves(FShownWembit& Wembit, int Id, bool bLying, double Scale);

	UPROPERTY()
	TObjectPtr<ASimValleyActor> Valley;

	UPROPERTY()
	TObjectPtr<USkeletalMesh> Mesh;

	UPROPERTY()
	TObjectPtr<UAnimSequence> Idle;

	UPROPERTY()
	TObjectPtr<UAnimSequence> Walk;

	UPROPERTY()
	TObjectPtr<UAnimSequence> Blink;

	// By the wembit's id.
	UPROPERTY()
	TMap<int32, FShownWembit> Shown;

	int WorldsShown = 0; // Which world the models belong to.
};
