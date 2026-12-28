#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SimSkyActor.generated.h"

class ASimValleyActor;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UPostProcessComponent;
class USkyAtmosphereComponent;
class USkyLightComponent;

// The sky over the valley. It shows the hour of the world and keeps no time of its own.
UCLASS()
class CREATURESLIFESIMGAME_API ASimSkyActor : public AActor
{
	GENERATED_BODY()

public:
	ASimSkyActor();
	virtual void Tick(float DeltaSeconds) override;

	void SetValley(ASimValleyActor* InValley) { Valley = InValley; }

private:
	// DayPart: 0 sunrise, 0.25 noon, 0.5 sunset, 0.75 midnight. Daylight: 0 to 1.
	void ShowHour(double DayPart, double Daylight);

	UPROPERTY()
	TObjectPtr<ASimValleyActor> Valley;

	UPROPERTY()
	TObjectPtr<UDirectionalLightComponent> Sun;

	UPROPERTY()
	TObjectPtr<UDirectionalLightComponent> Moon;

	UPROPERTY()
	TObjectPtr<USkyAtmosphereComponent> Atmosphere;

	UPROPERTY()
	TObjectPtr<USkyLightComponent> SkyLight;

	UPROPERTY()
	TObjectPtr<UExponentialHeightFogComponent> Haze;

	UPROPERTY()
	TObjectPtr<UPostProcessComponent> Exposure;
};