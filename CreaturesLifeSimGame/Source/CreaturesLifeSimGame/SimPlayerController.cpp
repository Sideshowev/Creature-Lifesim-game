#include "SimPlayerController.h"
#include "SimCaretakerPawn.h"
#include "SimDeveloperPages.h"
#include "SimFamilyPage.h"
#include "SimGenePage.h"
#include "SimSettingsPage.h"
#include "SimValleyActor.h"
#include "SimViews.h"
#include "EngineUtils.h"
#include "InputCoreTypes.h"

DEFINE_LOG_CATEGORY_STATIC(LogSimHand, Log, All);

namespace
{
	constexpr int LongestLine = 40;
	constexpr double CameraBack = 600.0;
	constexpr double CameraUp = 400.0;
	constexpr float FollowEase = 3.0f;
	constexpr double WatchedRange = 12.0;
	constexpr int MostRosterLines = 256;

	constexpr double HandPlaneHeight = 0.35; // The middle of a wembit, in metres above its floor.
	constexpr double DegreesForEachStep = 2.0;
	constexpr double StepsForEachPixel = 0.07; // The mouse sensitivity in DefaultInput.ini.

	const TCHAR* DeedName(EHandDeed Deed)
	{
		switch (Deed)
		{
		case EHandDeed::Scratched: return TEXT("Scratched");
		case EHandDeed::Slapped: return TEXT("Slapped");
		case EHandDeed::PickedUp: return TEXT("PickedUp");
		case EHandDeed::PutDown: return TEXT("PutDown");
		case EHandDeed::FoundTool: return TEXT("FoundTool");
		default: break;
		}
		return TEXT("None");
	}

	constexpr int MostWorldsShown = 9; // One for each number key.
	constexpr double FoundShowsSeconds = 6.0;

	constexpr int MostWordsCounted = 64;

	ESimPage PageOf(const FKey& Key)
	{
		if (Key == EKeys::L)
		{
			return ESimPage::Wembits;
		}
		if (Key == EKeys::R)
		{
			return ESimPage::Records;
		}
		if (Key == EKeys::K)
		{
			return ESimPage::Kit;
		}
		if (Key == EKeys::T)
		{
			return ESimPage::Words;
		}
		if (Key == EKeys::C)
		{
			return ESimPage::Chemicals;
		}
		if (Key == EKeys::M)
		{
			return ESimPage::Brain;
		}
		if (Key == EKeys::G)
		{
			return ESimPage::Family;
		}
		if (Key == EKeys::O)
		{
			return ESimPage::Settings;
		}
		if (Key == EKeys::V)
		{
			return ESimPage::Areas;
		}
		if (Key == EKeys::H)
		{
			return ESimPage::Events;
		}
		if (Key == EKeys::J)
		{
			return ESimPage::Graphs;
		}
		if (Key == EKeys::X)
		{
			return ESimPage::Genes;
		}
		return ESimPage::None;
	}
}

ASimPlayerController::ASimPlayerController()
{
	bShowMouseCursor = true;
}

void ASimPlayerController::BeginPlay()
{
	Super::BeginPlay();

	FInputModeGameAndUI Mode;
	Mode.SetHideCursorDuringCapture(false);
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Mode);
}

ASimValleyActor* ASimPlayerController::FindValley()
{
	if (!FoundValley.IsValid())
	{
		for (TActorIterator<ASimValleyActor> It(GetWorld()); It; ++It)
		{
			FoundValley = *It;
			It->AddTickPrerequisiteActor(this); // The hand moves before the world does.
			break;
		}
	}
	return FoundValley.Get();
}

FVector2D ASimPlayerController::ReadMouseMovement()
{
	double X = 0.0;
	double Y = 0.0;
	GetInputMouseDelta(X, Y);
	FVector2D Moved(X, Y);

	FVector2D Now;
	const bool bHasNow = GetMousePosition(Now.X, Now.Y);

	if (Moved.IsZero() && bHasNow && bHasLastMousePosition)
	{
		// The delta can stay at zero while the cursor shows.
		Moved = FVector2D(Now.X - LastMousePosition.X, LastMousePosition.Y - Now.Y) * StepsForEachPixel;
	}

	bHasLastMousePosition = bHasNow;
	if (bHasNow)
	{
		LastMousePosition = Now;
	}

	return Moved;
}

