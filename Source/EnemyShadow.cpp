#include "EnemyShadow.h"
#include "FlightPawn.h"
#include "FlightCombatTuning.h"
#include "EngineUtils.h"
#include "Engine/World.h"
AEnemyShadow::AEnemyShadow()
{
    BurstSize = 2; BurstPause = 2.8f; MissileInterval = 15.f; LockSeconds = 1.7f; TurnDegreesPerSecond = 48.f;
}

void AEnemyShadow::UpdateCombatAI(float Dt, class AFlightPawn* Target, TOptional<FRotator>& Aim, bool& Fire)
{
    bMissileRun = false;
    if (!Target) return;
    int32 Slot = 0, Count = 0;
    double SlotSeconds = 7.0;
    for (TActorIterator<AEnemyShadow> It(GetWorld()); It; ++It)
    {
        if (!It->bCombatEnabled || It->GetDistanceTo(Target) > It->DetectionRange) continue;
        // Share one clock even if individual instances have different overrides.
        if (Count == 0) SlotSeconds = FMath::Max(5.0, double(It->AttackWindow));
        if (*It == this) Slot = Count;
        ++Count;
    }
    const double Now = GetWorld()->GetTimeSeconds() - Target->GetCombatStartTime();
    const double Cycle = SlotSeconds * FMath::Max(1, Count);
    const double RunTime = FMath::Fmod(Now, Cycle) - Slot * SlotSeconds;
    if (RunTime >= 0.0 && RunTime < SlotSeconds && IsMissileReady())
    {
        const FVector Delta = Target->GetActorLocation() - GetActorLocation();
        const double Range = Delta.Size();
        const double Standoff = FMath::Min(85000.0, MissileRange * 0.9);
        const FVector PlayerVelocity = Target->GetVelocity();
        // First build separation behind the player, then turn in for a sustained lock.
        if (RunTime < 0.4 * SlotSeconds)
        {
            const FVector Back = Target->GetActorForwardVector() * Standoff;
            const FVector Setup = Delta - Back + FVector(0., 0., 6000.);
            const FVector Wanted = PlayerVelocity + (Setup * 1.8).GetClampedToMaxSize(55000.);
            Aim = Wanted.Rotation();
            DesiredSpeed = FMath::Clamp(float(Wanted.Size()), 5500.f, 81000.f);
            Fire = false;
            return;
        }
        if (Range >= FlightCombatTuning::ShadowMinLaunchRange)
        {
            bMissileRun = true;
            Aim = Delta.Rotation();
            const double Closing = FMath::Clamp((Range - Standoff) * 0.6, 0., 32000.);
            const double Pace = FVector::DotProduct(PlayerVelocity, Delta.GetSafeNormal());
            DesiredSpeed = FMath::Clamp(float(Pace + Closing), 3500.f, 81000.f);
            return;
        }
    }
    // World-space orbit translates with the player without snapping when they roll.
    constexpr double Omega = 2. * UE_DOUBLE_PI / 11.;
    const double Angle = Omega * Now + 2. * UE_DOUBLE_PI * Slot / FMath::Max(1, Count);
    const double Radius = 33000. + FMath::Clamp(double(FormationSpacing), 2500., 8500.) * (Slot % 3);
    const FVector Radial(FMath::Cos(Angle), FMath::Sin(Angle), 0.);
    const FVector Tangent(-Radial.Y, Radial.X, 0.);
    const FVector Station = Target->GetActorLocation() + Radius * Radial + FVector(0., 0., 4000. + 3000. * (Slot % 3));
    const FVector Correction = (Station - GetActorLocation()) * 1.45;
    const FVector Command = Target->GetVelocity() + Radius * Omega * Tangent + Correction.GetClampedToMaxSize(52000.);
    Aim = Command.Rotation();
    Aim.GetValue().Pitch = FMath::Clamp(Aim.GetValue().Pitch, -70., 70.);
    const double Alignment = GetActorForwardVector().Dot(Command.GetSafeNormal());
    DesiredSpeed = FMath::Clamp(float(Command.Size()), 5500.f, Alignment < .35 ? 18000.f : 81000.f);
    // Outside the assigned run, only the gun may fire on crossing passes.
}
