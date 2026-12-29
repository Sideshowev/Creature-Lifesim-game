#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SimWorld.h"
#include "SimTreeHouseActor.generated.h"

class ASimValleyActor;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

// Everything that holds up a tree house: the planks of each raised floor and
// ramp, the railings, the posts below, and the tree itself. The room's walls
// and roof are drawn by the cottages. The leaves fade when the camera is near.
UCLASS()
class CREATURESLIFESIMGAME_API ASimTreeHouseActor : public AActor
{
	GENERATED_BODY()

public:
	ASimTreeHouseActor();
	virtual void Tick(float DeltaSeconds) override;

	void SetValley(ASimValleyActor* InValley) { Valley = InValley; }

private:
	struct FTree
	{
		FVector Middle = FVector::ZeroVector;   // The middle of the room's floor, in Unreal units.
		bool bOpen = false;                     // The camera is near.
		float Shown = 1.0f;                     // The leaves: 0 gone, 1 whole.
	};

	void ClearAll();
	void BuildAll(const FWorld& World);
	void BuildFloor(const FWorld& World, int Area);
	void BuildRailings(const FWorld& World, int Area);
	void BuildPosts(const FWorld& World, int Area);
	void BuildTree(const FWorld& World, int Area);

	// One plain shape. Place and Size are in Unreal units. Tree is -1 for a part
	// that never fades, or the index of the tree whose leaves it fades with.
	void AddShape(UStaticMesh* Mesh, const FVector& Place, const FRotator& Turn, const FVector& Size, const FLinearColor& Colour, int Tree = -1);

	// A straight beam between two points in Unreal units. Thickness is in metres.
	// Round beams are cylinders, the others are boxes.
	void AddBeam(const FVector& From, const FVector& To, double Thickness, const FLinearColor& Colour, bool bRound = false, int Tree = -1);

	UPROPERTY()
	TObjectPtr<ASimValleyActor> Valley;

	UPROPERTY()
	TObjectPtr<UStaticMesh> BoxMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> RoundMesh;   // A cylinder that stands upright.

	UPROPERTY()
	TObjectPtr<UStaticMesh> BallMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> FadeMaterial;

	// One of each for every part.
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Shapes;

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Paints;

	TArray<int> TreeOf;     // For each part, as given to AddShape.
	TArray<FTree> Trees;
	int BuiltFor = 0;       // The valley's count of worlds shown when these were built.
};
