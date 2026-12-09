#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "HKBiomeDefinition.generated.h"

class UPCGGraph;
class UMaterialInterface;
class USoundBase;

/** Data-driven recipe for a biome. The referenced native PCG Graph owns placement rules and mesh references. */
UCLASS(BlueprintType)
class HAUNTEDKINGDOM_API UHKBiomeDefinition : public UPrimaryDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Biome")
    FName BiomeId = TEXT("Darkwood");

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Biome")
    FText DisplayName;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Biome", meta=(MultiLine=true))
    FText DesignNotes;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="PCG")
    TObjectPtr<UPCGGraph> GenerationGraph;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="PCG", meta=(ClampMin="0.0", ClampMax="4.0"))
    float DensityMultiplier = 1.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="PCG")
    int32 SeedOffset = 0;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Streaming")
    bool bGenerateAtRuntime = true;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Streaming")
    bool bRegenerateWhenGraphChanges = false;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Visual")
    TObjectPtr<UMaterialInterface> GroundMaterialOverride;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Visual")
    FLinearColor BiomeTint = FLinearColor::White;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Audio")
    TObjectPtr<USoundBase> AmbientSound;
};