void ASimPlayerController::LookAround(const FVector2D& MouseMoved)
{
	ASimCaretakerPawn* Caretaker = Cast<ASimCaretakerPawn>(GetPawn());
	if (!Caretaker)
	{
		return;
	}

	Caretaker->Look(MouseMoved.X * DegreesForEachStep, MouseMoved.Y * DegreesForEachStep);
}

FPlayPointer ASimPlayerController::PointerUnderMouse(const FPlaySession& Session) const
{
	FVector Start;
	FVector Direction;

	FVec2 Place;
	if (DeprojectMousePositionToWorld(Start, Direction) && ASimValleyActor::FindFloor(Session.GetWorld(), Start, Direction, HandPlaneHeight, Place))
	{
		return Session.PickAt(Place);
	}

	return FPlayPointer();
}

void ASimPlayerController::MoveHand(FPlaySession& Session)
{
	Session.MovePointer(PointerUnderMouse(Session));

	if (WasInputKeyJustPressed(EKeys::LeftMouseButton))
	{
		Session.Press();
	}
}

void ASimPlayerController::ChooseNext(const FPlaySession& Session)
{
	TArray<FRosterLine> Lines;
	Lines.SetNum(MostRosterLines);
	const int Count = Session.ReadRoster(Lines.GetData(), Lines.Num());

	int FirstId = SimWorld::NoCreature;
	bool bPassedChosen = false;
	for (int Index = 0; Index < Count; ++Index)
	{
		const FRosterLine& Line = Lines[Index];
		if (Line.bEgg)
		{
			continue;
		}
		if (bPassedChosen)
		{
			ChosenId = Line.Id;
			return;
		}
		if (FirstId == SimWorld::NoCreature)
		{
			FirstId = Line.Id;
		}
		bPassedChosen = Line.Id == ChosenId;
	}
	ChosenId = FirstId; // Round to the first again.
}

void ASimPlayerController::KeepFollowing(const FPlaySession& Session, float DeltaTime)
{
	FPlaySpot Spot;
	if (Session.GetFollowed() == SimWorld::NoCreature || !Session.GetCreaturePose(Session.GetFollowed(), Spot) || !GetPawn())
	{
		return;
	}

	const FVector Target = ASimValleyActor::ToUnrealOnFloor(Session.GetWorld(), Spot.Area, Spot.Position, 0.35);
	const FVector Ahead = FRotator(0.0, ASimValleyActor::ToYaw(Spot.Facing), 0.0).Vector();
	const FVector Wanted = Target - Ahead * CameraBack + FVector::UpVector * CameraUp;
	// Eased, or the camera would swing about each time the wembit turns.
	const FVector Place = FMath::VInterpTo(GetPawn()->GetActorLocation(), Wanted, DeltaTime, FollowEase);
	GetPawn()->SetActorLocationAndRotation(Place, (Target - Place).Rotation());
}

void ASimPlayerController::GoTo(FPlaySession& Session, const FPlaySpot& Spot)
{
	if (!GetPawn())
	{
		return;
	}

	Session.StopFollowing();
	const FVector Target = ASimValleyActor::ToUnrealOnFloor(Session.GetWorld(), Spot.Area, Spot.Position, 0.35);
	const FVector Ahead = FRotator(0.0, GetPawn()->GetActorRotation().Yaw, 0.0).Vector();
	const FVector Place = Target - Ahead * CameraBack + FVector::UpVector * CameraUp;
	GetPawn()->SetActorLocationAndRotation(Place, (Target - Place).Rotation());
}

void ASimPlayerController::GoToOldestNotice(FPlaySession& Session)
{
	if (!GetPawn())
	{
		return;
	}

	for (int Index = 0; Index < Session.GetNoticeCount(); ++Index)
	{
		if (!Session.GetNoticeAt(Index).bSeen)
		{
			FPlaySpot Spot;
			if (Session.PickNotice(Index, Spot))
			{
				GoTo(Session, Spot);
			}
			return;
		}
	}
}

