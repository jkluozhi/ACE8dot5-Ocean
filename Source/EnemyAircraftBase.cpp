#include "EnemyAircraftBase.h"
#include "EnemyShadow.h"
#include "FlightAirflow.h"
#include "FlightPawn.h"
#include "GunProjectile.h"
#include "MissileProjectile.h"
#include "FlightCombatTuning.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "NiagaraSystem.h"
#include "UObject/ConstructorHelpers.h"

#include "EnemyShadow22.h"

AEnemyAircraftBase::AEnemyAircraftBase()
{
    PrimaryActorTick.bCanEverTick = true;
    AutoPossessPlayer = EAutoReceiveInput::Disabled;
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("FlightRoot")));
    static ConstructorHelpers::FObjectFinder<UNiagaraSystem> Trail(TEXT("/Game/Niagara/NS_WingtipTrail.NS_WingtipTrail"));
    static ConstructorHelpers::FObjectFinder<UNiagaraSystem> Vapor(TEXT("/Game/Niagara/NS_WingVapor.NS_WingVapor"));
    auto AddFlow = [this](FName Name, UNiagaraSystem* Asset, FVector Offset)
    {
        auto* Fx = CreateDefaultSubobject<UNiagaraComponent>(Name);
        Fx->SetupAttachment(GetRootComponent());
        Fx->SetRelativeLocation(Offset);
        Fx->SetAutoActivate(false);
        Fx->SetAsset(Asset);
        return Fx;
    };
    // F15CBody is rotated -90 degrees and translated (145,0,-255) in the Blueprint.
    LeftTrail = AddFlow(TEXT("LeftTrail"), Trail.Object, FVector(-455,-646,-141));
    RightTrail = AddFlow(TEXT("RightTrail"), Trail.Object, FVector(-455,646,-141));
    LeftVapor = AddFlow(TEXT("LeftVapor"), Vapor.Object, FVector(-115,-267,-108));
    RightVapor = AddFlow(TEXT("RightVapor"), Vapor.Object, FVector(-115,267,-108));
}

void AEnemyAircraftBase::BeginPlay()
{
    Course = GetActorForwardVector().Rotation();
    FlightVelocity = Course.Vector() * CruiseSpeed;
    StraightLeft = StraightSeconds;
    Super::BeginPlay();
}

void AEnemyAircraftBase::SetFlightDirection(FVector WorldDirection)
{
    if (WorldDirection.IsNearlyZero() || WorldDirection.ContainsNaN()) return;
    DirectedCourse = WorldDirection.Rotation();
}

void AEnemyAircraftBase::ResumePatrol()
{
    DirectedCourse.Reset();
    StraightLeft = StraightSeconds;
    TurnLeftDegrees = 0.f;
}

