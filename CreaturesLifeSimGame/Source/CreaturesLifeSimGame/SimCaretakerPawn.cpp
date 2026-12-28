#include "SimCaretakerPawn.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"

namespace
{
	constexpr double FlySpeed = 800.0;
	constexpr double LowestHeight = 100.0;
	constexpr double HighestHeight = 4000.0;
	constexpr double FurthestOut = 6000.0;
	constexpr double LowestPitch = -85.0;
	constexpr double HighestPitch = 20.0;
}

ASimCaretakerPawn::ASimCaretakerPawn()
{
	PrimaryActorTick.bCanEverTick = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(RootComponent);
}

void ASimCaretakerPawn::Fly(const FVector& Push, float DeltaSeconds)
{
	const FVector Move = GetActorForwardVector() * Push.X + GetActorRightVector() * Push.Y + FVector::UpVector * Push.Z;
	FVector NewLocation = GetActorLocation() + Move * (FlySpeed * DeltaSeconds);
	NewLocation.X = FMath::Clamp(NewLocation.X, -FurthestOut, FurthestOut);
	NewLocation.Y = FMath::Clamp(NewLocation.Y, -FurthestOut, FurthestOut);
	NewLocation.Z = FMath::Clamp(NewLocation.Z, LowestHeight, HighestHeight);
	SetActorLocation(NewLocation);
}

void ASimCaretakerPawn::Look(float TurnRight, float TurnUp)
{
	FRotator Turned = GetActorRotation();
	Turned.Yaw += TurnRight;
	Turned.Pitch = FMath::Clamp(Turned.Pitch + TurnUp, LowestPitch, HighestPitch);
	Turned.Roll = 0.0f;
	SetActorRotation(Turned);
}
