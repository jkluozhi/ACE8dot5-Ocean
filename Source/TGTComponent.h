#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Subsystems/WorldSubsystem.h"
#include "TGTComponent.generated.h"

// Each PIE world has its own list. Avoid scanning every actor for each HUD pass.
UCLASS()
class ACE8DOT5_API UTGTRegistry : public UWorldSubsystem
{
	GENERATED_BODY()
	friend class UTGTComponent;
	TSet<TWeakObjectPtr<AActor>> Members;
};

UCLASS(ClassGroup=(Gameplay), meta=(BlueprintSpawnableComponent, DisplayName="TGT"))
class ACE8DOT5_API UTGTComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UTGTComponent();
	static const TSet<TWeakObjectPtr<AActor>>& Targets(const UWorld* World);
	static UTGTComponent* FindLive(const AActor* Actor);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Target", meta=(ClampMin="1"))
	float MaxHealth = 100.f;

	UFUNCTION(BlueprintPure, Category="Target")
	bool IsAlive() const { return Health > 0.f && HasBegunPlay(); }
	UFUNCTION(BlueprintPure, Category="Target")
	float GetHealth() const { return Health; }
	UFUNCTION(BlueprintPure, Category="Target")
	float GetHealthPercent() const { return FMath::Clamp(Health / FMath::Max(1.f, MaxHealth), 0.f, 1.f); }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
	UPROPERTY(VisibleInstanceOnly, Category="Target")
	float Health = 0.f;
	UFUNCTION()
	void OnDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType,
		AController* InstigatorController, AActor* DamageCauser);
};
