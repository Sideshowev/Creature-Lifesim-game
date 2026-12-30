#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SimWembitActor.generated.h"

class ASimValleyActor;
class UAnimSequence;
class UMaterialInterface;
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
	double Yaw = 0.0;          // The way the model faces. It turns after the wembit itself, which can turn at once.
	double Speed = 0.0;        // Metres per second, smoothed. Turning on the spot counts too.
	double TurnSpeed = 0.0;    // Degrees per second, smoothed.
	FVector ThrownFrom = FVector::ZeroVector;
	double ThrownSeconds = 1000.0; // Since a Snaggle ran into it.
	int64 HurtUntil = 0;       // As the wembit had it in the last frame.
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
	USkeletalMeshComponent* AddModel(const FWorldCreature& Creature);
	void Dress(USkeletalMeshComponent& Model, const FWorldCreature& Creature) const; // In its own colours and shape.
	void ShowMoves(FShownWembit& Wembit, const FWorldCreature& Creature, EWembitMood Mood, double Scale, double Seconds);
	bool FindWhatItLooksAt(const FWorldCreature& Creature, FVector& Out) const;
	static EWembitMood MoodOf(const FWorldCreature& Creature, int64 Step);

	UPROPERTY()
	TObjectPtr<ASimValleyActor> Valley;

	UPROPERTY()
	TObjectPtr<USkeletalMesh> Mesh;

	// The materials that take a coat's colours: body, fur and face. Without them every wembit looks alike.
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInterface>> Coats;

	// One for each mood.
	UPROPERTY()
	TArray<TObjectPtr<UAnimSequence>> Stands;

	// By the wembit's id.
	UPROPERTY()
	TMap<int32, FShownWembit> Shown;

	int WorldsShown = 0; // Which world the models belong to.
};
