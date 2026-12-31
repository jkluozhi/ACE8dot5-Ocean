#include "TGTComponent.h"
#include "FlightGameMode.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/DamageType.h"

UTGTComponent::UTGTComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

const TSet<TWeakObjectPtr<AActor>>& UTGTComponent::Targets(const UWorld* World)
{
	static const TSet<TWeakObjectPtr<AActor>> Empty;
	const UTGTRegistry* Registry = World ? World->GetSubsystem<UTGTRegistry>() : nullptr;
	return Registry ? Registry->Members : Empty;
}

UTGTComponent* UTGTComponent::FindLive(const AActor* Actor)
{
	if (!IsValid(Actor) || Actor->IsActorBeingDestroyed()) return nullptr;
	UTGTComponent* Component = Actor->FindComponentByClass<UTGTComponent>();
	return IsValid(Component) && Component->IsAlive() ? Component : nullptr;
}

void UTGTComponent::BeginPlay()
{
	Super::BeginPlay();
	AActor* Owner = GetOwner();
	if (!Owner || Owner->FindComponentByClass<UTGTComponent>() != this) return;
	Health = FMath::Max(1.f, MaxHealth);
	Owner->OnTakeAnyDamage.AddUniqueDynamic(this, &UTGTComponent::OnDamage);
	if (UTGTRegistry* Registry = GetWorld()->GetSubsystem<UTGTRegistry>())
	{
		Registry->Members.Add(Owner);
	}
}

void UTGTComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (AActor* Owner = GetOwner())
	{
		Owner->OnTakeAnyDamage.RemoveDynamic(this, &UTGTComponent::OnDamage);
		if (Owner->FindComponentByClass<UTGTComponent>() == this)
		{
			if (UTGTRegistry* Registry = GetWorld()->GetSubsystem<UTGTRegistry>())
			{
				Registry->Members.Remove(Owner);
			}
		}
	}
	Super::EndPlay(Reason);
}

void UTGTComponent::OnDamage(AActor* DamagedActor, float Damage, const UDamageType*,
	AController*, AActor*)
{
	if (!IsAlive() || Damage <= 0.f) return;
	Health = FMath::Max(0.f, Health - Damage);
	if (Health <= 0.f)
	{
		if (AFlightGameMode* Mode = GetWorld()->GetAuthGameMode<AFlightGameMode>())
		{
			Mode->RecordShootdown(DamagedActor);
		}
		DamagedActor->Destroy();
	}
}
