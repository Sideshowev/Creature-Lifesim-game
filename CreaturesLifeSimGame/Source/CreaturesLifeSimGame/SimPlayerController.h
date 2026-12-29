#pragma once

#include "CoreMinimal.h"
#include "SimFirstEggs.h"
#include "SimPlay.h"
#include "SimScanMemory.h"
#include "SimShelf.h"
#include "GameFramework/PlayerController.h"
#include "SimPlayerController.generated.h"

class ASimValleyActor;

// A page of lines over the view.
enum class ESimPage : uint8
{
	None,
	Wembits,
	Records,
	Kit,
	Words,
	Chemicals,
	Brain,
	Family,
	Settings,
	Areas,       // From here on, only in developer mode.
	Events,
	Graphs,
	Genes
};

// Tells the session where the mouse is, what its button does and what is typed,
// and moves the camera. The rules of the hand are in FPlaySession, not here.
UCLASS()
class CREATURESLIFESIMGAME_API ASimPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ASimPlayerController();
	virtual void PlayerTick(float DeltaTime) override;
	virtual bool InputKey(const FInputKeyEventArgs& Params) override;

	ASimValleyActor* FindValley();

	// For the HUD to show.
	const FString& GetTypedLine() const { return TypedLine; }
	bool IsTyping() const { return bTyping; }
	int GetChosenId() const { return ChosenId; }
	bool IsShowingWorlds() const { return bShowingWorlds; }
	const std::vector<FWorldCard>& GetWorlds() const { return Worlds; }
	bool IsChoosingEggs() const { return bChoosingEggs; }
	const FFirstEggs& GetFirstEggs() const { return FirstEggs; }
	ESimPage GetPage() const { return Page; }
	int GetMarkedLine() const { return MarkedLine; }
	bool IsDeveloperMode() const { return bDeveloperMode; }
	const FScanMemory& GetScans() const { return Scans; }
	ETool GetToolJustFound() const;     // None, unless it was in the last few seconds.

protected:
	virtual void BeginPlay() override;

private:
	void TypeKey(const FKey& Key);
	void FinishTyping();
	void ShowWorlds(bool bShow);
	void PickWorld(const FKey& Key);
	void UseEggKey(const FKey& Key);
	void ArriveInAnotherWorld();
	void TurnTo(ESimPage NewPage);
	bool CanShow(ESimPage Asked);      // False for a page whose tool is not found yet.
	bool UsePageKey(const FKey& Key);  // False if the key means nothing to a page.
	void KeepMarkInside();
	void GoToMarked();
	void NoteFoundTool(const FWorld& World, bool bFound);

	FVector ReadFlyKeys() const;
	void LookAround(const FVector2D& MouseMoved);
	FPlayPointer PointerUnderMouse(const FPlaySession& Session) const;
	void MoveHand(FPlaySession& Session);

	void ChooseNext(const FPlaySession& Session);
	void KeepFollowing(const FPlaySession& Session, float DeltaTime);
	void GoToOldestNotice(FPlaySession& Session);
	void GoTo(FPlaySession& Session, const FPlaySpot& Spot);
	void TellWhatIsWatched(FPlaySession& Session) const;

	// How far the mouse moved this frame: right and up.
	FVector2D ReadMouseMovement();

	TWeakObjectPtr<ASimValleyActor> FoundValley;
	FVector2D LastMousePosition = FVector2D::ZeroVector;
	bool bHasLastMousePosition = false;

	FString TypedLine;
	bool bTyping = false;
	int ChosenId = SimWorld::NoCreature;

	// The list of worlds, read once when it is opened.
	bool bShowingWorlds = false;
	bool bPausedBefore = false;
	std::vector<FWorldCard> Worlds;
	bool bChoosingEggs = false;         // In place of the list, for a new world. MarkedLine is the egg.
	FFirstEggs FirstEggs;

	ESimPage Page = ESimPage::None;
	int MarkedLine = 0;
	bool bDeveloperMode = false;        // Off each time the game starts.

	uint32 KitBefore = 0;               // The tools in the kit one frame ago: one bit for each ETool.
	ETool FoundTool = ETool::None;
	double FoundAtSeconds = 0.0;

	FScanMemory Scans;
};
