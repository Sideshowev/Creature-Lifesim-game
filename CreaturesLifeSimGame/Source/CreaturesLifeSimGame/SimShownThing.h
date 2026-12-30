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

	// Gives the place to draw it at in this frame.
	FVector Move(const FVector& To, int NewHolder, double Passed, double FallSeconds = 0.28)
	{
		constexpr double LiftSeconds = 0.35;
		constexpr double FarthestCm = 200.0; // It was put elsewhere, not taken.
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
		return Foot;
	}
};
