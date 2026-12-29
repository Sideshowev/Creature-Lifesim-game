#pragma once

#include "CoreMinimal.h"
#include "SimScanMemory.h"
#include "GameFramework/HUD.h"
#include "SimHud.generated.h"

class ASimPlayerController;
class FPlaySession;
class FWorld;

// Plain text on the screen: what is said, the chosen wembit, notices and the
// line being typed. It reads the simulation and changes nothing.
UCLASS()
class CREATURESLIFESIMGAME_API ASimHud : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	bool bEverything = false;           // Developer mode is on: the views need no tool.

	void DrawLine(const FString& Text, float X, float Y);
	void DrawCentred(const FString& Text, float CentreX, float Y);

	void DrawSpeech(const ASimPlayerController& PlayerController, const FWorld& World, const FPlaySession& Session);
	void DrawCard(const FWorld& World, int ChosenId);
	void DrawNotices(const FWorld& World, const FPlaySession& Session);
	void DrawTyping(const ASimPlayerController& PlayerController);
	void DrawWorlds(const ASimPlayerController& PlayerController, int WorldInPlay);
	void DrawWembits(const FPlaySession& Session, int MarkedLine);
	void DrawRecords(const FWorld& World, int MarkedLine);
	void DrawKit(const FWorld& World, int MarkedLine);
	void DrawScan(const ASimPlayerController& PlayerController, const FWorld& World);
	void DrawWords(const FWorld& World, int ChosenId, int MarkedLine);
	void DrawChemicals(const FWorld& World, int ChosenId, const TArray<FChemSample>& Samples);
	void DrawBrain(const FWorld& World, int ChosenId, const TArray<FDecisionLine>& Decisions);
	void DrawGraphs(const FWorld& World);
	void DrawBar(const FString& Name, double Share, float X, float Y);
	FVector2D DrawPlate(float Height);   // Returns where the text starts.
	void DrawPage(const FString& Title, const TArray<FString>& Lines, int MarkedLine, const FString& Keys);
};
