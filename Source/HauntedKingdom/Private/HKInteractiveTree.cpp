#include "HKInteractiveTree.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Engine/DamageEvents.h"
#include "PhysicsEngine/PhysicsConstraintComponent.h"
#include "PhysicsEngine/BodyInstance.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "TimerManager.h"
#include "HKWindFieldSubsystem.h"
#include "HKForestEcologySubsystem.h"
#include "HKHydrologySubsystem.h"

namespace HKTreePhysics
{
    constexpr float CmPerMetre = 100.0f;
    constexpr float AirDensityKgPerM3 = 1.225f;
    constexpr float NewtownToUnrealForce = 100.0f;
    constexpr float NsToUnrealImpulse = 100.0f;
}

AHKInteractiveTree::AHKInteractiveTree()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = 0.08f;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("TreeRoot"));
    SetRootComponent(SceneRoot);

    Trunk = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FallbackTrunk"));
    Trunk->SetupAttachment(SceneRoot);
    Trunk->SetMobility(EComponentMobility::Movable);
    Trunk->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Trunk->SetCollisionObjectType(ECC_WorldDynamic);
    Trunk->SetCollisionResponseToAllChannels(ECR_Block);
    Trunk->SetCanEverAffectNavigation(true);

    Canopy = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FallbackCanopy"));
    Canopy->SetupAttachment(Trunk);
    Canopy->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Canopy->SetCollisionResponseToAllChannels(ECR_Ignore);
    Canopy->SetCanEverAffectNavigation(false);

    SkeletalTree = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("ArticulatedTree"));
    SkeletalTree->SetupAttachment(SceneRoot);
    SkeletalTree->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    SkeletalTree->SetCollisionObjectType(ECC_WorldDynamic);
    SkeletalTree->SetCollisionResponseToAllChannels(ECR_Block);
    SkeletalTree->SetCanEverAffectNavigation(true);
    SkeletalTree->SetVisibility(false, true);
    SkeletalTree->SetHiddenInGame(true, true);

    RootConstraint = CreateDefaultSubobject<UPhysicsConstraintComponent>(TEXT("RootBreakawayJoint"));
    RootConstraint->SetupAttachment(SceneRoot);
    RootConstraint->SetDisableCollision(true);
}

UPrimitiveComponent* AHKInteractiveTree::GetActivePhysicsComponent() const
{
    return bHasArticulatedRig ? static_cast<UPrimitiveComponent*>(SkeletalTree.Get())
                              : static_cast<UPrimitiveComponent*>(Trunk.Get());
}

void AHKInteractiveTree::ConfigureRigidBody(UPrimitiveComponent* Body)
{
    if (!IsValid(Body)) return;

    Body->SetMobility(EComponentMobility::Movable);
    Body->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Body->SetCollisionObjectType(ECC_WorldDynamic);
    Body->SetCollisionResponseToAllChannels(ECR_Block);
    if (!bBlockPawnWhenStanding)
        Body->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);

    Body->SetSimulatePhysics(true);
    Body->SetEnableGravity(true);
    Body->SetLinearDamping(LinearDamping);
    Body->SetAngularDamping(AngularDamping);
    Body->SetCanEverAffectNavigation(bAffectNavigation);
    Body->SetNotifyRigidBodyCollision(bEnableCollisionDrivenFelling);
    Body->SetGenerateOverlapEvents(false);

    if (BarkPhysicalMaterial)
        Body->SetPhysMaterialOverride(BarkPhysicalMaterial);

    if (UPrimitiveComponent* Primitive = Cast<UPrimitiveComponent>(Body))
        Primitive->SetMassOverrideInKg(NAME_None, TrunkMassKg, true);
}

void AHKInteractiveTree::ConfigureRootConstraint(UPrimitiveComponent* Body, FName BoneName)
{
    if (!IsValid(Body) || !IsValid(RootConstraint)) return;

    // Lock translation at the root while permitting a small amount of lean.
    RootConstraint->SetConstrainedComponents(nullptr, NAME_None, Body, BoneName);
    RootConstraint->SetLinearXLimit(ELinearConstraintMotion::LCM_Locked, 0.0f);
    RootConstraint->SetLinearYLimit(ELinearConstraintMotion::LCM_Locked, 0.0f);
    RootConstraint->SetLinearZLimit(ELinearConstraintMotion::LCM_Locked, 0.0f);
    RootConstraint->SetAngularSwing1Limit(EAngularConstraintMotion::ACM_Limited, StandingLeanLimitDegrees);
    RootConstraint->SetAngularSwing2Limit(EAngularConstraintMotion::ACM_Limited, StandingLeanLimitDegrees);
    RootConstraint->SetAngularTwistLimit(EAngularConstraintMotion::ACM_Locked, 0.0f);
    RootConstraint->SetLinearBreakable(true, RootBreakForce);
    RootConstraint->SetAngularBreakable(true, RootBreakTorque);
    RootConstraint->SetProjectionEnabled(true);
    RootConstraint->SetProjectionParams(0.65f, 0.65f, 5.0f, 8.0f);
    RootConstraint->SetDisableCollision(true);
}

