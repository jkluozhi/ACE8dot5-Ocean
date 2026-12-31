#pragma once
#include "CoreMinimal.h"
#include "EnemyAircraftBase.h"
#include "EnemyShadow.generated.h"

UCLASS(Blueprintable)
class ACE8DOT5_API AEnemyShadow : public AEnemyAircraftBase
{
    GENERATED_BODY()
public:
    AEnemyShadow();
    virtual void UpdateCombatAI(float Dt, class AFlightPawn* Target, TOptional<FRotator>& Aim, bool& Fire) override;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tactics")
    float FormationSpacing = 6500.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tactics")
    float AttackWindow = 10.f;
    bool IsOnMissileRun() const { return bMissileRun; }

private:
    bool bMissileRun = false;
};
