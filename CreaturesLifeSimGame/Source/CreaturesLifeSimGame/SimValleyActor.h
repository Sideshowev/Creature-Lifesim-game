#pragma once

#include "CoreMinimal.h"
#include "SimFirstEggs.h"
#include "SimPlay.h"
#include "SimShelf.h"
#include "SimWorldKit.h"
#include "GameFramework/Actor.h"
#include "SimValleyActor.generated.h"

class UInstancedStaticMeshComponent;

UCLASS()
class CREATURESLIFESIMGAME_API ASimValleyActor : public AActor
{
	GENERATED_BODY()

public:
	ASimValleyActor();
	virtual void Tick(float DeltaSeconds) override;

	// One metre in the simulation is 100 Unreal units. East is X in both. North is
	// Y in the simulation and -Y in Unreal, or the valley would be a mirror image.
	static FVector ToUnreal(FVec2 Place, double HeightMetres);
	static FVec2 ToSim(const FVector& Place);
	static double ToYaw(double Facing); // From radians to degrees.

	FWorld* GetSimWorld() const { return SimWorld.Get(); }
	FPlaySession* GetSession() const { return Session.Get(); }

	// The world saves by itself. These leave the world in play as it is, and
	// return false, if it could not be saved or the other could not be opened.
	bool OpenWorld(int Id);
	bool StartNewWorld(const FFirstEggs& Eggs);
	bool SaveNow();
	int GetWorldId() const { return WorldId; }
	int GetWorldsShown() const { return WorldsShown; } // Goes up each time another world is put in play.
	std::vector<FWorldCard> ReadWorlds() const { return Shelf->List(); }
	bool DidLastSaveFail() const { return bSaveFailed; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	TUniquePtr<FWorld> MakeNewWorld(const FFirstEggs& Eggs) const;
	void PutInPlay(TUniquePtr<FWorld> NewWorld, int NewId);
	void DrawGround();
	void DrawThings();

	// In this order, so the session is destroyed first.
	TUniquePtr<FWorld> SimWorld;
	TUniquePtr<FPlaySession> Session;

	TUniquePtr<FWorldShelf> Shelf;
	int WorldsShown = 0;
	int WorldId = 0;             // 0 until the world is on the shelf.
	bool bSaveFailed = false;
	bool bShotRun = false;       // Started with -SimShot: the same world each time, never saved.

	// One for each row of the table.
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Looks;

	double SecondsToLogLine = 10.0;
	double SecondsPlayed = 0.0;   // Real time, for the screenshot.
	bool bShotAsked = false;
	bool bExitAsked = false;
};