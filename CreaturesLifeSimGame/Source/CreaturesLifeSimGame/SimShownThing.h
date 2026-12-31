#pragma once

#include "CoreMinimal.h"

// Where a loose thing is drawn. One that a wembit or a Snaggle takes, or lets go, moves there in a moment.
struct FShownThing
{
	static constexpr int Nobody = -1;
	static constexpr int InMouth = -2;

	FVector Foot = FVector::ZeroVector;
	FVector From = FVector::ZeroVector;
	double Seconds = 1000.0; // Since it was taken or let go.
	int Holder = Nobody;     // The id of the wembit, or one of the two above.
	bool bShown = false;
	FQuat Rolled = FQuat::Identity; // How far a ball has turned by rolling, or a fruit was tipped, seen from the thing itself.

	// Gives the place to draw it at in this frame. One that rolls takes a moment to get where a push has sent it.
	FVector Move(const FVector& To, int NewHolder, double Passed, double FallSeconds = 0.28, bool bRolls = false)
	{
		constexpr double LiftSeconds = 0.35;
		constexpr double FarthestCm = 200.0; // It was put elsewhere, not taken.
		constexpr double RollPerSecond = 5.0;
		const FVector Old = Foot;
		const bool bLay = bShown && Holder == Nobody && NewHolder == Nobody;
		Seconds += Passed;
		if (bShown && Holder != NewHolder)
		{
			From = Foot;
			Seconds = FVector::Dist(Foot, To) < FarthestCm ? 0.0 : 1000.0;
		}
		Holder = NewHolder;
		bShown = true;
		Foot = To;
		const double Part = Seconds / (Holder == Nobody ? FallSeconds : LiftSeconds);
		if (Part < 1.0)
		{
			// Up before the body and then in over the head, or out first and then down.
			const double In = Holder == Nobody ? 1.0 - FMath::Cube(1.0 - Part) : FMath::Cube(Part);
			const double Up = Holder == Nobody ? Part * Part : 1.0 - FMath::Square(1.0 - Part);
			Foot = FMath::Lerp(From, To, In);
			Foot.Z = FMath::Lerp(From.Z, To.Z, Up);
		}
		else if (bRolls && bLay && FVector::Dist(Old, To) < FarthestCm)
		{
			Foot = FMath::VInterpTo(Old, To, Passed, RollPerSecond);
		}
		return Foot;
	}

	// It goes with the hands of a wembit, which take it up and put it down themselves.
	FVector Hold(const FVector& To, int NewHolder)
	{
		Holder = NewHolder;
		Seconds = 1000.0;
		bShown = true;
		Foot = To;
		return Foot;
	}

	// Turns a ball by the way it has gone over the floor. Turn is how the ball itself is turned.
	void Roll(const FVector& Gone, double RadiusCm, const FQuat& Turn)
	{
		const double Far = Gone.Size2D();
		if (Far > 1e-4)
		{
			const FVector Axis = Turn.UnrotateVector(FVector(-Gone.Y, Gone.X, 0.0) / Far);
			Rolled = (FQuat(Axis, Far / RadiusCm) * Rolled).GetNormalized();
		}
	}
};
