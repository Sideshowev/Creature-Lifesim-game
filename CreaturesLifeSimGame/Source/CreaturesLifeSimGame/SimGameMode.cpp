#include "SimGameMode.h"
#include "SimValleyActor.h"
#include "Components/LightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "GameFramework/DefaultPawn.h"
#include "GameFramework/PlayerController.h"

ASimGameMode::ASimGameMode()
{
	DefaultPawnClass = ADefaultPawn::StaticClass();
}

void ASimGameMode::BeginPlay()
{
	Super::BeginPlay();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector OriginLocation = FVector::ZeroVector;
	const FRotator OriginRotation = FRotator::ZeroRotator;
	const FRotator SunRotation(-50.0f, 30.0f, 0.0f);
	const FVector PlayerSpawnLocation(0.0f, -1200.0f, 900.0f);

	// Spawn valley
	World->SpawnActor<ASimValleyActor>(OriginLocation, OriginRotation);

	// Spawn sun (directional light)
	ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(OriginLocation, SunRotation);
	if (Sun)
	{
		Sun->SetMobility(EComponentMobility::Movable);
		Sun->GetLightComponent()->SetIntensity(6.0f);
	}

	// Spawn sky light
	ASkyLight* SkyLight = World->SpawnActor<ASkyLight>(OriginLocation, OriginRotation);
	if (SkyLight)
	{
		USkyLightComponent* SkyLightComp = SkyLight->GetLightComponent();
		if (SkyLightComp)
		{
			SkyLightComp->SetMobility(EComponentMobility::Movable);
			SkyLightComp->SetRealTimeCapture(false);
			SkyLightComp->SetIntensity(1.0f);
		}
	}

	// Position player
	APlayerController* PlayerController = World->GetFirstPlayerController();
	if (PlayerController && PlayerController->GetPawn())
	{
		APawn* Pawn = PlayerController->GetPawn();
		Pawn->SetActorLocation(PlayerSpawnLocation);
		FRotator LookAtOriginRotation = (OriginLocation - PlayerSpawnLocation).Rotation();
		PlayerController->SetControlRotation(LookAtOriginRotation);
	}
}
