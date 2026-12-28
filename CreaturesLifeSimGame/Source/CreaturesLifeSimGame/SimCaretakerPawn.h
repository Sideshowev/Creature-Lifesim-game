#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "SimCaretakerPawn.generated.h"

class UCameraComponent;

// The caretaker's camera. It flies freely, inside the world's bounds.
UCLASS()
class CREATURESLIFESIMGAME_API ASimCaretakerPawn : public APawn
{
	GENERATED_BODY()

public:
	ASimCaretakerPawn();

	// Push is forward, right and up, each -1 to 1.
	void Fly(const FVector& Push, float DeltaSeconds);

	// Turns by degrees.
	void Look(float TurnRight, float TurnUp);

private:
	UPROPERTY()
	TObjectPtr<UCameraComponent> Camera;
};