void ASimPlayerController::TellWhatIsWatched(FPlaySession& Session) const
{
	if (!GetPawn())
	{
		return;
	}

	FVector Start = GetPawn()->GetActorLocation();
	FVector Direction = GetPawn()->GetActorForwardVector();

	FVec2 Place;
	if (ASimValleyActor::FindFloor(Session.GetWorld(), Start, Direction, HandPlaneHeight, Place))
	{
		const FPlayPointer Middle = Session.PickAt(Place);
		Session.SetWatching(Middle.Area, Middle.Position, WatchedRange);
		return;
	}

	Session.SetWatching(SimWorld::NoArea, FVec2(), 0.0);
}

void ASimPlayerController::TypeKey(const FKey& Key)
{
	if (Key == EKeys::Escape)
	{
		TypedLine.Empty();
		bTyping = false;
	}
	else if (Key == EKeys::BackSpace && !TypedLine.IsEmpty())
	{
		TypedLine.LeftChopInline(1);
	}
	else if (TypedLine.Len() < LongestLine)
	{
		if (Key == EKeys::SpaceBar)
		{
			TypedLine.AppendChar(' ');
		}
		else
		{
			const FString Text = Key.GetFName().ToString();
			if (Text.Len() == 1 && FChar::IsAlpha(Text[0]))
			{
				TypedLine.AppendChar(FChar::ToLower(Text[0]));
			}
		}
	}
}

void ASimPlayerController::FinishTyping()
{
	const FString Line = TypedLine.TrimStartAndEnd();
	TypedLine.Empty();
	bTyping = false;

	ASimValleyActor* Valley = FindValley();
	if (!Valley || !Valley->GetSession())
	{
		return;
	}

	if (Line.IsEmpty())
	{
		return;
	}

	const FString NameStart = TEXT("name ");
	if (ChosenId != SimWorld::NoCreature && Line.StartsWith(NameStart))
	{
		FPlaySession& Session = *Valley->GetSession();
		FString Name = Line.RightChop(NameStart.Len()).TrimStart();
		Name[0] = FChar::ToUpper(Name[0]); // Never empty: the line has no spaces at its end.
		Session.NameCreature(ChosenId, TCHAR_TO_UTF8(*Name));
	}
	else
	{
		FPlaySession& Session = *Valley->GetSession();
		Session.Type(TCHAR_TO_UTF8(*Line));
	}
}

void ASimPlayerController::ShowWorlds(bool bShow)
{
	ASimValleyActor* Valley = FindValley();
	if (!Valley || !Valley->GetSession() || bShow == bShowingWorlds)
	{
		return;
	}

	bShowingWorlds = bShow;
	bChoosingEggs = false;
	if (!bShow)
	{
		Valley->GetSession()->SetPaused(bPausedBefore);
		return;
	}

	bPausedBefore = Valley->GetSession()->IsPaused();
	Valley->GetSession()->SetPaused(true);

	Worlds = Valley->ReadWorlds();
	if (Worlds.size() > MostWorldsShown)
	{
		// The newest ones.
		Worlds.erase(Worlds.begin(), Worlds.end() - MostWorldsShown);
	}
	for (FWorldCard& Card : Worlds)
	{
		if (Card.Id == Valley->GetWorldId())
		{
			// The file holds the last save. This world has gone on since.
			Card.HoursPlayed = Valley->GetSimWorld()->GetSeconds() / 3600.0;
			Card.Living = Valley->GetSimWorld()->GetLivingCreatureCount();
		}
	}
}

void ASimPlayerController::PickWorld(const FKey& Key)
{
	static const TArray<FKey> NumberKeys =
	{
		EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four,
		EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine
	};

	ASimValleyActor* Valley = FindValley();
	if (!Valley)
	{
		return;
	}

	bool bChanged = false;
	const int Before = Valley->GetWorldId();

	if (Key == EKeys::Zero)
	{
		bChoosingEggs = true;
		FirstEggs = FFirstEggs();
		MarkedLine = 0;
	}
	else
	{
		for (int Index = 0; Index < NumberKeys.Num() && Index < static_cast<int>(Worlds.size()); ++Index)
		{
			if (Key == NumberKeys[Index] && !Worlds[Index].bBroken)
			{
				bChanged = Valley->OpenWorld(Worlds[Index].Id);
			}
		}
	}

	if (bChanged)
	{
		if (Valley->GetWorldId() != Before)
		{
			ArriveInAnotherWorld();
		}
		ShowWorlds(false);
	}
}

