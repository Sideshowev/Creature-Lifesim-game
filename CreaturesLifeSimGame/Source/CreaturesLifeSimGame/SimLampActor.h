#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SimWorld.h"
#include "SimLampActor.generated.h"

class ASimValleyActor;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class UStaticMesh;
class UStaticMeshComponent;

// The lamps the Sennow left, two in each area that has light of its own. They come
// up by themselves as the sky darkens. The simulation decides how light it is.
UCLASS()
class CREATURESLIFESIMGAME_API ASimLampActor : public AActor
{
	GENERATED_BODY()

public:
	ASimLampActor();
	virtual void Tick(float DeltaSeconds) override;

	void SetValley(ASimValleyActor* InValley) { Valley = InValley; }

private:
	void AddLamp();                                         // One more, not yet in its place.
	void ShowLamp(int Index, FVec2 Place, double Floor, double Strength); // Floor: its height in metres. Strength: 0 out, 1 the brightest.

	UPROPERTY()
	TObjectPtr<ASimValleyActor> Valley;

	UPROPERTY()
	TObjectPtr<UStaticMesh> PostMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> BallMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> GlowMaterial;

	// One of each for every lamp.
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Posts;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Balls;

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Glows;

	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> Lights;
};
