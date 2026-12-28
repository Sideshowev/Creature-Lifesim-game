#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "SimPlayerController.generated.h"

class ASimValleyActor;

// Tells the session where the mouse is and what its button does. The rules of
// the hand are in FPlaySession, not here.
UCLASS()
class CREATURESLIFESIMGAME_API ASimPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ASimPlayerController();
	virtual void PlayerTick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;

private:
	ASimValleyActor* FindValley();
	void FlyCamera(float DeltaTime);
	void LookAround(const FVector2D& MouseMoved);
	void MoveHand(ASimValleyActor& Valley);

	// How far the mouse moved this frame: right and up.
	FVector2D ReadMouseMovement();

	TWeakObjectPtr<ASimValleyActor> FoundValley;
	FVector2D LastMousePosition = FVector2D::ZeroVector;
	bool bHasLastMousePosition = false;
};
