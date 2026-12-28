#include "SimHud.h"
#include "SimPlayerController.h"
#include "SimValleyActor.h"
#include "SimInspect.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"

namespace
{
	constexpr float Margin = 20.0f;
	constexpr float LineHeight = 20.0f;
	constexpr double SpeechHeight = 1.3; // metres
	constexpr int MostNotices = 5;
	constexpr int MostWordsShown = 64;
	constexpr int WordsOnALine = 6;

	FString NameOrWembit(const FWorld& World, int CreatureId)
	{
		FCaretakerCard Card;
		if (SimInspect::ReadCaretakerCard(World, CreatureId, Card) && Card.Name[0] != 0)
		{
			return UTF8_TO_TCHAR(Card.Name.data());
		}
		return TEXT("A wembit");
	}
}

void ASimHud::DrawHUD()
{
	Super::DrawHUD();
	ASimPlayerController* PlayerController = Cast<ASimPlayerController>(GetOwningPlayerController());
	if (!PlayerController || !Canvas || !PlayerController->FindValley())
	{
		return;
	}
	ASimValleyActor* Valley = PlayerController->FindValley();
	FWorld* World = Valley->GetSimWorld();
	FPlaySession* Session = Valley->GetSession();
	if (!World || !Session)
	{
		return;
	}

	DrawSpeech(*PlayerController, *World, *Session);
	DrawCard(*World, PlayerController->GetChosenId());
	DrawNotices(*World, *Session);
	DrawTyping(*PlayerController);

	if (Session->IsPaused())
	{
		DrawCentred(TEXT("Paused"), Canvas->ClipX / 2.0f, Margin);
	}

	if (PlayerController->IsShowingWorlds())
	{
		DrawWorlds(*PlayerController, Valley->GetWorldId());
	}
	if (Valley->DidLastSaveFail())
	{
		DrawCentred(TEXT("The world could not be saved. Is the disk full?"), Canvas->ClipX / 2.0f, Canvas->ClipY - Margin - LineHeight);
	}
}

void ASimHud::DrawLine(const FString& Text, float X, float Y)
{
	UFont* Font = GEngine->GetMediumFont();
	DrawText(Text, FLinearColor::Black, X + 1.0f, Y + 1.0f, Font);
	DrawText(Text, FLinearColor::White, X, Y, Font);
}

void ASimHud::DrawCentred(const FString& Text, float CentreX, float Y)
{
	UFont* Font = GEngine->GetMediumFont();
	float Width = 0.0f;
	float Height = 0.0f;
	GetTextSize(Text, Width, Height, Font);
	DrawLine(Text, CentreX - Width / 2.0f, Y);
}

void ASimHud::DrawSpeech(const ASimPlayerController& PlayerController, const FWorld& World, const FPlaySession& Session)
{
	int Count = World.GetUtteranceCount();
	for (int Index = 0; Index < Count; ++Index)
	{
		const FUtterance& Said = World.GetUtteranceAt(Index);
		if (Said.WordCount == 0)
		{
			continue;
		}

		bool bSaidMoreSince = false;
		for (int Later = Index + 1; Later < Count; ++Later)
		{
			const FUtterance& Next = World.GetUtteranceAt(Later);
			bSaidMoreSince = bSaidMoreSince || (Next.SpeakerId == Said.SpeakerId && Next.WordCount > 0);
		}
		if (bSaidMoreSince)
		{
			continue;
		}

		FVec2 Place = Said.Position;
		if (Said.SpeakerId != SimWorld::NoCreature)
		{
			FPlaySpot Spot;
			if (!Session.GetCreaturePose(Said.SpeakerId, Spot))
			{
				continue;
			}
			Place = Spot.Position;
		}

		FVector Point = ASimValleyActor::ToUnreal(Place, SpeechHeight);
		FVector Eye;
		FRotator Turn;
		PlayerController.GetPlayerViewPoint(Eye, Turn);
		if (FVector::DotProduct(Point - Eye, Turn.Vector()) <= 0.0)
		{
			continue;
		}

		FString Words;
		for (int i = 0; i < Said.WordCount && i < MostWordsShown; ++i)
		{
			if (i > 0)
			{
				Words += TEXT(" ");
			}
			Words += UTF8_TO_TCHAR(Said.Words[i].data());
		}

		FVector Projected = Project(Point);
		DrawCentred(Words, Projected.X, Projected.Y);
	}
}

