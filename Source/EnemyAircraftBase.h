#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "EnemyAircraftBase.generated.h"

class UNiagaraComponent;

// The Blueprint owns the airframe, hit volumes, audio and TGT.
UCLASS(Abstract, Blueprintable)
class ACE8DOT5_API AEnemyAircraftBase : public APawn
{
    GENERATED_BODY()

public:
    AEnemyAircraftBase();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual FVector GetVelocity() const override { return FlightVelocity; }

    // An AI task can set a world-space course once, or update it while tracking a waypoint.
    UFUNCTION(BlueprintCallable, Category="Aircraft|Flight")
    void SetFlightDirection(FVector WorldDirection);

    UFUNCTION(BlueprintCallable, Category="Aircraft|Flight")
    void ResumePatrol();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Aircraft|Flight", meta=(ClampMin="0", Units="cm/s"))
    float CruiseSpeed = 1800.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Aircraft|Flight", meta=(ClampMin="1"))
    float TurnDegreesPerSecond = 60.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Aircraft|Flight", meta=(ClampMin="0", Units="s"))
    float StraightSeconds = 4.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Aircraft|Flight")
    bool bTurnRight = true;

    UPROPERTY(EditAnywhere, Category="Aircraft|Airflow", meta=(ClampMin="0.1"))
    float TrailTurnG = 1.45f;

    UPROPERTY(EditAnywhere, Category="Aircraft|Airflow", meta=(ClampMin="1"))
    float VaporAngleDegrees = 7.f;

    UPROPERTY(VisibleAnywhere, Category="Aircraft|Airflow")
    TObjectPtr<UNiagaraComponent> LeftTrail;
    UPROPERTY(VisibleAnywhere, Category="Aircraft|Airflow")
    TObjectPtr<UNiagaraComponent> RightTrail;
    UPROPERTY(VisibleAnywhere, Category="Aircraft|Airflow")
    TObjectPtr<UNiagaraComponent> LeftVapor;
    UPROPERTY(VisibleAnywhere, Category="Aircraft|Airflow")
    TObjectPtr<UNiagaraComponent> RightVapor;

    // Disable for scripted flights or when a behavior tree takes control.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Aircraft|Combat")
    bool bCombatEnabled = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Aircraft|Combat", meta=(ClampMin="0", Units="cm"))
    float DetectionRange = 120000.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Aircraft|Combat", meta=(ClampMin="0", Units="cm"))
    float GunRange = 25000.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Aircraft|Combat", meta=(ClampMin="0", Units="cm"))
    float MissileRange = 46000.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Aircraft|Combat", meta=(ClampMin="0.1", Units="s"))
    float MissileInterval = 8.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Aircraft|Combat", meta=(ClampMin="0.1", Units="s"))
    float LockSeconds = 1.15f;

protected:
    bool IsMissileReady() const { return MissileWait <= 0.f; }
    virtual bool FlySpecial(float Dt, class AFlightPawn* Target, FVector& Velocity, FQuat& Attitude, bool& Fire) { return false; }
    virtual void UpdateCombatAI(float Dt, class AFlightPawn* Target, TOptional<FRotator>& Aim, bool& Fire);
    float DesiredSpeed = 0.f;
    float BurstPause = 1.45f;
    int32 BurstSize = 4;
private:
    void UpdateWeapons(float Dt, class AFlightPawn* Target);
    TWeakObjectPtr<class AFlightPawn> CombatTarget;
    float LockTime = 0.f;
    float GunWait = 0.f;
    float MissileWait = 0.f;
    int32 BurstLeft = 4;
    float BreakAway = 0.f;
    // Negative while idle. Crossing 100 m again must not restart the run.
    float TailEscapeTime = -1.f;
    FVector FlightVelocity = FVector::ZeroVector;
    FRotator Course = FRotator::ZeroRotator;
    TOptional<FRotator> DirectedCourse;
    float StraightLeft = 0.f;
    float TurnLeftDegrees = 0.f;
    float Bank = 0.f;
    float Incidence = 0.f;
    float SmoothedTurnG = 0.f;
};

