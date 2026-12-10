#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HKBiomeRegionActor.generated.h"

class UBoxComponent;
class UPCGComponent;
class UPCGGraph;
class UHKBiomeDefinition;

/** Bounded region actor that evaluates a native Unreal PCG graph for one biome zone. */
UCLASS(Blueprintable)
class HAUNTEDKINGDOM_API AHKBiomeRegionActor : public AActor
{
    GENERATED_BODY()
public:
    AHKBiomeRegionActor();

    UFUNCTION(CallInEditor, BlueprintCallable, Category="Haunted Kingdom|Biome")
    void GenerateBiome();

    UFUNCTION(CallInEditor, BlueprintCallable, Category="Haunted Kingdom|Biome")
    void ClearBiome();

    UFUNCTION(BlueprintPure, Category="Haunted Kingdom|Biome")
    UHKBiomeDefinition* GetBiomeDefinition() const { return BiomeDefinition; }

    UFUNCTION(BlueprintPure, Category="Haunted Kingdom|Biome")
    UPCGComponent* GetPCGComponent() const { return PCGComponent; }

protected:
    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
    TObjectPtr<UBoxComponent> RegionBounds;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
    TObjectPtr<UPCGComponent> PCGComponent;

    // Per-region transient graph clone: density changes never mutate the shared Data Asset graph.
    UPROPERTY(Transient)
    TObjectPtr<UPCGGraph> RuntimeGraph;

    UPROPERTY(Transient)
    TObjectPtr<UPCGGraph> RuntimeGraphSource;

    UPROPERTY(Transient)
    float RuntimeAppliedDensityMultiplier = -1.0f;

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Biome")
    TObjectPtr<UHKBiomeDefinition> BiomeDefinition;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Biome|Bounds", meta=(ClampMin="100.0"))
    FVector RegionExtent = FVector(5000.0, 5000.0, 1500.0);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Biome|Generation")
    bool bGenerateInEditor = false;

private:
    void ApplyBiomeConfiguration();
};
