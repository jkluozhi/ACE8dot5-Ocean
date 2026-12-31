#pragma once

#include "CoreMinimal.h"

struct FFlightReticleLayout
{
	const float Unit;
	const FVector2D Center;
	const FVector2D HalfSize;

	FFlightReticleLayout(float Width, float Height)
		: Unit(FMath::Min(Width / 1600.f, Height / 900.f)),
		  Center(Width * 0.5f, Height * 0.5f - 150.f),
		  HalfSize(64.f * Unit, 40.f * Unit) {}

};
