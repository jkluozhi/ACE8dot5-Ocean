#include "EnemyShadow22.h"
#include "FlightPawn.h"
#include "FlightCombatTuning.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "MissileProjectile.h"
#include "TGTComponent.h"

AEnemyShadow22::AEnemyShadow22()
{
    Escape = FRotator::ZeroRotator;
}

void AEnemyShadow22::UpdateCombatAI(float Dt, class AFlightPawn* Target, TOptional<FRotator>& Aim, bool& Fire)
{
    Cooldown = FMath::Max(0.f, Cooldown - Dt);
    EvadeLeft = FMath::Max(0.f, EvadeLeft - Dt);
    const auto* Status = UTGTComponent::FindLive(this);
    const bool Enraged = Status && Status->GetHealthPercent() <= PhaseTwoHealth;
    if (Target && Enraged)
    {
        DesiredSpeed = CruiseSpeed * 1.35f;
        BurstPause = .95f;
    }
    else BurstPause = 1.45f;
    if (Target)
    {
        const FVector Delta = GetActorLocation() - Target->GetActorLocation();
        const FVector Axis = Target->GetActorForwardVector();
        const double Ahead = Delta.Dot(Axis);
        const float Pursuit = Target->GetVelocity().Size() + (Delta.Size() - 32000.) * .13;
        DesiredSpeed = FMath::Max(DesiredSpeed, FMath::Min(Pursuit, 58000.f));
        if (Delta.Size() <= 20000. || (Ahead > 0. && Delta.Size() < 35000. && GetActorForwardVector().Dot(Axis) > .25))
        {
            // Keep an outbound line when overtaken, rather than instantly turning back.
            const FVector Side = Axis.Rotation().Quaternion().GetRightVector();
            Aim = (Axis + Side * (Delta.Dot(Side) < 0. ? -.45 : .45)).Rotation();
        }
        else if (Ahead < 0. && Delta.Size() < 48000.)
        {
            // Peel off the six o'clock line before the next crossing pass.
            const FVector Side = Axis.Rotation().Quaternion().GetRightVector();
            const FVector Flank = Side * (Delta.Dot(Side) < 0. ? -29000. : 29000.);
            Aim = (Flank - Delta + Axis * 8000.).Rotation();
        }
    }
    if (Cooldown <= 0.f)
    {
        for (TActorIterator<AMissileProjectile> It(GetWorld()); It; ++It)
        {
            if (!It->Tracks(this) || GetDistanceTo(*It) > EvadeRange) continue;
            const FVector Incoming = It->GetActorLocation() - GetActorLocation();
            const double Sign = FVector::DotProduct(Incoming, GetActorRightVector()) > 0 ? -1. : 1.;
            Escape = FRotator(18., GetActorRotation().Yaw + Sign * 85., 0.);
            EvadeLeft = 1.55f;
            Cooldown = Enraged ? 4.f : 6.f;
            break;
        }
    }
    if (EvadeLeft > 0.f)
    {
        Fire = false;
        Aim = Escape;
        DesiredSpeed = CruiseSpeed * 1.5f;
    }
}

bool AEnemyShadow22::FlySpecial(float Dt, AFlightPawn* Target, FVector& Velocity, FQuat& Attitude, bool& Fire)
{
    if (Target != AttackTarget.Get() || !Target)
    {
        AttackTarget = Target;
        Phase = EAttackPhase::Waiting;
        CheckIn = FMath::FRandRange(5.f, 10.f);
        if (!Target) return false;
    }
    const FVector Axis = Target->GetActorForwardVector();
    const FVector Relative = GetActorLocation() - Target->GetActorLocation();
    if (Relative.SizeSquared() <= FMath::Square(20000.))
    {
        Phase = EAttackPhase::Waiting;
        CheckIn = FMath::Max(CheckIn - Dt, .5f);
        return false;
    }
    const double Ahead = Relative.Dot(Axis);
    const FVector Right = Axis.Rotation().Quaternion().GetRightVector();
    if (Phase == EAttackPhase::Waiting)
    {
        CheckIn -= Dt;
        if (CheckIn > 0.f) return false;
        CheckIn = FMath::FRandRange(5.f, 10.f);
        if (Ahead >= 0. || EvadeLeft > 0.f) return false;
        Phase = EAttackPhase::Sprint;
        PhaseTime = 0.f;
        LaneSide = Relative.Dot(Right) < 0. ? -1. : 1.;
    }

    PhaseTime += Dt;
    Cooldown = FMath::Max(0.f, Cooldown - Dt);
    Fire = false;
    // Abort a missed intercept if the player turns away. Never chase a stale waypoint.
    if ((Phase == EAttackPhase::Sprint && PhaseTime > 7.f) ||
        (Phase == EAttackPhase::HeadOn && (PhaseTime > 9.f || Ahead <= 0. || Relative.Size() < 3400.)))
    {
        Phase = EAttackPhase::Waiting;
        return false;
    }

    if (Phase == EAttackPhase::Sprint)
    {
        const FVector Lateral = Relative - Axis * Ahead;
        if (Ahead < 49500. || Lateral.Size() > 6000. || GetActorForwardVector().Dot(Axis) < .94)
        {
            // Stay outside the braking zone until clear of the player's nose.
            const double Lane = LaneSide * 27000. * FMath::Clamp((45000. - Ahead) / 25000., 0., 1.);
            const double Along = FMath::Clamp((50000. - Ahead) * 3., 5500., 42000.);
            const FVector Wanted = Target->GetVelocity() + Axis * Along + (Right * Lane - Lateral) * 3.;
            Velocity += (Wanted.GetClampedToMaxSize(65000.) - Velocity).GetClampedToMaxSize(105000. * Dt);
            if (!Velocity.IsNearlyZero())
            {
                const FQuat Transport = FQuat::FindBetweenNormals(GetActorForwardVector(), Velocity.GetSafeNormal()) * Attitude;
                Attitude = FQuat::Slerp(Transport, Velocity.Rotation().Quaternion(), 1. - FMath::Exp(-5. * Dt));
            }
            return true;
        }
        EntryRotation = Attitude;
        Phase = EAttackPhase::Flip;
        PhaseTime = Dt;
    }

    if (Phase == EAttackPhase::Flip)
    {
        // Local pitch keeps the nose moving through vertical, ending inverted.
        const double T = FMath::Min(1., PhaseTime / 1.25);
        Attitude = EntryRotation * FRotator(180. * T, 0., 0.).Quaternion();
        Velocity = Attitude.GetForwardVector() * 7200.;
        if (T >= 1.)
        {
            Phase = EAttackPhase::HeadOn;
            PhaseTime = 0.f;
        }
        return true;
    }

    // Roll upright while tracking the lead point. Weapons still enforce line of sight and lock time.
    const double Lead = FMath::Min(Relative.Size() / FlightCombatTuning::GunProjectileSpeed, .8);
    const FVector Aim = (Target->GetVelocity() * Lead - Relative).GetSafeNormal();
    const FQuat Steer = FQuat::FindBetweenNormals(GetActorForwardVector(), Aim);
    const double Step = FMath::Min(1., .85 * Dt / FMath::Max(1.e-6, Steer.GetAngle()));
    Attitude = FQuat::Slerp(FQuat::Identity, Steer, Step) * Attitude;
    const FQuat Level = Attitude.GetForwardVector().Rotation().Quaternion();
    Attitude = FQuat::Slerp(Attitude, Level, 1. - FMath::Exp(-3. * Dt));
    Velocity = Attitude.GetForwardVector() * 7200.;
    Fire = true;
    return true;
}

