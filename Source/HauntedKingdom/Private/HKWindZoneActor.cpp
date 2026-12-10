#include "HKWindZoneActor.h"
#include "HKWindFieldSubsystem.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"

AHKWindZoneActor::AHKWindZoneActor()
{
    PrimaryActorTick.bCanEverTick = false;
    ZoneBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("WindZoneBounds"));
    SetRootComponent(ZoneBounds);
    ZoneBounds->SetBoxExtent(FVector(3000.0, 3000.0, 1800.0));
    ZoneBounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ZoneBounds->SetGenerateOverlapEvents(false);
    ZoneBounds->SetHiddenInGame(true);
    ZoneBounds->SetCanEverAffectNavigation(false);
}

void AHKWindZoneActor::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    if (ZoneBounds)
    {
        ZoneBounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        ZoneBounds->SetHiddenInGame(true);
    }
}

void AHKWindZoneActor::BeginPlay()
{
    Super::BeginPlay();
    if (UWorld* World = GetWorld())
    {
        if (UHKWindFieldSubsystem* Wind = World->GetSubsystem<UHKWindFieldSubsystem>())
        {
            Wind->RegisterZone(this);
        }
    }
}

void AHKWindZoneActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (UWorld* World = GetWorld())
    {
        if (UHKWindFieldSubsystem* Wind = World->GetSubsystem<UHKWindFieldSubsystem>())
        {
            Wind->UnregisterZone(this);
        }
    }
    Super::EndPlay(EndPlayReason);
}

bool AHKWindZoneActor::ContainsPoint(const FVector& WorldPosition) const
{
    return ZoneBounds && ZoneBounds->GetComponentTransform()
        .InverseTransformPosition(WorldPosition).GetAbs().ComponentwiseAllLessThan(
            ZoneBounds->GetUnscaledBoxExtent());
}

float AHKWindZoneActor::GetDistanceWeight(const FVector& WorldPosition) const
{
    if (!ZoneBounds) return 0.0f;
    const FBoxSphereBounds Bounds = ZoneBounds->Bounds;
    const FVector Local = ZoneBounds->GetComponentTransform().InverseTransformPosition(WorldPosition);
    const FVector Extent = ZoneBounds->GetUnscaledBoxExtent();
    const FVector Outside(
        FMath::Max(0.0f, FMath::Abs(Local.X) - Extent.X),
        FMath::Max(0.0f, FMath::Abs(Local.Y) - Extent.Y),
        FMath::Max(0.0f, FMath::Abs(Local.Z) - Extent.Z));
    const float Distance = Outside.Size();
    if (Distance <= KINDA_SMALL_NUMBER) return 1.0f;
    if (!bBlendAtBounds || BlendDistance <= KINDA_SMALL_NUMBER || Distance >= BlendDistance)
        return 0.0f;
    const float Alpha = 1.0f - Distance / BlendDistance;
    return Alpha * Alpha * (3.0f - 2.0f * Alpha);
}

FVector AHKWindZoneActor::GetWorldWindDirection() const
{
    return GetActorTransform().TransformVectorNoScale(LocalDirection).GetSafeNormal();
}
