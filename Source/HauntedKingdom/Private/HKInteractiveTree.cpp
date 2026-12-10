#include "HKInteractiveTree.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Engine/DamageEvents.h"
#include "TimerManager.h"

AHKInteractiveTree::AHKInteractiveTree()
{
    PrimaryActorTick.bCanEverTick = false;
    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("TreeRoot"));
    SetRootComponent(SceneRoot);
    Trunk = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TreeTrunk"));
    Trunk->SetupAttachment(SceneRoot);
    Trunk->SetMobility(EComponentMobility::Movable);
    Trunk->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Trunk->SetCollisionObjectType(ECC_WorldDynamic);
    Trunk->SetCollisionResponseToAllChannels(ECR_Block);
    Trunk->SetSimulatePhysics(false);
    Trunk->SetCanEverAffectNavigation(true);
    Canopy = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TreeCanopy"));
    Canopy->SetupAttachment(Trunk);
    Canopy->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Canopy->SetCollisionResponseToAllChannels(ECR_Ignore);
    Canopy->SetCanEverAffectNavigation(false);
}

void AHKInteractiveTree::BeginPlay()
{
    Super::BeginPlay();
    InitialTrunkTransform = Trunk->GetRelativeTransform();
    InitialCanopyTransform = Canopy->GetRelativeTransform();
    Trunk->SetCanEverAffectNavigation(bAffectNavigation);
    if (!bBlockPawnWhenStanding)
        Trunk->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
}

float AHKInteractiveTree::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
    AController* EventInstigator, AActor* DamageCauser)
{
    if (DamageAmount >= FallThreshold && bCanBeKnockedDown && !bIsFallen)
    {
        FVector Point = Trunk->GetComponentLocation();
        FVector Direction = DamageCauser ? (Trunk->GetComponentLocation() - DamageCauser->GetActorLocation()).GetSafeNormal() : GetActorForwardVector();
        if (DamageEvent.IsOfType(FPointDamageEvent::ClassID))
        {
            const FPointDamageEvent* PointEvent = static_cast<const FPointDamageEvent*>(&DamageEvent);
            Point = PointEvent->HitInfo.ImpactPoint;
            Direction = PointEvent->ShotDirection.GetSafeNormal();
        }
        FallTree(DamageAmount, Point, Direction);
    }
    return 0.0f;
}

void AHKInteractiveTree::ApplyTreeImpact(float ImpactStrength, FVector ImpactPoint, FVector ImpulseDirection)
{
    if (!bCanBeKnockedDown || bIsFallen || ImpactStrength < FallThreshold) return;
    FallTree(ImpactStrength, ImpactPoint, ImpulseDirection);
}

void AHKInteractiveTree::FallTree(float Strength, const FVector& Point, const FVector& Direction)
{
    if (bIsFallen || !IsValid(Trunk)) return;
    bIsFallen = true;
    Trunk->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Trunk->SetSimulatePhysics(true);
    Trunk->WakeAllRigidBodies();
    const float Magnitude = FMath::Max(MinimumImpulse, Strength * ImpulseScale);
    const FVector SafeDirection = Direction.IsNearlyZero() ? GetActorForwardVector() : Direction.GetSafeNormal();
    Trunk->AddImpulseAtLocation(SafeDirection * Magnitude, Point);
    if (bAllowRegrowth && RegrowthDelay > 0.0f && GetWorld())
        GetWorldTimerManager().SetTimer(RegrowthTimer, this, &AHKInteractiveTree::RegrowTree, RegrowthDelay, false);
}

void AHKInteractiveTree::RegrowTree()
{
    if (!IsValid(Trunk)) return;
    GetWorldTimerManager().ClearTimer(RegrowthTimer);
    Trunk->SetSimulatePhysics(false);
    Trunk->AttachToComponent(SceneRoot, FAttachmentTransformRules::KeepWorldTransform);
    Trunk->SetPhysicsLinearVelocity(FVector::ZeroVector);
    Trunk->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
    Trunk->SetRelativeTransform(InitialTrunkTransform);
    Canopy->SetRelativeTransform(InitialCanopyTransform);
    Trunk->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    bIsFallen = false;
}