void ASimPlayerController::UseEggKey(const FKey& Key)
{
	if (Key == EKeys::Up || Key == EKeys::Down)
	{
		MarkedLine = FMath::Clamp(MarkedLine + (Key == EKeys::Down ? 1 : -1), 0, FFirstEggs::EggCount - 1);
	}
	else if (Key == EKeys::Left || Key == EKeys::Right)
	{
		FirstEggs.Change(MarkedLine, Key == EKeys::Right);
	}
	else if (Key == EKeys::Escape)
	{
		bChoosingEggs = false;
	}
	else if (Key == EKeys::Enter)
	{
		ASimValleyActor* Valley = FindValley();
		if (Valley && Valley->StartNewWorld(FirstEggs))
		{
			ArriveInAnotherWorld();
			ShowWorlds(false);
		}
	}
}

void ASimPlayerController::ArriveInAnotherWorld()
{
	ChosenId = SimWorld::NoCreature;
	Scans.Clear();
	bPausedBefore = false; // Nobody is chosen, and time runs.
}

void ASimPlayerController::TurnTo(ESimPage NewPage)
{
	Page = NewPage;
	MarkedLine = 0;
}

bool ASimPlayerController::CanShow(ESimPage Asked)
{
	ASimValleyActor* Valley = FindValley();
	if (!Valley || !Valley->GetSimWorld())
	{
		return false;
	}

	switch (Asked)
	{
	case ESimPage::Words: return SimViews::CanUse(*Valley->GetSimWorld(), ETool::WordLog, bDeveloperMode);
	case ESimPage::Chemicals: return SimViews::CanUse(*Valley->GetSimWorld(), ETool::ChemScanner, bDeveloperMode);
	case ESimPage::Brain: return SimViews::CanUse(*Valley->GetSimWorld(), ETool::BrainScanner, bDeveloperMode);
	case ESimPage::Family: return SimViews::CanUse(*Valley->GetSimWorld(), ETool::FamilyLog, bDeveloperMode);
	case ESimPage::Areas: return bDeveloperMode;
	case ESimPage::Events: return bDeveloperMode;
	case ESimPage::Graphs: return bDeveloperMode;
	case ESimPage::Genes: return bDeveloperMode;
	default: break;
	}
	return true;
}

bool ASimPlayerController::UsePageKey(const FKey& Key)
{
	if (Key == EKeys::Up)
	{
		--MarkedLine;
	}
	else if (Key == EKeys::Down)
	{
		++MarkedLine;
	}
	else if (Key == EKeys::Escape)
	{
		TurnTo(ESimPage::None);
	}
	else if (Key == EKeys::Enter && Page == ESimPage::Wembits)
	{
		GoToMarked();
	}
	else if ((Key == EKeys::Left || Key == EKeys::Right) && Page == ESimPage::Settings)
	{
		ASimValleyActor* Valley = FindValley();
		if (MarkedLine == SimSettingsPage::LimitLine && Valley && Valley->GetSimWorld())
		{
			SimSettingsPage::ChangeLimit(*Valley->GetSimWorld(), Key == EKeys::Right);
		}
		else if (MarkedLine == SimSettingsPage::SnaggleLine && Valley && Valley->GetSimWorld())
		{
			SimSettingsPage::ChangeSnaggles(*Valley->GetSimWorld(), Key == EKeys::Right);
		}
		else if (MarkedLine == SimSettingsPage::DeveloperLine)
		{
			if (bDeveloperMode && Key == EKeys::Left)
			{
				Scans.Clear(); // What was read without a tool goes with the mode.
			}
			bDeveloperMode = Key == EKeys::Right;
		}
	}
	else
	{
		return false;
	}
	KeepMarkInside();
	return true;
}

