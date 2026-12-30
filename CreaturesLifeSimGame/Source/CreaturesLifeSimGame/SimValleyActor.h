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

	// The same, counting the height from the floor of the area it is in.
	static FVector ToUnrealOnFloor(const FWorld& World, int Area, FVec2 Place, double HeightMetres);
	// A thing that stands where it is, with flat sides or nearly so: its shape as it is drawn. False for any other.
	struct FBox3
	{
		FVector Middle = FVector::ZeroVector;
		FVector Half = FVector::ZeroVector;
		FQuat Turn = FQuat::Identity;
	};
	bool FindBox(const FWorldObject& Object, const FPlaySpot& Spot, FBox3& Out) const;
	double FindBedUnder(const FVector& Place, double FloorMetres, double Reach, FVector* OutMiddle = nullptr) const; // How high a creature stands there on a bed, in metres. It steps up from Reach before the edge.
	static double CarriedHeight(const FWorld& World, const FWorldObject& Object); // Metres above the floor: over the head of the wembit that has it, in a Snaggle's mouth, or 0.

	// Where a line of sight first meets a floor, or rather a plane this many
	// metres above one. False if it meets none.
	static bool FindFloor(const FWorld& World, const FVector& Start, const FVector& Direction, double HeightMetres, FVec2& Out);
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
	void HidePlainWembits() { bPlainWembits = false; } // Something else draws them.
	void HidePlainSnaggles() { bPlainSnaggles = false; }
	void SetSnaggleYaw(int Id, double Yaw, const FVector& Behind); // The way its model faces, and how far it is behind. It turns more slowly than the Snaggle in the world does.
	void TurnThing(int ObjectId, double Degrees) { ThingYaws.FindOrAdd(ObjectId) += Degrees; } // It turns with the wembit that carries it, and stays so when put down.
	double GetThingYaw(int ObjectId) const { return ThingYaws.FindRef(ObjectId); }
	// What a wembit eats from its paws. The wembits say so anew in each frame. False if another holds it.
	void ClearPaws() { InPaws.Reset(); OnGround.Reset(); }
	bool HoldInPaws(int ObjectId, int CreatureId, const FVector& Middle);
	void KeepOnGround(int ObjectId) { OnGround.Add(ObjectId); } // The hands on it only push or pull it. It rolls.
	bool IsOnGround(int ObjectId) const { return OnGround.Contains(ObjectId); }
	// Where the middle of a loose thing was drawn in the last frame.
	void NoteShownThing(int ObjectId, const FVector& Middle) { ShownThings.Add(ObjectId, Middle); }
	bool FindShownThing(int ObjectId, FVector& Out) const;
	void MoveInPaws(int ObjectId, int CreatureId, const FVector& Middle); // Only what that one holds.
	int FindInPaws(int ObjectId, FVector& OutMiddle) const; // The wembit, or NoCreature.
	bool FindInMouth(const FWorldObject& Object, FVector& Out) const; // Where a Snaggle's model holds this, if one carries it off.
	void HidePlainEggs() { bPlainEggs = false; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	TUniquePtr<FWorld> MakeNewWorld(const FFirstEggs& Eggs) const;
	void PutInPlay(TUniquePtr<FWorld> NewWorld, int NewId);
	void DrawGround();
	void DrawThings();
	void DrawSnaggle(int Id);
	TMap<int, TPair<int, FVector>> InPaws;
	TSet<int> OnGround;
	TMap<int, FVector> ShownThings;
	TMap<int, double> ThingYaws; // Only of things that were carried. Not saved.
	TArray<double> SnaggleYaws; // In the order of their ids.
	TArray<FVector> SnagglesBehind;

	// In this order, so the session is destroyed first.
	TUniquePtr<FWorld> SimWorld;
	TUniquePtr<FPlaySession> Session;

	TUniquePtr<FWorldShelf> Shelf;
	int WorldsShown = 0;
	int WorldId = 0;             // 0 until the world is on the shelf.
	bool bSaveFailed = false;
	bool bPlainWembits = true;   // Drawn here, as a ball and a cone.
	bool bPlainSnaggles = true;  // Drawn here too, from plain shapes.
	bool bPlainEggs = true;      // As a ball.
	bool bShotRun = false;       // Started with -SimShot: the same world each time, never saved.

	// One for each row of the table.
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Looks;

	double SecondsToLogLine = 10.0;
	double SecondsPlayed = 0.0;   // Real time, for the screenshot.
	bool bShotAsked = false;
	bool bExitAsked = false;
};