#include "HKWildlifeHabitatRegion.h"
#include "HKWildlifeHabitatSubsystem.h"
#include "HKWorldSimulationSubsystem.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
AHKWildlifeHabitatRegion::AHKWildlifeHabitatRegion()
{
    PrimaryActorTick.bCanEverTick=false;
    HabitatBounds=CreateDefaultSubobject<UBoxComponent>(TEXT("HabitatBounds"));
    SetRootComponent(HabitatBounds);
    HabitatBounds->SetBoxExtent(BoundsExtent);
    HabitatBounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    HabitatBounds->SetHiddenInGame(true);
}
void AHKWildlifeHabitatRegion::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
#if WITH_EDITOR
    if (!PersistentRegionId.IsValid()) PersistentRegionId = FGuid::NewGuid();
#endif
    if(HabitatBounds)HabitatBounds->SetBoxExtent(BoundsExtent);
}
void AHKWildlifeHabitatRegion::BeginPlay()
{
    Super::BeginPlay();
    if(HabitatBounds)HabitatBounds->SetBoxExtent(BoundsExtent);
    if(UWorld* World=GetWorld())
    {
        if(UHKWorldSimulationSubsystem* Simulation=World->GetSubsystem<UHKWorldSimulationSubsystem>())
        {
            FHKBiomeEcologyState State;
            if(!Simulation->GetBiomeState(BiomeId,State))Simulation->RegisterBiome(BiomeId,0.58f,0.0f);
        }
        if (!PersistentRegionId.IsValid()) PersistentRegionId = FGuid::NewGuid();
        if (UHKWorldSimulationSubsystem* Simulation = World->GetSubsystem<UHKWorldSimulationSubsystem>()) Simulation->RegisterHabitatRegion(PersistentRegionId, HumanDisturbance);
        if(UHKWildlifeHabitatSubsystem* Habitat=World->GetSubsystem<UHKWildlifeHabitatSubsystem>())Habitat->RegisterRegion(this);
        World->GetTimerManager().SetTimer(DisturbanceDecayTimer,this,&AHKWildlifeHabitatRegion::DecayDisturbance,5.0f,true);
    }
}
void AHKWildlifeHabitatRegion::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if(UWorld* World=GetWorld())
    {
        World->GetTimerManager().ClearTimer(DisturbanceDecayTimer);
        if (UHKWorldSimulationSubsystem* Simulation = World->GetSubsystem<UHKWorldSimulationSubsystem>()) Simulation->UnregisterHabitatRegion(PersistentRegionId, HumanDisturbance);
        if(UHKWildlifeHabitatSubsystem* Habitat=World->GetSubsystem<UHKWildlifeHabitatSubsystem>())Habitat->UnregisterRegion(this);
    }
    Super::EndPlay(EndPlayReason);
}
bool AHKWildlifeHabitatRegion::ContainsPoint(const FVector& WorldPosition) const
{
    if(!HabitatBounds)return false;
    const FVector Local=HabitatBounds->GetComponentTransform().InverseTransformPosition(WorldPosition);
    const FVector Extent=HabitatBounds->GetScaledBoxExtent();
    return FMath::Abs(Local.X)<=Extent.X&&FMath::Abs(Local.Y)<=Extent.Y&&FMath::Abs(Local.Z)<=Extent.Z;
}
void AHKWildlifeHabitatRegion::AddHumanDisturbance(float Amount)
{
    HumanDisturbance=FMath::Clamp(HumanDisturbance+Amount,0.0f,1.0f);
}
void AHKWildlifeHabitatRegion::RestoreHumanDisturbance(float Value)
{
    HumanDisturbance=FMath::Clamp(Value,0.0f,1.0f);
    if (UWorld* World = GetWorld()) if (UHKWorldSimulationSubsystem* Simulation = World->GetSubsystem<UHKWorldSimulationSubsystem>()) Simulation->UnregisterHabitatRegion(PersistentRegionId, HumanDisturbance);
}
void AHKWildlifeHabitatRegion::DecayDisturbance()
{
    HumanDisturbance=FMath::Max(0.0f,HumanDisturbance-FMath::Max(0.0f,DisturbanceRecoveryPerSecond)*5.0f);
    if (UWorld* World = GetWorld()) if (UHKWorldSimulationSubsystem* Simulation = World->GetSubsystem<UHKWorldSimulationSubsystem>()) Simulation->UnregisterHabitatRegion(PersistentRegionId, HumanDisturbance);
}
