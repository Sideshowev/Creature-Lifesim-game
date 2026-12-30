#include "SimGameMode.h"
#include "SimValleyActor.h"
#include "Engine/World.h"
#include "SimCaretakerPawn.h"
#include "SimCottageActor.h"
#include "SimEggActor.h"
#include "SimGrowthActor.h"
#include "SimHud.h"
#include "SimLampActor.h"
#include "SimPlayerController.h"
#include "SimSkyActor.h"
#include "SimTreeHouseActor.h"
#include "SimSnaggleActor.h"
#include "SimWembitActor.h"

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

	// The valley, the sky that shows its hour, the lamps, the cottages, the tree house, and the wembits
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
	ASimEggActor* Eggs = World->SpawnActor<ASimEggActor>(OriginLocation, OriginRotation);
	if (Eggs)
	{
		Eggs->SetValley(Valley);
	}
	ASimWembitActor* Wembits = World->SpawnActor<ASimWembitActor>(OriginLocation, OriginRotation);
	if (Wembits)
	{
		Wembits->SetValley(Valley);
		if (Growth)
		{
			Growth->AddTickPrerequisiteActor(Wembits); // They hold what they eat.
			Growth->SetWembits(Wembits);
		}
		if (Eggs)
		{
			Eggs->AddTickPrerequisiteActor(Wembits);
			Eggs->SetWembits(Wembits);
		}
	}
	ASimSnaggleActor* Snaggles = World->SpawnActor<ASimSnaggleActor>(OriginLocation, OriginRotation);
	if (Snaggles)
	{
		Snaggles->SetValley(Valley);
		if (Growth)
		{
			Growth->AddTickPrerequisiteActor(Snaggles); // What one carries is drawn at its mouth.
		}
		if (Eggs)
		{
			Eggs->AddTickPrerequisiteActor(Snaggles);
		}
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
