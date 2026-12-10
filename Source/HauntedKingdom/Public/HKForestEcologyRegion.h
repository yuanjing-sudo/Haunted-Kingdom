#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HKForestEcologyRegion.generated.h"
class UBoxComponent;
class UHKForestSpeciesProfile;

UCLASS(Blueprintable)
class HAUNTEDKINGDOM_API AHKForestEcologyRegion : public AActor
{
    GENERATED_BODY()
public:
    AHKForestEcologyRegion();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    UFUNCTION(BlueprintPure, Category="Haunted Kingdom|Ecology")
    bool ContainsPoint(const FVector& WorldPosition) const;
    UFUNCTION(BlueprintPure, Category="Haunted Kingdom|Ecology")
    int32 GetPriority() const { return Priority; }

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
    TObjectPtr<UBoxComponent> RegionBounds;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Ecology")
    TArray<TObjectPtr<UHKForestSpeciesProfile>> SpeciesProfiles;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Ecology")
    int32 Priority = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Ecology", meta=(ClampMin="0.0", ClampMax="1.0"))
    float ColdStress = 0.12f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Ecology")
    FName BiomeId = TEXT("TemperateForest");
protected:
    virtual void OnConstruction(const FTransform& Transform) override;
};
