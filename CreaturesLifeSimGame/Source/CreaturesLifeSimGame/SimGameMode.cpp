#include "SimGameMode.h"
#include "SimValleyActor.h"
#include "Engine/World.h"
#include "SimCaretakerPawn.h"
#include "SimCottageActor.h"
#include "SimGrowthActor.h"
#include "SimHud.h"
#include "SimLampActor.h"
#include "SimPlayerController.h"
#include "SimSkyActor.h"
#include "SimTreeHouseActor.h"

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

	// The valley, the sky that shows its hour, the lamps, the cottages, and the tree house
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
	ASimCottageActor* Cottages = World->SpawnActor<ASimCottageActor>(OriginLocation, OriginRotation);
	if (Cottages)
	{
		Cottages->SetValley(Valley);
	}
	ASimTreeHouseActor* TreeHouses = World->SpawnActor<ASimTreeHouseActor>(OriginLocation, OriginRotation);
	if (TreeHouses)
	{
		TreeHouses->SetValley(Valley);
	}
	ASimGrowthActor* Growth = World->SpawnActor<ASimGrowthActor>(OriginLocation, OriginRotation);
	if (Growth)
	{
		Growth->SetValley(Valley);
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
