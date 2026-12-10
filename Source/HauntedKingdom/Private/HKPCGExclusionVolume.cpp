#include "HKPCGExclusionVolume.h"
#include "Components/BoxComponent.h"

AHKPCGExclusionVolume::AHKPCGExclusionVolume()
{
    PrimaryActorTick.bCanEverTick = false;
    Tags.AddUnique(TEXT("PCG_BiomeExclusion"));

    ExclusionBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("ExclusionBounds"));
    SetRootComponent(ExclusionBounds);
    ExclusionBounds->SetBoxExtent(HalfExtent);
    ExclusionBounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ExclusionBounds->SetGenerateOverlapEvents(false);
    ExclusionBounds->SetCanEverAffectNavigation(false);
    ExclusionBounds->SetHiddenInGame(true);
    ExclusionBounds->ComponentTags.AddUnique(TEXT("BiomeExclusion"));
}

void AHKPCGExclusionVolume::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    RefreshExclusionTags();
}

void AHKPCGExclusionVolume::RefreshExclusionTags()
{
    if (!ExclusionBounds) return;
    ExclusionBounds->SetBoxExtent(HalfExtent);
    if (bExcludeFromBiomeGeneration)
    {
        Tags.AddUnique(TEXT("PCG_BiomeExclusion"));
        ExclusionBounds->ComponentTags.AddUnique(TEXT("BiomeExclusion"));
    }
    else
    {
        Tags.Remove(TEXT("PCG_BiomeExclusion"));
        ExclusionBounds->ComponentTags.Remove(TEXT("BiomeExclusion"));
    }
}
