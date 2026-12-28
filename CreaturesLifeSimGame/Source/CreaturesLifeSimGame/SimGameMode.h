#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SimGameMode.generated.h"

// Starts a valley, a sun and a sky light when play begins.
UCLASS()
class CREATURESLIFESIMGAME_API ASimGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASimGameMode();

protected:
	virtual void BeginPlay() override;
};
