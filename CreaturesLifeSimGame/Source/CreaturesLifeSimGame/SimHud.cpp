#include "SimHud.h"
#include "SimDeveloperPages.h"
#include "SimFamilyPage.h"
#include "SimGenePage.h"
#include "SimPlayerController.h"
#include "SimSettingsPage.h"
#include "SimValleyActor.h"
#include "SimViews.h"
#include "SimWorldGraphs.h"
#include "SimInspect.h"
#include "SimOpenValley.h"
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
	constexpr int MostListedLines = 256;
	constexpr float PageWidth = 760.0f;
	constexpr float BarStart = 100.0f;
	constexpr float BarWidth = 120.0f;
	constexpr float GraphStart = 130.0f;
	constexpr float GraphRow = 32.0f;
	constexpr float GraphHeight = 26.0f;
	constexpr int FewestGraphSteps = 24;
	constexpr float GraphNumbers = 150.0f;

	FString NameOr(const char* Name, const TCHAR* Otherwise)
	{
		return Name[0] != 0 ? FString(UTF8_TO_TCHAR(Name)) : FString(Otherwise);
	}

	// The areas of the valley, in the order SimWorldKit makes them.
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
		case ECauseOfDeath::Snaggle: return TEXT("was killed by a Snaggle");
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
		case ETool::WordLog: return TEXT("press T for the words a wembit knows");
		case ETool::FamilyLog: return TEXT("press G for a wembit's parents, children and line");
		case ETool::Beacon: return TEXT("press B for a sound that carries far");
		case ETool::ChemScanner: return TEXT("press C for a wembit's chemicals over time");
		case ETool::BrainScanner: return TEXT("press M for what a wembit attends to, and why it acts");
		default: break;
		}
		return TEXT("");
	}

	FString DriveName(EDrive Drive)
	{
		return Drive == EDrive::UrgeToMate ? FString(TEXT("Mating urge")) : FString(UTF8_TO_TCHAR(SimTypes::NameOf(Drive)));
	}

	FString ChemicalName(EChemical Chemical)
	{
		switch (Chemical)
		{
		case EChemical::StoredFood: return TEXT("Food eaten");
		case EChemical::UrgeToMate: return DriveName(EDrive::UrgeToMate);
		default: break;
		}
		return UTF8_TO_TCHAR(SimTypes::NameOf(Chemical));
	}

	const TCHAR* ThingName(int Kind)
	{
		switch (static_cast<EObjectKind>(Kind))
		{
		case EObjectKind::Self: return TEXT("itself");
		case EObjectKind::Hand: return TEXT("your hand");
		case EObjectKind::Creature: return TEXT("a wembit");
		case EObjectKind::Egg: return TEXT("an egg");
		case EObjectKind::Food: return TEXT("food");
		case EObjectKind::Fruit: return TEXT("fruit");
		case EObjectKind::Plant: return TEXT("a plant");
		case EObjectKind::Toy: return TEXT("a toy");
		case EObjectKind::Machine: return TEXT("a machine");
		case EObjectKind::Switch: return TEXT("a lever");
		case EObjectKind::Door: return TEXT("a door");
		case EObjectKind::Lift: return TEXT("a lift");
		case EObjectKind::Bed: return TEXT("a bed");
		case EObjectKind::Hazard: return TEXT("a danger");
		case EObjectKind::Critter: return TEXT("a Snaggle");
		case EObjectKind::Gadget: return TEXT("a device");
		default: break;
		}
		return TEXT("something");
	}

	FString ActionName(EAction Action)
	{
		return FString(UTF8_TO_TCHAR(SimTypes::NameOf(Action))).ToLower();
	}

	FString MeaningOf(const FWordLine& Word)
	{
		switch (Word.Meaning)
		{
		case EWordMeaning::Kind: return ThingName(Word.Index);
		case EWordMeaning::Action: return TEXT("to ") + ActionName(static_cast<EAction>(Word.Index));
		case EWordMeaning::Drive: return DriveName(static_cast<EDrive>(Word.Index)).ToLower();
		case EWordMeaning::Praise: return TEXT("praise");
		case EWordMeaning::Scold: return TEXT("a scolding");
		case EWordMeaning::OwnName: return TEXT("its own name");
		default: break;
		}
		return TEXT("nothing yet");
	}

	FString LookingAt(const FDecisionLine& Made)
	{
		return Made.FocusKind >= 0 ? FString(ThingName(Made.FocusKind)) : FString(TEXT("nothing"));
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

	bEverything = PlayerController->IsDeveloperMode();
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
	else if (PlayerController->GetPage() == ESimPage::Settings)
	{
		DrawPage(TEXT("World settings"), SimSettingsPage::ReadLines(*World, PlayerController->IsDeveloperMode()), PlayerController->GetMarkedLine(), TEXT("Left, Right: change   Up, Down: move   O: close"));
	}
	else if (PlayerController->GetPage() == ESimPage::Areas)
	{
		DrawPage(TEXT("Areas"), SimDeveloperPages::ReadAreas(*World), PlayerController->GetMarkedLine(), TEXT("Up, Down: move   V: close"));
	}
	else if (PlayerController->GetPage() == ESimPage::Events)
	{
		DrawPage(TEXT("Event log, the newest first"), SimDeveloperPages::ReadEvents(*World), PlayerController->GetMarkedLine(), TEXT("Up, Down: move   H: close"));
	}
	else if (PlayerController->GetPage() == ESimPage::Graphs)
	{
		DrawGraphs(*World);
	}
	else if (PlayerController->GetPage() != ESimPage::None)
	{
		DrawScan(*PlayerController, *World);
	}
	if (PlayerController->IsChoosingEggs())
	{
		DrawPage(TEXT("A new world: the first eggs"), PlayerController->GetFirstEggs().ReadLines(), PlayerController->GetMarkedLine(),
			TEXT("Left, Right: change   Up, Down: move   Enter: start this world   Escape: back"));
	}
	else if (PlayerController->IsShowingWorlds())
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
		int Area = Said.Area;
		if (Said.SpeakerId != SimWorld::NoCreature)
		{
			FPlaySpot Spot;
			if (!Session.GetCreaturePose(Said.SpeakerId, Spot))
			{
				continue;
			}
			Place = Spot.Position;
			Area = Spot.Area;
		}

		FVector Point = ASimValleyActor::ToUnrealOnFloor(World, Area, Place, SpeechHeight);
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
	if (!SimViews::ReadCard(World, ChosenId, bEverything, Card))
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
		DrawBar(TEXT("Health"), Card.Health, Margin, Y);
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
			DrawBar(DriveName(Drive), Card.Drives[i], Margin, Y);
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
			case EWorldEvent::SnaggleStruck:
				Text = NameOrWembit(World, Notice.Event.CreatureId) + TEXT(" was hurt by a Snaggle");
				break;
			case EWorldEvent::SnaggleTookEgg:
			{
				const FString Mother = NameOrWembit(World, Notice.Event.CreatureId);
				Text = Mother == NameOrWembit(World, SimWorld::NoCreature) ? FString(TEXT("A Snaggle took an egg")) : TEXT("A Snaggle took the egg of ") + Mother;
				break;
			}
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
		DrawLine(TEXT("Enter: speak   L: wembits   R: records   K: tools   O: settings   F5: worlds"), Margin, Canvas->ClipY - Margin - LineHeight);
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
	FRosterLine Roster[MostListedLines];
	const int Count = Session.ReadRoster(Roster, MostListedLines);

	TArray<FString> Lines;
	for (int Index = 0; Index < Count; ++Index)
	{
		const FRosterLine& Line = Roster[Index];
		if (Line.bEgg)
		{
			Lines.Add(FString::Printf(TEXT("An egg, at %s"), UTF8_TO_TCHAR(SimOpenValley::NameOfPlace(Session.GetWorld(), Line.Where.Area))));
		}
		else
		{
			const FString Stage = FString(UTF8_TO_TCHAR(SimInspect::NameOf(Line.Stage))).ToLower();
			Lines.Add(FString::Printf(TEXT("%s, %s, at %s"), *NameOr(Line.Name.data(), TEXT("No name yet")), *Stage, UTF8_TO_TCHAR(SimOpenValley::NameOfPlace(Session.GetWorld(), Line.Where.Area))));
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

void ASimHud::DrawBar(const FString& Name, double Share, float X, float Y)
{
	const float Filled = BarWidth * static_cast<float>(FMath::Clamp(Share, 0.0, 1.0));
	DrawLine(Name, X, Y);
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f), X + BarStart, Y + 4.0f, BarWidth, LineHeight - 8.0f);
	DrawRect(FLinearColor(0.2f, 0.8f, 0.85f, 0.9f), X + BarStart, Y + 4.0f, Filled, LineHeight - 8.0f);
}

void ASimHud::DrawScan(const ASimPlayerController& PlayerController, const FWorld& World)
{
	const int ChosenId = PlayerController.GetChosenId();
	if (World.FindCreature(ChosenId) == nullptr)
	{
		DrawPage(TEXT("No wembit is chosen"), { TEXT("Press Tab, or point at one and press the middle mouse button.") }, 0, TEXT("Escape: close"));
		return;
	}

	if (PlayerController.GetPage() == ESimPage::Words)
	{
		DrawWords(World, ChosenId, PlayerController.GetMarkedLine());
	}
	else if (PlayerController.GetPage() == ESimPage::Chemicals)
	{
		DrawChemicals(World, ChosenId, PlayerController.GetScans().GetSamples(ChosenId));
	}
	else if (PlayerController.GetPage() == ESimPage::Family)
	{
		DrawPage(TEXT("Family log: ") + NameOrWembit(World, ChosenId), SimFamilyPage::ReadLines(World, ChosenId), PlayerController.GetMarkedLine(), TEXT("Up, Down: move   G: close"));
	}
	else if (PlayerController.GetPage() == ESimPage::Genes)
	{
		DrawPage(TEXT("Genes: ") + NameOrWembit(World, ChosenId), SimGenePage::ReadLines(World, ChosenId), PlayerController.GetMarkedLine(), TEXT("Up, Down: move   X: close"));
	}
	else
	{
		DrawBrain(World, ChosenId, PlayerController.GetScans().GetDecisions());
	}
}

void ASimHud::DrawWords(const FWorld& World, int ChosenId, int MarkedLine)
{
	FWordLine Words[MostWordsShown];
	const int Count = SimViews::ReadWords(World, ChosenId, bEverything, Words, MostWordsShown);

	TArray<FString> Lines;
	for (int Index = 0; Index < Count; ++Index)
	{
		const FWordLine& Word = Words[Index];
		const bool bUnsure = !Word.bFirm && Word.Meaning != EWordMeaning::None;
		Lines.Add(FString::Printf(TEXT("%s: %s%s"), UTF8_TO_TCHAR(Word.Text.data()), bUnsure ? TEXT("perhaps ") : TEXT(""), *MeaningOf(Word)));
	}
	if (Lines.IsEmpty())
	{
		Lines.Add(TEXT("It knows no words yet."));
	}
	DrawPage(TEXT("Word log: ") + NameOrWembit(World, ChosenId), Lines, MarkedLine, TEXT("Up, Down: move   T: close"));
}

FVector2D ASimHud::DrawPlate(float Height)
{
	const FVector2D Corner((Canvas->ClipX - PageWidth) / 2.0f, (Canvas->ClipY - Height) / 2.0f);
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f), Corner.X, Corner.Y, PageWidth, Height);
	return Corner + FVector2D(Margin, Margin);
}

