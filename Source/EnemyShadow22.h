#pragma once
#include "CoreMinimal.h"
#include "EnemyAircraftBase.h"
#include "EnemyShadow22.generated.h"

UCLASS(Blueprintable)
class ACE8DOT5_API AEnemyShadow22 : public AEnemyAircraftBase
{
    GENERATED_BODY()
public:
    AEnemyShadow22();
    virtual void UpdateCombatAI(float Dt, class AFlightPawn* Target, TOptional<FRotator>& Aim, bool& Fire) override;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tactics")
    float EvadeRange = 19000.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tactics")
    float PhaseTwoHealth = .5f;
private:
    virtual bool FlySpecial(float Dt, AFlightPawn* Target, FVector& Velocity, FQuat& Attitude, bool& Fire) override;
    enum class EAttackPhase : uint8 { Waiting, Sprint, Flip, HeadOn };
    EAttackPhase Phase = EAttackPhase::Waiting;
    float CheckIn = -1.f;
    float PhaseTime = 0.f;
    double LaneSide = 1.;
    FQuat EntryRotation = FQuat::Identity;
    TWeakObjectPtr<AFlightPawn> AttackTarget;
    float EvadeLeft = 0.f, Cooldown = 0.f;
    FRotator Escape;
};

