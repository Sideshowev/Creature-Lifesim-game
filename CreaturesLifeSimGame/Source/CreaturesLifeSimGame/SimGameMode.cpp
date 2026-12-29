#include "SimGameMode.h"
#include "SimValleyActor.h"
#include "Engine/World.h"
#include "SimCaretakerPawn.h"
#include "SimHud.h"
#include "SimLampActor.h"
#include "SimPlayerController.h"
#include "SimSkyActor.h"

ASimGameMode::ASimGameMode()
{
	DefaultPawnClass = ASimCaretakerPawn::StaticClass();
	PlayerControllerClass = ASimPlayerController::StaticClass();
	HUDClass = ASimHud::StaticClass();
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
	const FVector PlayerSpawnLocation(-900.0f, 1100.0f, 900.0f); // South-west of the Cradle, with the meadows beyond it.
	const FVector FirstLook(500.0f, 0.0f, 0.0f);

	// The valley, the sky that shows its hour, and the lamps
	ASimValleyActor* Valley = World->SpawnActor<ASimValleyActor>(OriginLocation, OriginRotation);
	ASimSkyActor* Sky = World->SpawnActor<ASimSkyActor>(OriginLocation, OriginRotation);
	if (Sky)
	{
		Sky->SetValley(Valley);
	}
	ASimLampActor* Lamps = World->SpawnActor<ASimLampActor>(OriginLocation, OriginRotation);
	if (Lamps)
	{
		Lamps->SetValley(Valley);
	}

	// Position player
	APlayerController* PlayerController = World->GetFirstPlayerController();
	if (PlayerController && PlayerController->GetPawn())
	{
		APawn* Pawn = PlayerController->GetPawn();
		const FRotator FirstLookRotation = (FirstLook - PlayerSpawnLocation).Rotation();
		Pawn->SetActorLocationAndRotation(PlayerSpawnLocation, FirstLookRotation);
	}
}