void AHKInteractiveTree::BeginPlay()
{
    Super::BeginPlay();

    InitialTrunkTransform = Trunk->GetRelativeTransform();
    InitialCanopyTransform = Canopy->GetRelativeTransform();
    InitialSkeletalTransform = SkeletalTree->GetRelativeTransform();

    bHasArticulatedRig = SkeletalTree->GetSkeletalMeshAsset() != nullptr;
    if (bHasArticulatedRig)
    {
        SkeletalTree->SetHiddenInGame(false, true);
        SkeletalTree->SetVisibility(true, true);
        Trunk->SetHiddenInGame(true);
        Canopy->SetHiddenInGame(true);

        ConfigureRigidBody(SkeletalTree);
        ConfigureRootConstraint(SkeletalTree, SkeletalTree->GetBoneName(0));
        SkeletalTree->OnComponentHit.AddDynamic(this, &AHKInteractiveTree::HandlePhysicsHit);
    }
    else
    {
        Trunk->SetHiddenInGame(false);
        Canopy->SetHiddenInGame(false);
        ConfigureRigidBody(Trunk);
        ConfigureRootConstraint(Trunk, NAME_None);
        Trunk->OnComponentHit.AddDynamic(this, &AHKInteractiveTree::HandlePhysicsHit);
    }

    if (!bEnablePhysicalWind)
        SetActorTickEnabled(false);
}

void AHKInteractiveTree::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bEnablePhysicalWind && !bIsFallen)
        ApplyWindForces(DeltaSeconds);
}

void AHKInteractiveTree::ApplyWindForces(float DeltaSeconds)
{
    UPrimitiveComponent* Body = GetActivePhysicsComponent();
    if (!IsValid(Body) || !Body->IsSimulatingPhysics()) return;

    float WindSpeed = BaseWindSpeedMps;
    FVector Direction = PrevailingWindDirection.GetSafeNormal();
    if (const UHKWindFieldSubsystem* Wind = GetWorld() ? GetWorld()->GetSubsystem<UHKWindFieldSubsystem>() : nullptr)
    {
        const FVector CrownPosition = GetActorLocation() + FVector::UpVector * GetComponentsBoundingBox(true).GetExtent().Z;
        const FHKWindSample Sample = Wind->SampleWindAt(CrownPosition);
        WindSpeed = (Sample.SpeedCmPerSecond / HKTreePhysics::CmPerMetre) *
            (1.0f + FMath::Clamp(Sample.Gust, 0.0f, 1.0f) * 0.85f);
        Direction = Sample.Direction.GetSafeNormal(Direction);
    }
    else
    {
        const float Time = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
        const float SlowGust = 0.5f + 0.5f * FMath::Sin(Time * 2.0f * PI * GustFrequencyHz);
        const float Turbulence = 0.5f + 0.5f * FMath::Sin(Time * 2.0f * PI * GustFrequencyHz * 2.73f + GetUniqueID() * 0.013f);
        WindSpeed = FMath::Max(0.0f, BaseWindSpeedMps + GustAmplitudeMps * SlowGust * (0.55f + 0.45f * Turbulence));
    }
    const float ForceNewtons = 0.5f * HKTreePhysics::AirDensityKgPerM3 * DragCoefficient *
        CrownProjectedAreaM2 * WindSpeed * WindSpeed * WindExposure;
    if (Direction.IsNearlyZero()) return;

    const FVector Force = Direction * ForceNewtons * HKTreePhysics::NewtownToUnrealForce;
    const FVector ForcePoint = GetActorLocation() + FVector::UpVector * 0.68f * GetComponentsBoundingBox(true).GetExtent().Z * 2.0f;

    if (bHasArticulatedRig)
    {
        // Apply smaller distributed loads to selected branch bodies. The Physics Asset's
        // joint limits, mass and damping determine the actual bending response.
        const float RootShare = WindAffectedBones.Num() > 0 ? 0.25f : 1.0f;
        SkeletalTree->AddForceAtLocation(Force * RootShare, ForcePoint, SkeletalTree->GetBoneName(0));
        for (const FName BoneName : WindAffectedBones)
        {
            if (BoneName.IsNone() || SkeletalTree->GetBoneIndex(BoneName) == INDEX_NONE) continue;
            const FVector BonePoint = SkeletalTree->GetBoneLocation(BoneName);
            const float HeightFactor = FMath::Clamp((BonePoint.Z - GetActorLocation().Z) /
                FMath::Max(100.0f, GetComponentsBoundingBox(true).GetSize().Z), 0.1f, 1.0f);
            SkeletalTree->AddForceAtLocation(Force * (0.12f * HeightFactor), BonePoint, BoneName);
        }
    }
    else
    {
        // Static-mesh fallback can sway as one rigid trunk, but cannot flex branches.
        Trunk->AddForceAtLocation(Force, ForcePoint);
    }
}

