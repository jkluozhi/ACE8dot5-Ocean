#pragma once

#include "CoreMinimal.h"
#include "NiagaraComponent.h"

// Both aircraft use the same speed gates, smoothing and hysteresis.
inline void UpdateFlightAirflow(float DeltaSeconds, const FVector& OldVelocity,
    const FVector& FlightVelocity, const FQuat& Orientation, float CurrentSpeed, float MaximumSpeed,
    float& SmoothedTurnG, float TrailTurnG, float VaporAngleDegrees,
    UNiagaraComponent* LeftTrail, UNiagaraComponent* RightTrail,
    UNiagaraComponent* LeftVapor, UNiagaraComponent* RightVapor)
{
	// Remove acceleration along the flight path so straight acceleration leaves no trail.
	const FVector DeltaV = FlightVelocity - OldVelocity;
	const double TurnG = FVector::VectorPlaneProject(DeltaV, OldVelocity.GetSafeNormal()).Size()
		/ (980.0 * FMath::Max(DeltaSeconds, 0.0001f));
	SmoothedTurnG = FMath::Lerp(SmoothedTurnG, float(FMath::Min(TurnG, 8.0)),
		1.f - FMath::Exp(-12.f * DeltaSeconds));
	const FVector Local = Orientation.UnrotateVector(FlightVelocity);
	const float Alpha = FMath::RadiansToDegrees(FMath::Atan2(-Local.Z, FMath::Max(Local.X, 1.0)));
	const float Ratio = CurrentSpeed / FMath::Max(1.f, MaximumSpeed);
	auto Gate = [](UNiagaraComponent* FX, float Value, float Start, float Stop)
	{
		if (!FX || !FX->GetAsset()) return;
		if (Value >= Start && !FX->IsActive()) FX->Activate(true);
		else if (Value < Stop && FX->IsActive()) FX->Deactivate();
	};
	const float Load = Ratio > 0.22f ? SmoothedTurnG : 0.f;
	const float Vapor = Local.X > MaximumSpeed * 0.25f ? Alpha : 0.f;
	Gate(LeftTrail, Load, TrailTurnG, TrailTurnG * 0.72f);
	Gate(RightTrail, Load, TrailTurnG, TrailTurnG * 0.72f);
	Gate(LeftVapor, Vapor, VaporAngleDegrees, VaporAngleDegrees * 0.65f);
	Gate(RightVapor, Vapor, VaporAngleDegrees, VaporAngleDegrees * 0.65f);
}
