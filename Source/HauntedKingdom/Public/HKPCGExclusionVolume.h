#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HKPCGExclusionVolume.generated.h"

class UBoxComponent;

/**
 * Explicit PCG keep-clear volume. PCG graphs query actors tagged
 * PCG_BiomeExclusion and subtract their tagged primitive components from
 * candidate placement data before spawning environment meshes.
 */
UCLASS(Blueprintable)
class HAUNTEDKINGDOM_API AHKPCGExclusionVolume : public AActor
{
    GENERATED_BODY()

public:
    AHKPCGExclusionVolume();

    UFUNCTION(CallInEditor, BlueprintCallable, Category="Haunted Kingdom|PCG Exclusion")
    void RefreshExclusionTags();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="PCG Exclusion")
    TObjectPtr<UBoxComponent> ExclusionBounds;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="PCG Exclusion",
        meta=(ClampMin="50.0"))
    FVector HalfExtent = FVector(500.0, 500.0, 500.0);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="PCG Exclusion")
    bool bExcludeFromBiomeGeneration = true;
};