void AHKInteractiveTree::HandlePhysicsHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
    UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit)
{
    if (!bEnableCollisionDrivenFelling || bIsFallen || !OtherActor || OtherActor == this) return;
    const float ImpulseNs = NormalImpulse.Size() / HKTreePhysics::NsToUnrealImpulse;
    if (ImpulseNs >= CollisionImpulseThresholdNs)
    {
        const FVector Direction = NormalImpulse.IsNearlyZero() ? -Hit.ImpactNormal : NormalImpulse.GetSafeNormal();
        BreakRootAndFall(ImpulseNs, Hit.ImpactPoint, Direction);
    }
}

float AHKInteractiveTree::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
    AController* EventInstigator, AActor* DamageCauser)
{
    if (DamageAmount <= 0.0f || bIsFallen) return 0.0f;

    FVector Point = GetActorLocation() + FVector::UpVector * 100.0f;
    FVector Direction = GetActorForwardVector();
    if (DamageCauser)
        Direction = (GetActorLocation() - DamageCauser->GetActorLocation()).GetSafeNormal();

    if (DamageEvent.IsOfType(FPointDamageEvent::ClassID))
    {
        const FPointDamageEvent* PointEvent = static_cast<const FPointDamageEvent*>(&DamageEvent);
        Point = PointEvent->HitInfo.ImpactPoint;
        Direction = -PointEvent->ShotDirection.GetSafeNormal();
    }

    const float EstimatedImpulseNs = DamageAmount * DamageToImpulseScale;
    ApplyTreeImpact(EstimatedImpulseNs, Point, Direction);
    return 0.0f;
}

void AHKInteractiveTree::ApplyTreeImpact(float ImpactImpulseNs, FVector ImpactPoint, FVector ImpulseDirection)
{
    if (bIsFallen || ImpactImpulseNs < FallThresholdImpulseNs) return;
    BreakRootAndFall(ImpactImpulseNs, ImpactPoint, ImpulseDirection);
}

void AHKInteractiveTree::BreakRootAndFall(float ImpactImpulseNs, const FVector& Point, const FVector& Direction)
{
    if (bIsFallen) return;
    UPrimitiveComponent* Body = GetActivePhysicsComponent();
    if (!IsValid(Body)) return;

    bIsFallen = true;
    if (RootConstraint && !RootConstraint->IsBroken())
        RootConstraint->BreakConstraint();

    const FVector SafeDirection = Direction.IsNearlyZero() ? GetActorForwardVector() : Direction.GetSafeNormal();
    const float Impulse = ImpactImpulseNs * ImpactImpulseMultiplier * HKTreePhysics::NsToUnrealImpulse;
    if (bHasArticulatedRig)
    {
        SkeletalTree->AddImpulseAtLocation(SafeDirection * Impulse, Point, SkeletalTree->GetBoneName(0));
        SkeletalTree->WakeAllRigidBodies();
    }
    else
    {
        Trunk->AddImpulseAtLocation(SafeDirection * Impulse, Point);
        Trunk->WakeAllRigidBodies();
    }

    if (GetWorld())
    {
        const float Disturbance = FMath::Clamp(ImpactImpulseNs / FMath::Max(1.0f, FallThresholdImpulseNs * 2.5f), 0.15f, 1.0f);
        if (UHKForestEcologySubsystem* Ecology = GetWorld()->GetSubsystem<UHKForestEcologySubsystem>())
            Ecology->ApplyDisturbance(Point, 650.0f, Disturbance, 0.8f);
        if (UHKHydrologySubsystem* Hydrology = GetWorld()->GetSubsystem<UHKHydrologySubsystem>())
            Hydrology->ApplyCompaction(Point, 480.0f, Disturbance * 0.65f);
    }
    if (bAllowRegrowth && RegrowthDelay > 0.0f && GetWorld())
        GetWorldTimerManager().SetTimer(RegrowthTimer, this, &AHKInteractiveTree::RegrowTree, RegrowthDelay, false);
}

void AHKInteractiveTree::RegrowTree()
{
    if (bHasArticulatedRig && IsValid(SkeletalTree))
    {
        SkeletalTree->SetSimulatePhysics(false);
        SkeletalTree->AttachToComponent(SceneRoot, FAttachmentTransformRules::KeepWorldTransform);
        SkeletalTree->SetRelativeTransform(InitialSkeletalTransform);
        SkeletalTree->SetAllPhysicsLinearVelocity(FVector::ZeroVector);
        SkeletalTree->SetAllPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
        SkeletalTree->SetSimulatePhysics(true);
        ConfigureRootConstraint(SkeletalTree, SkeletalTree->GetBoneName(0));
    }
    else if (IsValid(Trunk))
    {
        Trunk->SetSimulatePhysics(false);
        Trunk->AttachToComponent(SceneRoot, FAttachmentTransformRules::KeepWorldTransform);
        Trunk->SetRelativeTransform(InitialTrunkTransform);
        Trunk->SetPhysicsLinearVelocity(FVector::ZeroVector);
        Trunk->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
        Trunk->SetSimulatePhysics(true);
        Canopy->SetRelativeTransform(InitialCanopyTransform);
        ConfigureRootConstraint(Trunk, NAME_None);
    }

    bIsFallen = false;
    GetWorldTimerManager().ClearTimer(RegrowthTimer);
}
