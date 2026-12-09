#include "HKBiomeRegionActor.h"
#include "Components/BoxComponent.h"
#include "PCGComponent.h"
#include "PCGGraph.h"
#include "HKBiomeDefinition.h"

AHKBiomeRegionActor::AHKBiomeRegionActor()
{
    PrimaryActorTick.bCanEverTick = false;
    RegionBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("BiomeBounds"));
    SetRootComponent(RegionBounds);
    RegionBounds->SetBoxExtent(RegionExtent);
    RegionBounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    RegionBounds->SetHiddenInGame(true);
    RegionBounds->SetCanEverAffectNavigation(false);

    PCGComponent = CreateDefaultSubobject<UPCGComponent>(TEXT("BiomePCG"));
    PCGComponent->SetupAttachment(RegionBounds);
}

void AHKBiomeRegionActor::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    if (RegionBounds)
    {
        RegionBounds->SetBoxExtent(RegionExtent);
    }
    ApplyBiomeConfiguration();
    if (bGenerateInEditor && BiomeDefinition && BiomeDefinition->GenerationGraph)
    {
        GenerateBiome();
    }
}

void AHKBiomeRegionActor::BeginPlay()
{
    Super::BeginPlay();
    if (BiomeDefinition && BiomeDefinition->bGenerateAtRuntime)
    {
        GenerateBiome();
    }
}

void AHKBiomeRegionActor::ApplyBiomeConfiguration()
{
    if (PCGComponent && BiomeDefinition && BiomeDefinition->GenerationGraph)
    {
        PCGComponent->SetGraph(BiomeDefinition->GenerationGraph);
    }
}

void AHKBiomeRegionActor::GenerateBiome()
{
    if (!BiomeDefinition)
    {
        UE_LOG(LogTemp, Warning, TEXT("HK Biome: %s has no Biome Definition assigned."), *GetName());
        return;
    }
    if (!BiomeDefinition->GenerationGraph)
    {
        UE_LOG(LogTemp, Warning, TEXT("HK Biome: %s has no PCG Graph assigned."), *BiomeDefinition->GetName());
        return;
    }
    ApplyBiomeConfiguration();
    if (PCGComponent)
    {
        PCGComponent->Generate(BiomeDefinition->bRegenerateWhenGraphChanges);
    }
}

void AHKBiomeRegionActor::ClearBiome()
{
    if (PCGComponent)
    {
        PCGComponent->CleanupLocal(true);
    }
}