void ASimHud::DrawCard(const FWorld& World, int ChosenId)
{
	if (ChosenId == SimWorld::NoCreature)
	{
		return;
	}

	FCaretakerCard Card;
	if (!SimInspect::ReadCaretakerCard(World, ChosenId, Card))
	{
		return;
	}

	float Y = Margin;

	if (Card.Name[0] != 0)
	{
		DrawLine(UTF8_TO_TCHAR(Card.Name.data()), Margin, Y);
	}
	else
	{
		DrawLine(TEXT("Unnamed"), Margin, Y);
	}
	Y += LineHeight;
	DrawLine(SimInspect::NameOf(Card.Stage), Margin, Y);
	Y += LineHeight;

	if (Card.Sex == ESex::Female)
	{
		DrawLine(TEXT("Female"), Margin, Y);
	}
	else
	{
		DrawLine(TEXT("Male"), Margin, Y);
	}
	Y += LineHeight;

	if (Card.bDead)
	{
		DrawLine(TEXT("Dead"), Margin, Y);
		Y += LineHeight;
	}

	FWordText WordsHeard[MostWordsShown];
	int WordsCount = SimInspect::ReadWordsHeard(World, ChosenId, WordsHeard, MostWordsShown);
	FString Line = TEXT("Says: ");
	for (int i = 0; i < WordsCount; ++i)
	{
		Line += UTF8_TO_TCHAR(WordsHeard[i].data());
		const bool bLast = i == WordsCount - 1;
		if (!bLast)
		{
			Line += TEXT(", ");
		}
		if (bLast || (i + 1) % WordsOnALine == 0)
		{
			DrawLine(Line, Margin, Y);
			Y += LineHeight;
			Line.Empty();
		}
	}
	if (Card.bHasHealth)
	{
		FString HealthStr = FString::Printf(TEXT("Health %.2f"), Card.Health);
		DrawLine(HealthStr, Margin, Y);
		Y += LineHeight;

		FString AgeStr = FString::Printf(TEXT("Age %.1f hours"), Card.AgeHours);
		DrawLine(AgeStr, Margin, Y);
		Y += LineHeight;
	}

	if (Card.bHasDrives)
	{
		for (int i = 0; i < SimTypes::DriveCount; ++i)
		{
			FString DriveStr = FString::Printf(TEXT("%s %.2f"), UTF8_TO_TCHAR(SimTypes::NameOf(static_cast<EDrive>(i))), Card.Drives[i]);
			DrawLine(DriveStr, Margin, Y);
			Y += LineHeight;
		}
	}

	if (Card.bHasFamily)
	{
		if (Card.MotherId != SimWorld::NoCreature)
		{
			FString MotherStr = TEXT("Mother: ") + NameOrWembit(World, Card.MotherId);
			DrawLine(MotherStr, Margin, Y);
			Y += LineHeight;
		}

		if (Card.FatherId != SimWorld::NoCreature)
		{
			FString FatherStr = TEXT("Father: ") + NameOrWembit(World, Card.FatherId);
			DrawLine(FatherStr, Margin, Y);
			Y += LineHeight;
		}

		FString ChildrenStr = FString::Printf(TEXT("Children: %d"), Card.Children);
		DrawLine(ChildrenStr, Margin, Y);
		Y += LineHeight;
	}

	if (Card.bHasWords)
	{
		FString WordsKnownStr = FString::Printf(TEXT("Words it knows: %d"), Card.WordsKnown);
		DrawLine(WordsKnownStr, Margin, Y);
	}
}

void ASimHud::DrawNotices(const FWorld& World, const FPlaySession& Session)
{
	int Count = Session.GetNoticeCount();
	int Drawn = 0;

	auto DrawAtRight = [this](const FString& Text, float Y) {
		UFont* Font = GEngine->GetMediumFont();
		float Width = 0.0f;
		float Height = 0.0f;
		GetTextSize(Text, Width, Height, Font);
		DrawLine(Text, Canvas->ClipX - Margin - Width, Y);
	};

	for (int Index = Count - 1; Index >= 0 && Drawn < MostNotices; --Index)
	{
		const FPlayNotice& Notice = Session.GetNoticeAt(Index);
		if (Notice.bSeen)
		{
			continue;
		}

		FString Text;
		switch (Notice.Event.Type)
		{
			case EWorldEvent::EggLaid:
				Text = TEXT("An egg was laid");
				break;
			case EWorldEvent::Hatched:
				Text = NameOrWembit(World, Notice.Event.CreatureId) + TEXT(" hatched");
				break;
			case EWorldEvent::InTrouble:
				Text = NameOrWembit(World, Notice.Event.CreatureId) + TEXT(" is in trouble");
				break;
			case EWorldEvent::Died:
				Text = NameOrWembit(World, Notice.Event.CreatureId) + TEXT(" died");
				break;
			default:
				continue;
		}

		DrawAtRight(Text, Margin + Drawn * LineHeight);
		++Drawn;
	}

	if (Drawn > 0)
	{
		DrawAtRight(TEXT("N: go there"), Margin + Drawn * LineHeight);
	}
}

void ASimHud::DrawTyping(const ASimPlayerController& PlayerController)
{
	if (PlayerController.IsTyping())
	{
		FString Text = TEXT("> ") + PlayerController.GetTypedLine();
		DrawLine(Text, Margin, Canvas->ClipY - Margin - LineHeight);
	}
	else
	{
		DrawLine(TEXT("Enter: speak"), Margin, Canvas->ClipY - Margin - LineHeight);
	}
}

void ASimHud::DrawWorlds(const ASimPlayerController& PlayerController, int WorldInPlay)
{
	const std::vector<FWorldCard>& Worlds = PlayerController.GetWorlds();
	int Count = static_cast<int>(Worlds.size());
	for (int Index = 0; Index < Count; ++Index)
	{
		const FWorldCard& World = Worlds[Index];
		float Y = Canvas->ClipY / 2.0f - (Count + 1) * LineHeight / 2.0f + Index * LineHeight;
		FString Name = UTF8_TO_TCHAR(World.Name.c_str());
		FString Text;
		if (World.bBroken)
		{
			Text = FString::Printf(TEXT("%d: %s, cannot be read"), Index + 1, *Name);
		}
		else
		{
			Text = FString::Printf(TEXT("%d: %s, %.1f hours, %d living"), Index + 1, *Name, World.HoursPlayed, World.Living);
			if (World.Id == WorldInPlay)
			{
				Text += TEXT(" (this one)");
			}
		}
		DrawCentred(Text, Canvas->ClipX / 2.0f, Y);
	}
	DrawCentred(TEXT("0: a new world"), Canvas->ClipX / 2.0f, Canvas->ClipY / 2.0f + (Count - 1) * LineHeight / 2.0f);
}
