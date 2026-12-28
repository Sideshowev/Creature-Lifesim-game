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
	constexpr int MostPageLines = 15;
	constexpr int MostRosterLines = 256;
	constexpr float PageWidth = 760.0f;
	constexpr float BarStart = 100.0f;
	constexpr float BarWidth = 120.0f;

	FString NameOr(const char* Name, const TCHAR* Otherwise)
	{
		return Name[0] != 0 ? FString(UTF8_TO_TCHAR(Name)) : FString(Otherwise);
	}

	// The areas of the valley, in the order SimWorldKit makes them.
	const TCHAR* PlaceName(int Area)
	{
		switch (Area)
		{
		case 0: return TEXT("in the Cradle");
		case 1: return TEXT("on the Terraces");
		case 2: return TEXT("in the Works");
		case 3: return TEXT("in the Tangle");
		default: break;
		}
		return TEXT("in a hall");
	}

	FString ParentName(const FWorld& World, int ParentId)
	{
		const FLifeRecord* Parent = World.FindRecord(ParentId);
		return Parent ? NameOr(Parent->Name.data(), TEXT("no name")) : FString(TEXT("unknown"));
	}

	FString ParentsOf(const FWorld& World, const FLifeRecord& Record)
	{
		if (Record.MotherId == SimWorld::NoCreature && Record.FatherId == SimWorld::NoCreature)
		{
			return TEXT("from the first eggs");
		}
		return FString::Printf(TEXT("parents: %s and %s"), *ParentName(World, Record.MotherId), *ParentName(World, Record.FatherId));
	}

	const TCHAR* HowItEnded(const FLifeRecord& Record)
	{
		if (!Record.bDead)
		{
			return TEXT("alive");
		}
		switch (Record.Cause)
		{
		case ECauseOfDeath::Starved: return TEXT("starved");
		case ECauseOfDeath::Hurt: return TEXT("died of its wounds");
		case ECauseOfDeath::OldAge: return TEXT("died of old age");
		default: break;
		}
		return TEXT("died");
	}

	FString NameOrWembit(const FWorld& World, int CreatureId)
	{
		FCaretakerCard Card;
		if (SimInspect::ReadCaretakerCard(World, CreatureId, Card) && Card.Name[0] != 0)
		{
			return UTF8_TO_TCHAR(Card.Name.data());
		}
		return TEXT("A wembit");
	}

	const TCHAR* WhatItDoes(ETool Tool)
	{
		switch (Tool)
		{
		case ETool::HealthScanner: return TEXT("a wembit's health and age, on its card");
		case ETool::DriveScanner: return TEXT("what a wembit feels, on its card");
		case ETool::WordLog: return TEXT("the words a wembit knows");
		case ETool::FamilyLog: return TEXT("a wembit's parents and children, on its card");
		case ETool::Beacon: return TEXT("press B for a sound that carries far");
		case ETool::ChemScanner: return TEXT("a wembit's chemicals over time");
		case ETool::BrainScanner: return TEXT("what a wembit attends to, and why it acts");
		default: break;
		}
		return TEXT("");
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

	if (PlayerController->GetPage() == ESimPage::Wembits)
	{
		DrawWembits(*Session, PlayerController->GetMarkedLine());
	}
	else if (PlayerController->GetPage() == ESimPage::Records)
	{
		DrawRecords(*World, PlayerController->GetMarkedLine());
	}
	else if (PlayerController->GetPage() == ESimPage::Kit)
	{
		DrawKit(*World, PlayerController->GetMarkedLine());
	}
	if (PlayerController->IsShowingWorlds())
	{
		DrawWorlds(*PlayerController, Valley->GetWorldId());
	}
	if (Valley->DidLastSaveFail())
	{
		DrawCentred(TEXT("The world could not be saved. Is the disk full?"), Canvas->ClipX / 2.0f, Canvas->ClipY - Margin - LineHeight);
	}
	const ETool Found = PlayerController->GetToolJustFound();
	if (Found != ETool::None)
	{
		const FString Name = FString(UTF8_TO_TCHAR(SimInspect::NameOf(Found))).ToLower();
		DrawCentred(TEXT("You found the ") + Name, Canvas->ClipX / 2.0f, Canvas->ClipY - Margin - 3.0f * LineHeight);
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
		DrawBar(TEXT("Health"), Card.Health, Y);
		Y += LineHeight;

		FString AgeStr = FString::Printf(TEXT("Age %.1f hours"), Card.AgeHours);
		DrawLine(AgeStr, Margin, Y);
		Y += LineHeight;
	}

	if (Card.bHasDrives)
	{
		for (int i = 0; i < SimTypes::DriveCount; ++i)
		{
			const EDrive Drive = static_cast<EDrive>(i);
			DrawBar(Drive == EDrive::UrgeToMate ? FString(TEXT("Mating urge")) : FString(UTF8_TO_TCHAR(SimTypes::NameOf(Drive))), Card.Drives[i], Y);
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
		DrawLine(TEXT("Enter: speak   L: wembits   R: records   K: tools   F5: worlds"), Margin, Canvas->ClipY - Margin - LineHeight);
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

void ASimHud::DrawWembits(const FPlaySession& Session, int MarkedLine)
{
	FRosterLine Roster[MostRosterLines];
	const int Count = Session.ReadRoster(Roster, MostRosterLines);

	TArray<FString> Lines;
	for (int Index = 0; Index < Count; ++Index)
	{
		const FRosterLine& Line = Roster[Index];
		if (Line.bEgg)
		{
			Lines.Add(FString::Printf(TEXT("An egg, %s"), PlaceName(Line.Where.Area)));
		}
		else
		{
			const FString Stage = FString(UTF8_TO_TCHAR(SimInspect::NameOf(Line.Stage))).ToLower();
			Lines.Add(FString::Printf(TEXT("%s, %s, %s"), *NameOr(Line.Name.data(), TEXT("No name yet")), *Stage, PlaceName(Line.Where.Area)));
		}
	}
	DrawPage(FString::Printf(TEXT("Wembits and eggs: %d"), Lines.Num()), Lines, MarkedLine, TEXT("Up, Down: move   Enter: go there   L: close"));
}

void ASimHud::DrawRecords(const FWorld& World, int MarkedLine)
{
	TArray<FString> Lines;
	for (int Index = World.GetRecordCount() - 1; Index >= 0; --Index)
	{
		const FLifeRecord& Record = World.GetRecordAt(Index);
		const double Hours = Record.bDead ? Record.AgeHours : (World.GetSeconds() - Record.HatchedAtSeconds) / 3600.0;
		const TCHAR* Sex = Record.Sex == ESex::Female ? TEXT("female") : TEXT("male");
		Lines.Add(FString::Printf(TEXT("%s, %s, %s, %.1f hours, %s"),
			*NameOr(Record.Name.data(), TEXT("No name")), Sex, *ParentsOf(World, Record),
			Hours, HowItEnded(Record)));
	}
	DrawPage(FString::Printf(TEXT("Records: %d"), Lines.Num()), Lines, MarkedLine, TEXT("Up, Down: move   R: close"));
}

void ASimHud::DrawKit(const FWorld& World, int MarkedLine)
{
	TArray<FString> Lines;
	for (int Index = 1; Index < SimWorld::ToolCount; ++Index)
	{
		const ETool Tool = static_cast<ETool>(Index);
		if (World.HasTool(Tool))
		{
			Lines.Add(FString::Printf(TEXT("%s: %s"), UTF8_TO_TCHAR(SimInspect::NameOf(Tool)), WhatItDoes(Tool)));
		}
	}
	if (Lines.IsEmpty())
	{
		Lines.Add(TEXT("Nothing yet. The Sennow left their tools about the valley."));
	}
	DrawPage(TEXT("Tool kit"), Lines, MarkedLine, TEXT("K: close"));
}

void ASimHud::DrawBar(const FString& Name, double Share, float Y)
{
	const float Filled = BarWidth * static_cast<float>(FMath::Clamp(Share, 0.0, 1.0));
	DrawLine(Name, Margin, Y);
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f), Margin + BarStart, Y + 4.0f, BarWidth, LineHeight - 8.0f);
	DrawRect(FLinearColor(0.2f, 0.8f, 0.85f, 0.9f), Margin + BarStart, Y + 4.0f, Filled, LineHeight - 8.0f);
}

void ASimHud::DrawPage(const FString& Title, const TArray<FString>& Lines, int MarkedLine, const FString& Keys)
{
	const int Shown = FMath::Min(Lines.Num(), MostPageLines);
	const int First = FMath::Clamp(MarkedLine - MostPageLines / 2, 0, Lines.Num() - Shown);
	const float Height = (Shown + 4) * LineHeight + 2.0f * Margin;
	const float Left = (Canvas->ClipX - PageWidth) / 2.0f;
	const float Top = (Canvas->ClipY - Height) / 2.0f;
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f), Left, Top, PageWidth, Height);

	float Y = Top + Margin;
	DrawLine(Title, Left + Margin, Y);
	Y += 2.0f * LineHeight;
	for (int Index = First; Index < First + Shown; ++Index)
	{
		DrawLine((Index == MarkedLine ? TEXT("> ") : TEXT("   ")) + Lines[Index], Left + Margin, Y);
		Y += LineHeight;
	}
	DrawLine(Keys, Left + Margin, Y + LineHeight);
}