void AEnemyAircraftBase::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (DeltaSeconds <= SMALL_NUMBER || IsActorBeingDestroyed()) return;
    // Manual course commands have priority. Revert to the original patrol if contact is lost.
    AFlightPawn* Target = bCombatEnabled && HasAuthority() && !DirectedCourse.IsSet()
        ? Cast<AFlightPawn>(UGameplayStatics::GetPlayerPawn(this, 0)) : nullptr;
    if (!IsValid(Target) || Target->IsActorBeingDestroyed() ||
        FVector::DistSquared(GetActorLocation(), Target->GetActorLocation()) > FMath::Square(DetectionRange))
        Target = nullptr;
    if (CombatTarget.Get() != Target)
    {
        CombatTarget = Target;
        LockTime = BreakAway = 0.f;
        TailEscapeTime = -1.f;
        BurstLeft = BurstSize;
    }
    const FVector OldVelocity = FlightVelocity;
    FQuat SpecialRotation = GetActorQuat();
    bool SpecialFire = false;
    if (Target && (IsA<AEnemyShadow>() || IsA<AEnemyShadow22>()))
    {
        const FVector ToEnemy = GetActorLocation() - Target->GetActorLocation();
        const FVector Sight = ToEnemy.GetSafeNormal();
        if (TailEscapeTime >= 0.f)
        {
            if (ToEnemy.SizeSquared() >= FMath::Square(30000.) || TailEscapeTime >= 5.f)
                TailEscapeTime = -1.f;
        }
        else if (ToEnemy.SizeSquared() <= FMath::Square(10000.) &&
            Sight.Dot(GetActorForwardVector()) >= FMath::Cos(FMath::DegreesToRadians(35.)) &&
            Sight.Dot(Target->GetActorForwardVector()) >= FMath::Cos(FMath::DegreesToRadians(25.)))
        {
            TailEscapeTime = 0.f;
            BreakAway = 0.f;
            // Cancel any pending flip or intercept before taking control.
            FlySpecial(0.f, nullptr, FlightVelocity, SpecialRotation, SpecialFire);
            FlightVelocity = Course.Vector() * Target->GetVelocity().Size();
        }
    }
    const bool Escaping = Target && TailEscapeTime >= 0.f;
    const bool Special = !Escaping && FlySpecial(DeltaSeconds, Target, FlightVelocity, SpecialRotation, SpecialFire);
    if (Special)
    {
        BreakAway = 0.f;
        const FVector Nose = FlightVelocity.GetSafeNormal();
        if (!Nose.IsNearlyZero()) Course = Nose.Rotation();
        const FQuat Attitude = SpecialRotation;
        Bank = Attitude.Rotator().Roll;
        Incidence = 0.f;
        SetActorLocationAndRotation(GetActorLocation() + FlightVelocity * DeltaSeconds, Attitude);
        UpdateWeapons(DeltaSeconds, SpecialFire ? Target : nullptr);
        UpdateFlightAirflow(DeltaSeconds, OldVelocity, FlightVelocity, Attitude, FlightVelocity.Size(),
            4500.f, SmoothedTurnG, TrailTurnG, VaporAngleDegrees, LeftTrail, RightTrail, LeftVapor, RightVapor);
        return;
    }
    BreakAway = FMath::Max(0.f, BreakAway - DeltaSeconds);
    TOptional<FRotator> AimCourse = DirectedCourse;
    if (Escaping)
        AimCourse = Course;
    else if (Target)
    {
        const FVector Offset = Target->GetActorLocation() - GetActorLocation();
        if (Offset.Size() < 3200.f && BreakAway <= 0.f) BreakAway = 2.2f;
        const double Lead = FMath::Min(Offset.Size() / FlightCombatTuning::GunProjectileSpeed, .8);
        FRotator Aim = BreakAway > 0.f ? FRotator(12., Course.Yaw, 0.) :
            (Offset + Target->GetVelocity() * Lead).Rotation();
        Aim.Pitch = FMath::Clamp(Aim.Pitch, -45., 45.);
        AimCourse = Aim;
    }
    DesiredSpeed = CruiseSpeed;
    bool Fire = Target && !Escaping && BreakAway <= 0.f;
    if (!Escaping && bCombatEnabled && HasAuthority() && !DirectedCourse.IsSet() && BreakAway <= 0.f)
        UpdateCombatAI(DeltaSeconds, Target, AimCourse, Fire);

    const bool bWingman = IsA<AEnemyShadow>();
    const bool Orbiting = bWingman && Target;
    const bool Boss = Target && IsA<AEnemyShadow22>();
    const bool Close = Boss && GetDistanceTo(Target) <= 20000.f;
    // Apply after tactical choices so evasion and the safety break cannot cancel braking.
    if (Close && !Escaping)
        DesiredSpeed = FMath::Clamp(float(Target->GetVelocity().Size()) * .72f, 4800.f, CruiseSpeed * .8f);
    const float Acceleration = Orbiting ? 62000.f : bWingman ? 35000.f : Close ? 42000.f : 5200.f;
    const float Rate = Orbiting ? 115.f : Boss ? FMath::Clamp(TurnDegreesPerSecond * .65f, 1.f, Close ? 18.f : 38.f)
        : FMath::Max(1.f, TurnDegreesPerSecond);
    // Default racetrack: straight leg, half turn, opposing straight leg, half turn.
    // Integrate short steps so even slow frames respect the end of each turn.
    float Remaining = DeltaSeconds;
    FVector Position = GetActorLocation();
    while (Remaining > SMALL_NUMBER)
    {
        float Dt = FMath::Min(Remaining, 1.f / 60.f);
        float YawStep = 0.f;
        float PitchStep = 0.f;
        const FVector Before = Course.Vector();
        if (AimCourse.IsSet())
        {
            const FRotator Error = (AimCourse.GetValue() - Course).GetNormalized();
            YawStep = FMath::Clamp(float(Error.Yaw), -Rate*Dt, Rate*Dt);
            PitchStep = FMath::Clamp(float(Error.Pitch), -Rate*Dt, Rate*Dt);
        }
        else
        {
            if (StraightLeft > 0.f)
            {
                Dt = FMath::Min(Dt, StraightLeft);
                StraightLeft -= Dt;
            }
            else
            {
                if (TurnLeftDegrees <= 0.f) TurnLeftDegrees = 180.f;
                Dt = FMath::Min(Dt, TurnLeftDegrees / Rate);
                const float Step = FMath::Min(Rate * Dt, TurnLeftDegrees);
                YawStep = bTurnRight ? Step : -Step;
                TurnLeftDegrees -= Step;
                if (TurnLeftDegrees < 0.0001f)
                {
                    TurnLeftDegrees = 0.f;
                    StraightLeft = FMath::Max(0.f, StraightSeconds);
                }
            }
            PitchStep = FMath::Clamp(-float(Course.Pitch), -Rate*Dt, Rate*Dt);
        }
        Course.Yaw = FRotator::NormalizeAxis(Course.Yaw + YawStep);
        Course.Pitch += PitchStep;
        float Speed = FMath::FInterpConstantTo(FlightVelocity.Size(), FMath::Max(0.f, DesiredSpeed), Dt, Acceleration);
        if (Escaping)
        {
            // Match speed for a short firing window, then build a relative speed advantage.
            TailEscapeTime += Dt;
            const float Pace = Target->GetVelocity().Size();
            const float BoostTime = FMath::Max(0.f, TailEscapeTime - .8f);
            Speed = BoostTime == 0.f ? Pace : FMath::Min(80000.f,
                FMath::Max(float(FlightVelocity.Size()), Pace + 8500.f * BoostTime));
        }
        FlightVelocity = Course.Vector() * Speed;
        Position += (Before + Course.Vector()) * (0.5f * Speed * Dt);
        const float LateralG = FMath::DegreesToRadians(YawStep) * Speed / (980.f * FMath::Max(Dt, SMALL_NUMBER));
        const float Blend = 1.f - FMath::Exp(-5.f * Dt);
        Bank = FMath::Lerp(Bank, FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan(LateralG)), -68.f, 68.f), Blend);
        // A small local pitch above the velocity vector simulates pulling through a bank.
        Incidence = FMath::Lerp(Incidence, FMath::Min(11.f, FMath::Abs(LateralG) * 5.f), Blend);
        Remaining -= Dt;
    }
    const FQuat Attitude = Course.Quaternion() * FRotator(0,0,Bank).Quaternion() * FRotator(Incidence,0,0).Quaternion();
    SetActorLocationAndRotation(Position, Attitude);
    UpdateWeapons(DeltaSeconds, Fire ? Target : nullptr);
    UpdateFlightAirflow(DeltaSeconds, OldVelocity, FlightVelocity, Attitude, FlightVelocity.Size(),
        4500.f, SmoothedTurnG, TrailTurnG, VaporAngleDegrees, LeftTrail, RightTrail, LeftVapor, RightVapor);
}