void ASimHud::DrawChemicals(const FWorld& World, int ChosenId, const TArray<FChemSample>& Samples)
{
	const FVector2D Start = DrawPlate(SimTypes::ChemicalCount * GraphRow + 4.0f * LineHeight + 2.0f * Margin);
	const int Steps = FMath::Max(Samples.Num(), FewestGraphSteps);
	const int Minutes = FMath::CeilToInt(Steps * FScanMemory::SecondsBetweenSamples / 60.0);
	DrawLine(FString::Printf(TEXT("Chem scanner: %s, the last %d minutes"), *NameOrWembit(World, ChosenId), Minutes), Start.X, Start.Y);

	const float Left = Start.X + GraphStart;
	const float Width = PageWidth - 2.0f * Margin - GraphStart;
	float Top = Start.Y + 2.0f * LineHeight;
	for (int Index = 0; Index < SimTypes::ChemicalCount; ++Index)
	{
		const EChemical Chemical = static_cast<EChemical>(Index);
		DrawLine(ChemicalName(Chemical), Start.X, Top + 3.0f);
		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f), Left, Top, Width, GraphHeight);

		// From now, at the right, back to the oldest sample.
		const auto PlaceOf = [&](int StepsBack, double Level)
		{
			return FVector2D(Left + Width * (1.0f - static_cast<float>(StepsBack) / Steps),
				Top + GraphHeight * (1.0 - FMath::Clamp(Level, 0.0, 1.0)));
		};
		FVector2D Newer = PlaceOf(0, SimViews::ReadChemical(World, ChosenId, bEverything, Chemical));
		for (int Back = 1; Back <= Samples.Num(); ++Back)
		{
			const FVector2D Older = PlaceOf(Back, Samples[Samples.Num() - Back].Level[Index]);
			Super::DrawLine(Older.X, Older.Y, Newer.X, Newer.Y, FLinearColor(0.2f, 0.8f, 0.85f, 1.0f), 2.0f);
			Newer = Older;
		}
		Top += GraphRow;
	}
	DrawLine(TEXT("C: close"), Start.X, Top + LineHeight);
}

