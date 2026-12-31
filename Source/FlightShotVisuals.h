#pragma once

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace FlightShotVisuals
{
	inline constexpr float FlashDuration = 0.045f;
	inline const FVector FlashScale(2.4, 0.96, 0.96);
	// Engine sphere diameter is 100 cm. These shapes never participate in gameplay.
	inline void Configure(UStaticMeshComponent* Shape, USceneComponent* Parent)
	{
		static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
		static ConstructorHelpers::FObjectFinder<UMaterial> Glow(TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial"));
		Shape->SetupAttachment(Parent);
		Shape->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Shape->SetGenerateOverlapEvents(false);
		Shape->SetCanEverAffectNavigation(false);
		Shape->SetCastShadow(false);
		Shape->SetStaticMesh(Sphere.Object);
		Shape->SetMaterial(0, Glow.Object);
	}

	inline void Tint(UStaticMeshComponent* Shape, const FLinearColor& Color)
	{
		if (UMaterialInstanceDynamic* Glow = Shape->CreateDynamicMaterialInstance(0))
		{
			Glow->SetVectorParameterValue(TEXT("Color"), Color);
		}
	}
}
