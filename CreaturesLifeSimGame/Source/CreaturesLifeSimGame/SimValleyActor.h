#pragma once

#include "CoreMinimal.h"
#include "SimPlay.h"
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

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void DrawGround();
	void DrawThings();

	// In this order, so the session is destroyed first.
	TUniquePtr<FWorld> SimWorld;
	TUniquePtr<FPlaySession> Session;

	// One for each row of the table.
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Looks;

	double SecondsToLogLine = 10.0;
	double SecondsPlayed = 0.0;   // Real time, for the screenshot.
	bool bShotAsked = false;
	bool bExitAsked = false;
};