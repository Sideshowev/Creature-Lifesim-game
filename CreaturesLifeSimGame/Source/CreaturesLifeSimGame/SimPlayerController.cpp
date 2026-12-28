#include "SimPlayerController.h"
#include "SimCaretakerPawn.h"
#include "SimValleyActor.h"
#include "EngineUtils.h"
#include "InputCoreTypes.h"

DEFINE_LOG_CATEGORY_STATIC(LogSimHand, Log, All);

namespace
{
	constexpr double HandPlaneHeight = 35.0; // The middle of a wembit, in Unreal units.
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

void ASimPlayerController::FlyCamera(float DeltaTime)
{
	ASimCaretakerPawn* Caretaker = Cast<ASimCaretakerPawn>(GetPawn());
	if (!Caretaker)
	{
		return;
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

	Caretaker->Fly(Push, DeltaTime);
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

void ASimPlayerController::MoveHand(ASimValleyActor& Valley)
{
	FPlaySession& Session = *Valley.GetSession();

	FPlayPointer Pointer;
	FVector Start;
	FVector Direction;

	if (DeprojectMousePositionToWorld(Start, Direction) && !FMath::IsNearlyZero(Direction.Z))
	{
		const double Along = (HandPlaneHeight - Start.Z) / Direction.Z;
		if (Along > 0.0)
		{
			Pointer = Session.PickAt(ASimValleyActor::ToSim(Start + Direction * Along));
		}
	}

	Session.MovePointer(Pointer);

	if (WasInputKeyJustPressed(EKeys::LeftMouseButton))
	{
		Session.Press();
	}
}

void ASimPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	const FVector2D MouseMoved = ReadMouseMovement();
	FlyCamera(DeltaTime);

	const bool bLooking = IsInputKeyDown(EKeys::RightMouseButton);
	if (bLooking)
	{
		LookAround(MouseMoved);
	}

	ASimValleyActor* Valley = FindValley();
	if (!Valley || !Valley->GetSession())
	{
		return;
	}

	FPlaySession& Session = *Valley->GetSession();

	if (!bLooking)
	{
		MoveHand(*Valley);
	}

	if (WasInputKeyJustReleased(EKeys::LeftMouseButton))
	{
		Session.Release(); // Also while looking round, or the hand would keep hold of what it carries.
	}

	if (WasInputKeyJustPressed(EKeys::P))
	{
		Session.SetPaused(!Session.IsPaused());
	}

	const EHandDeed Deed = Session.TakeDeed();
	if (Deed != EHandDeed::None)
	{
		UE_LOG(LogSimHand, Display, TEXT("%s"), DeedName(Deed));
	}
}