void ASimHud::DrawGraphs(const FWorld& World)
{
	const TArray<FWorldGraph> Graphs = SimWorldGraphs::ReadGraphs(World);
	if (Graphs.IsEmpty())
	{
		DrawPage(TEXT("World graphs"), { TEXT("The first hour is not over yet.") }, 0, TEXT("J: close"));
		return;
	}

	const FVector2D Start = DrawPlate(Graphs.Num() * GraphRow + 4.0f * LineHeight + 2.0f * Margin);
	DrawLine(FString::Printf(TEXT("World graphs, hour by hour: the last %d"), Graphs[0].Levels.Num()), Start.X, Start.Y);

	const float Left = Start.X + GraphStart;
	const float Width = PageWidth - 2.0f * Margin - GraphStart - GraphNumbers;
	float Top = Start.Y + 2.0f * LineHeight;
	for (const FWorldGraph& Graph : Graphs)
	{
		DrawLine(Graph.Name, Start.X, Top + 3.0f);
		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f), Left, Top, Width, GraphHeight);

		const int Last = Graph.Levels.Num() - 1;
		const auto PlaceOf = [&](int Index)
		{
			const double Share = Graph.Highest > 0.0 ? Graph.Levels[Index] / Graph.Highest : 0.0;
			return FVector2D(Left + Width * Index / FMath::Max(Last, 1), Top + 2.0 + (GraphHeight - 4.0) * (1.0 - Share));
		};
		for (int Index = 1; Index <= Last; ++Index)
		{
			const FVector2D Before = PlaceOf(Index - 1);
			const FVector2D Now = PlaceOf(Index);
			Super::DrawLine(Before.X, Before.Y, Now.X, Now.Y, FLinearColor(0.2f, 0.8f, 0.85f, 1.0f), 2.0f);
		}
		DrawLine(FString::Printf(TEXT("%.0f, at most %.0f"), Graph.Levels[Last], Graph.Highest), Left + Width + 10.0f, Top + 3.0f);
		Top += GraphRow;
	}
	DrawLine(TEXT("J: close"), Start.X, Top + LineHeight);
}