void ASimPlayerController::KeepMarkInside()
{
	ASimValleyActor* Valley = FindValley();
	if (Page == ESimPage::None || !Valley || !Valley->GetSession())
	{
		return;
	}

	int Count = 0;
	if (Page == ESimPage::Wembits)
	{
		FRosterLine Lines[MostRosterLines];
		Count = Valley->GetSession()->ReadRoster(Lines, MostRosterLines);
	}
	else if (Page == ESimPage::Records)
	{
		Count = Valley->GetSimWorld()->GetRecordCount();
	}
	else if (Page == ESimPage::Kit)
	{
		Count = Valley->GetSimWorld()->CountTools();
	}
	else if (Page == ESimPage::Words)
	{
		FWordLine Lines[MostWordsCounted];
		Count = SimViews::ReadWords(*Valley->GetSimWorld(), ChosenId, bDeveloperMode, Lines, MostWordsCounted);
	}
	else if (Page == ESimPage::Family)
	{
		Count = SimFamilyPage::ReadLines(*Valley->GetSimWorld(), ChosenId).Num();
	}
	else if (Page == ESimPage::Settings)
	{
		Count = SimSettingsPage::ReadLines(*Valley->GetSimWorld(), bDeveloperMode).Num();
	}
	else if (Page == ESimPage::Areas)
	{
		Count = SimDeveloperPages::ReadAreas(*Valley->GetSimWorld()).Num();
	}
	else if (Page == ESimPage::Events)
	{
		Count = SimDeveloperPages::ReadEvents(*Valley->GetSimWorld()).Num();
	}
	else if (Page == ESimPage::Genes)
	{
		Count = SimGenePage::ReadLines(*Valley->GetSimWorld(), ChosenId).Num();
	}
	MarkedLine = FMath::Clamp(MarkedLine, 0, FMath::Max(Count - 1, 0));
}

void ASimPlayerController::GoToMarked()
{
	ASimValleyActor* Valley = FindValley();
	if (!Valley || !Valley->GetSession())
	{
		return;
	}

	FRosterLine Lines[MostRosterLines];
	const int Count = Valley->GetSession()->ReadRoster(Lines, MostRosterLines);
	if (MarkedLine < Count)
	{
		const FRosterLine& Marked = Lines[MarkedLine];
		if (!Marked.bEgg)
		{
			ChosenId = Marked.Id;
		}
		GoTo(*Valley->GetSession(), Marked.Where);
		TurnTo(ESimPage::None);
	}
}

FVector ASimPlayerController::ReadFlyKeys() const
{
	if (bTyping)
	{
		return FVector::ZeroVector;
	}

	FVector Push = FVector::ZeroVector;
	if (IsInputKeyDown(EKeys::W))
	{
		Push.X += 1.0f;
	}
	if (IsInputKeyDown(EKeys::S))
	{
		Push.X -= 1.0f;
	}
	if (IsInputKeyDown(EKeys::D))
	{
		Push.Y += 1.0f;
	}
	if (IsInputKeyDown(EKeys::A))
	{
		Push.Y -= 1.0f;
	}
	if (IsInputKeyDown(EKeys::E))
	{
		Push.Z += 1.0f;
	}
	if (IsInputKeyDown(EKeys::Q))
	{
		Push.Z -= 1.0f;
	}

	return Push;
}

bool ASimPlayerController::InputKey(const FInputKeyEventArgs& Params)
{
	const bool bDown = Params.Event == IE_Pressed || Params.Event == IE_Repeat;

	if (!bDown || Params.Key.IsMouseButton() || Params.Key.IsGamepadKey())
	{
		return Super::InputKey(Params);
	}

	if (!bTyping)
	{
		if (Params.Key == EKeys::F5)
		{
			// Unreal has its own use for F5 in a development build, so the parent never sees it.
			if (Params.Event == IE_Pressed)
			{
				TurnTo(ESimPage::None);
				ShowWorlds(!bShowingWorlds);
			}
			return true;
		}
		if (bShowingWorlds)
		{
			if (Params.Event == IE_Pressed)
			{
				if (bChoosingEggs)
				{
					UseEggKey(Params.Key);
				}
				else
				{
					PickWorld(Params.Key);
				}
			}
			return true;
		}

		const ESimPage Asked = PageOf(Params.Key);
		if (Asked != ESimPage::None)
		{
			if (Params.Event == IE_Pressed && CanShow(Asked))
			{
				TurnTo(Page == Asked ? ESimPage::None : Asked);
			}
			return true;
		}
		if (Page != ESimPage::None && UsePageKey(Params.Key))
		{
			return true;
		}

		if (Params.Key == EKeys::Enter && Params.Event == IE_Pressed)
		{
			bTyping = true;
			return true;
		}
		else
		{
			return Super::InputKey(Params);
		}
	}

	if (Params.Key == EKeys::Enter && Params.Event == IE_Pressed)
	{
		FinishTyping();
	}
	else if (Params.Key != EKeys::Enter)
	{
		TypeKey(Params.Key);
	}

	return true;
}

