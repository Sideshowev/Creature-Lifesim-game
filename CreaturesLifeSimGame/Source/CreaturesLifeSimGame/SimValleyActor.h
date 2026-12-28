#pragma once

#include "CoreMinimal.h"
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

	// One metre in the simulation is 100 Unreal units. X stays X and Y stays Y.
	static FVector ToUnreal(FVec2 Place, double HeightMetres);
	static FVec2 ToSim(const FVector& Place);

	FWorld* GetSimWorld() const { return SimWorld.Get(); }
	FPlaySession* GetSession() const { return Session.Get(); }

	// The world saves by itself. These leave the world in play as it is, and
	// return false, if it could not be saved or the other could not be opened.
	bool OpenWorld(int Id);
	bool StartNewWorld();
	bool SaveNow();
	int GetWorldId() const { return WorldId; }
	std::vector<FWorldCard> ReadWorlds() const { return Shelf->List(); }
	bool DidLastSaveFail() const { return bSaveFailed; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	TUniquePtr<FWorld> MakeNewWorld() const;
	void PutInPlay(TUniquePtr<FWorld> NewWorld, int NewId);
	void DrawGround();
	void DrawThings();

	// In this order, so the session is destroyed first.
	TUniquePtr<FWorld> SimWorld;
	TUniquePtr<FPlaySession> Session;

	TUniquePtr<FWorldShelf> Shelf;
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