void ASimHud::DrawBrain(const FWorld& World, int ChosenId, const TArray<FDecisionLine>& Decisions)
{
	const FVector2D Start = DrawPlate((FScanMemory::MostDecisions + 12) * LineHeight + 2.0f * Margin);
	float Y = Start.Y;
	const auto Write = [&](const FString& Text)
	{
		DrawLine(Text, Start.X, Y);
		Y += LineHeight;
	};

	Write(TEXT("Brain scanner: ") + NameOrWembit(World, ChosenId));
	Y += LineHeight;
	if (Decisions.IsEmpty())
	{
		Write(TEXT("Its brain is still."));
	}
	else
	{
		const FDecisionLine& Now = Decisions.Last();
		Write(TEXT("Looking at: ") + LookingAt(Now));
		Write(TEXT("Feeling: ") + (Now.StrongestDrive >= 0 ? DriveName(static_cast<EDrive>(Now.StrongestDrive)).ToLower() : FString(TEXT("nothing much"))));
		Write((Now.bRandomTry ? TEXT("Trying, to see what happens: ") : TEXT("Doing: ")) + ActionName(Now.Action));
		Y += LineHeight;

		Write(Now.WordNudge > 0.0 ? TEXT("What pulled at it most, helped by a word it heard:") : TEXT("What pulled at it most:"));
		const double Full = FMath::Max(1.0, Now.FavouriteScore);
		DrawBar(ActionName(Now.Favourite), Now.FavouriteScore / Full, Start.X, Y);
		Y += LineHeight;
		DrawBar(ActionName(Now.RunnerUp), Now.RunnerUpScore / Full, Start.X, Y);
		Y += 2.0f * LineHeight;

		Write(TEXT("Before that:"));
		for (int Index = Decisions.Num() - 2; Index >= 0; --Index)
		{
			const FDecisionLine& Made = Decisions[Index];
			Write(TEXT("   Looking at ") + LookingAt(Made) + (Made.bRandomTry ? TEXT(", tried: ") : TEXT(": ")) + ActionName(Made.Action));
		}
	}
	DrawLine(TEXT("M: close"), Start.X, Start.Y + (FScanMemory::MostDecisions + 11) * LineHeight);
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
