#include "HKForestEcologyRegion.h"
#include "HKForestEcologySubsystem.h"
#include "HKWorldSimulationSubsystem.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
AHKForestEcologyRegion::AHKForestEcologyRegion()
{
    PrimaryActorTick.bCanEverTick = false;
    RegionBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("EcologyRegionBounds"));
    SetRootComponent(RegionBounds);
    RegionBounds->SetBoxExtent(FVector(12000.0f, 12000.0f, 3000.0f));
    RegionBounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    RegionBounds->SetGenerateOverlapEvents(false);
    RegionBounds->SetHiddenInGame(true);
    RegionBounds->SetCanEverAffectNavigation(false);
}
void AHKForestEcologyRegion::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    if (RegionBounds) {
        RegionBounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        RegionBounds->SetHiddenInGame(true);
    }
}
void AHKForestEcologyRegion::BeginPlay()
{
    Super::BeginPlay();
    if (UWorld* World = GetWorld()) {
        if (UHKWorldSimulationSubsystem* WorldSimulation = World->GetSubsystem<UHKWorldSimulationSubsystem>()) {
            FHKBiomeEcologyState ExistingState;
            if (!WorldSimulation->GetBiomeState(BiomeId, ExistingState))
                WorldSimulation->RegisterBiome(BiomeId, 0.5f, 0.0f);
        }
        if (UHKForestEcologySubsystem* Ecology = World->GetSubsystem<UHKForestEcologySubsystem>())
            Ecology->RegisterRegion(this);
    }
}
void AHKForestEcologyRegion::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (UWorld* World = GetWorld()) {
        if (UHKForestEcologySubsystem* Ecology = World->GetSubsystem<UHKForestEcologySubsystem>())
            Ecology->UnregisterRegion(this);
    }
    Super::EndPlay(EndPlayReason);
}
bool AHKForestEcologyRegion::ContainsPoint(const FVector& WorldPosition) const
{
    if (!RegionBounds) return false;
    const FVector Local = RegionBounds->GetComponentTransform().InverseTransformPosition(WorldPosition).GetAbs();
    const FVector Extent = RegionBounds->GetUnscaledBoxExtent();
    return Local.X <= Extent.X && Local.Y <= Extent.Y && Local.Z <= Extent.Z;
}