void ASimPlayerController::NoteFoundTool(const FWorld& World, bool bFound)
{
	uint32 Kit = 0;
	for (int Index = 1; Index < SimWorld::ToolCount; ++Index)
	{
		const ETool Tool = static_cast<ETool>(Index);
		if (World.HasTool(Tool))
		{
			Kit |= 1u << Index;
			if (bFound && (KitBefore & (1u << Index)) == 0)
			{
				FoundTool = Tool;
				FoundAtSeconds = GetWorld()->GetTimeSeconds();
			}
		}
	}
	KitBefore = Kit;
}

ETool ASimPlayerController::GetToolJustFound() const
{
	const bool bRecent = FoundTool != ETool::None && (GetWorld()->GetTimeSeconds() - FoundAtSeconds) < FoundShowsSeconds;
	return bRecent ? FoundTool : ETool::None;
}

void ASimPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	const FVector2D MouseMoved = ReadMouseMovement();

	ASimValleyActor* Valley = FindValley();
	if (!Valley || !Valley->GetSession())
	{
		return;
	}

	FPlaySession& Session = *Valley->GetSession();
	KeepMarkInside();

	const FVector Push = ReadFlyKeys();
	if (!Push.IsZero())
	{
		Session.StopFollowing();
		ASimCaretakerPawn* Caretaker = Cast<ASimCaretakerPawn>(GetPawn());
		if (Caretaker)
		{
			Caretaker->Fly(Push, DeltaTime);
		}
	}

	const bool bFollowing = Session.GetFollowed() != SimWorld::NoCreature;
	const bool bLooking = IsInputKeyDown(EKeys::RightMouseButton);

	if (bFollowing)
	{
		KeepFollowing(Session, DeltaTime);
	}
	else if (bLooking)
	{
		LookAround(MouseMoved);
	}

	TellWhatIsWatched(Session);

	if (!bLooking)
	{
		MoveHand(Session);
	}

	if (WasInputKeyJustReleased(EKeys::LeftMouseButton))
	{
		// Also while looking round, or the hand would keep hold of what it carries.
		Session.Release();
	}

	if (WasInputKeyJustPressed(EKeys::MiddleMouseButton))
	{
		ChosenId = PointerUnderMouse(Session).CreatureId;
	}

	if (WasInputKeyJustPressed(EKeys::Tab))
	{
		ChooseNext(Session);
	}

	if (WasInputKeyJustPressed(EKeys::N))
	{
		GoToOldestNotice(Session);
	}

	if (WasInputKeyJustPressed(EKeys::F))
	{
		if (Session.GetFollowed() != SimWorld::NoCreature)
		{
			Session.StopFollowing();
		}
		else if (ChosenId != SimWorld::NoCreature)
		{
			Session.Follow(ChosenId);
		}
	}

	if (WasInputKeyJustPressed(EKeys::P))
	{
		Session.SetPaused(!Session.IsPaused());
	}

	if (WasInputKeyJustPressed(EKeys::B) && !Session.IsPaused())
	{
		Valley->GetSimWorld()->SoundBeacon(); // Does nothing until the beacon is found.
	}

	const EHandDeed Deed = Session.TakeDeed();
	if (Deed != EHandDeed::None)
	{
		UE_LOG(LogSimHand, Display, TEXT("%s"), DeedName(Deed));
	}
	NoteFoundTool(*Valley->GetSimWorld(), Deed == EHandDeed::FoundTool);
	Scans.Update(*Valley->GetSimWorld(), ChosenId, bDeveloperMode);
}
