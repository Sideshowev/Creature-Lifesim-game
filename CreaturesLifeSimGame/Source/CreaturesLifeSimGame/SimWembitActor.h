#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SimWembitActor.generated.h"

class ASimValleyActor;
class UAnimSequence;
class USkeletalMesh;
class USkeletalMeshComponent;
struct FWorldCreature;

// What a wembit shows on its face and in how it stands.
enum class EWembitMood : uint8 { Calm, Happy, Sleepy, Hungry, Bored, Sad, Scared, Cross, Asleep, Count };

// One wembit on screen.
USTRUCT()
struct FShownWembit
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<USkeletalMeshComponent> Model;

	FVector LastPlace = FVector::ZeroVector;
	double Speed = 0.0;        // Metres per second, smoothed.
	bool bWalking = false;
	EWembitMood Mood = EWembitMood::Count; // None yet.
	double MoodSeconds = 0.0;  // How long it has had it.
	double Lying = 0.0;        // 0 on its feet, 1 on its side.
	bool bSeen = false;        // Still in the world in this frame.
};

// The wembits, each with its own model. The model is not in the repository. Without
// it the valley goes on drawing wembits as plain shapes.
UCLASS()
class CREATURESLIFESIMGAME_API ASimWembitActor : public AActor
{
	GENERATED_BODY()

public:
	ASimWembitActor();
	virtual void Tick(float DeltaSeconds) override;

	void SetValley(ASimValleyActor* InValley); // Takes over from the plain shapes, if the model is there.

private:
	USkeletalMeshComponent* AddModel();
	void ShowMoves(FShownWembit& Wembit, int Id, EWembitMood Mood, double Scale, double Seconds);
	static EWembitMood MoodOf(const FWorldCreature& Creature, int64 Step);

	UPROPERTY()
	TObjectPtr<ASimValleyActor> Valley;

	UPROPERTY()
	TObjectPtr<USkeletalMesh> Mesh;

	UPROPERTY()
	TObjectPtr<UAnimSequence> Walk;

	// One for each mood.
	UPROPERTY()
	TArray<TObjectPtr<UAnimSequence>> Stands;

	// By the wembit's id.
	UPROPERTY()
	TMap<int32, FShownWembit> Shown;

	int WorldsShown = 0; // Which world the models belong to.
};
