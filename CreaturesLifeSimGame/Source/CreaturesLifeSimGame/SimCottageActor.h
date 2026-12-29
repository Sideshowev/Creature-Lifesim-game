#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SimWorld.h"
#include "SimCottageActor.generated.h"

class ASimValleyActor;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

// The walls and roof of every cottage. From afar a cottage is whole. When the
// camera comes near, the roof fades away, and so do the walls on the camera's
// side, down to a low stone base, so the wembits inside can be watched.
UCLASS()
class CREATURESLIFESIMGAME_API ASimCottageActor : public AActor
{
	GENERATED_BODY()

public:
	ASimCottageActor();
	virtual void Tick(float DeltaSeconds) override;

	void SetValley(ASimValleyActor* InValley) { Valley = InValley; }

private:
	// The parts of a cottage that fade together. Base never fades.
	enum EGroup { East, West, North, South, Roof, GroupCount, Base = GroupCount };

	struct FCottage
	{
		FVec2 Centre;
		FVec2 HalfSize;
		int Area = SimWorld::NoArea;
		double Floor = 0.0;                                    // Metres above the ground. More than 0 for a tree house.
		bool bOpen = false;                                    // The camera is near.
		float Shown[GroupCount] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f }; // 0 gone, 1 whole.
	};

	struct FPart
	{
		int Cottage = 0;
		int Group = Base;
		bool bWindow = false;   // Glows when the lamps inside are lit.
	};

	void ClearCottages();
	void BuildCottages(const FWorld& World);
	void BuildWall(const FWorld& World, int Cottage, EGroup Side);
	void BuildRoof(int Cottage);

	// One box. Place and Size are in Unreal units.
	void AddBox(int Cottage, int Group, const FVector& Place, const FRotator& Turn, const FVector& Size, const FLinearColor& Colour, bool bWindow = false);

	// A box standing in a wall. From and To are metres along the wall, from its middle
	// toward the east or the north. Bottom and Top are heights in metres.
	void AddWallBox(int Cottage, EGroup Side, int Group, double From, double To, double Bottom, double Top, double Thickness, const FLinearColor& Colour, bool bWindow = false);

	UPROPERTY()
	TObjectPtr<ASimValleyActor> Valley;

	UPROPERTY()
	TObjectPtr<UStaticMesh> BoxMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> FadeMaterial;

	// One of each for every part.
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Boxes;

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Paints;

	TArray<FPart> Parts;
	TArray<FCottage> Cottages;
	int BuiltFor = 0;   // The valley's count of worlds shown when these were built.
};