void AEnemyAircraftBase::UpdateWeapons(float Dt, AFlightPawn* Target)
{
    GunWait = FMath::Max(0.f, GunWait - Dt);
    MissileWait = FMath::Max(0.f, MissileWait - Dt);
    if (!IsValid(Target) || BreakAway > 0.f)
    {
        LockTime = 0.f;
        return;
    }
    const FVector Origin = GetActorLocation();
    const FVector Offset = Target->GetActorLocation() - Origin;
    const double Range = Offset.Size();
    const FVector Forward = GetActorForwardVector();
    const double Alignment = FVector::DotProduct(Forward, Offset.GetSafeNormal());
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ShadowSight), false, this);
    Query.AddIgnoredActor(Target);
    if (Range < 3200. || Range > FMath::Max(GunRange, MissileRange) || Alignment < .7 ||
        GetWorld()->LineTraceTestByObjectType(Origin, Target->GetActorLocation(), FCollisionObjectQueryParams(ECC_WorldStatic), Query))
    {
        LockTime = 0.f;
        return;
    }

    FActorSpawnParameters Params;
    Params.Owner = this;
    Params.Instigator = this;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    const AEnemyShadow* Shadow = Cast<AEnemyShadow>(this);
    const double MinRange = Shadow ? FlightCombatTuning::ShadowMinLaunchRange : 8000.;
    const bool bTracking = (!Shadow || Shadow->IsOnMissileRun()) &&
        MissileWait <= 0.f && Range >= MinRange && Range <= MissileRange &&
        Alignment >= FMath::Cos(FMath::DegreesToRadians(20.));
    LockTime = bTracking ? LockTime + Dt : 0.f;
    if (bTracking && LockTime >= FMath::Max(.1f, LockSeconds))
    {
        const FVector LaunchPoint = Origin + Forward * FlightCombatTuning::MissileMuzzleOffset
            + GetActorRightVector() * 320. - GetActorUpVector() * 165.;
        if (auto* Rocket = GetWorld()->SpawnActor<AMissileProjectile>(
            AMissileProjectile::StaticClass(), LaunchPoint, Forward.Rotation(), Params))
        {
            Rocket->Launch(Forward, Target);
            MissileWait = FMath::Max(.1f, MissileInterval);
            GunWait = FMath::Max(.35f, GunWait);
            UE_LOG(LogTemp, Display, TEXT("%s launched at %s"), *GetName(), *GetNameSafe(Target));
        }
        LockTime = 0.f;
    }

    if (Range > GunRange || GunWait > 0.f) return;
    const FVector Muzzle = Origin + Forward * FlightCombatTuning::GunMuzzleOffset;
    const FVector Delta = Target->GetActorLocation() - Muzzle;
    // Approximate time of flight twice to lead a moving player.
    FVector Aim = Delta;
    for (int32 I = 0; I < 2; ++I)
        Aim = Delta + Target->GetVelocity() * (Aim.Size() / FlightCombatTuning::GunProjectileSpeed);
    if (FVector::DotProduct(Aim.GetSafeNormal(), Forward) < FMath::Cos(FMath::DegreesToRadians(9.))) return;
    // Paint alternate sides of the predicted flight path, beyond the wing tips.
    const bool Escort = IsA<AEnemyShadow>();
    if (Escort)
    {
        FVector Side, Up;
        Aim.GetSafeNormal().FindBestAxisVectors(Side, Up);
        Aim += Side * (BurstLeft % 2 ? 1250. : -1250.) + Up * FMath::FRandRange(-650.f, 650.f);
    }
    const FVector Shot = Escort ? Aim.GetSafeNormal() :
        FMath::VRandCone(Aim.GetSafeNormal(), FMath::DegreesToRadians(.65f));
    if (auto* Round = GetWorld()->SpawnActor<AGunProjectile>(
        AGunProjectile::StaticClass(), Muzzle, Shot.Rotation(), Params))
    {
        Round->Launch(Shot, 0.f);
        GunWait = .115f;
        if (--BurstLeft <= 0)
        {
            GunWait = BurstPause;
            BurstLeft = BurstSize;
        }
    }
}

void AEnemyAircraftBase::UpdateCombatAI(float Dt, class AFlightPawn* Target, TOptional<FRotator>& Aim, bool& Fire) {}




