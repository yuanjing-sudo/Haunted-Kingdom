#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "HKWildlifeHabitatSubsystem.generated.h"
class AHKWildlifeHabitatRegion;
class UHKWildlifeHabitatProfile;
USTRUCT(BlueprintType)
struct FHKWildlifeHabitatSample
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly,Category="Habitat") bool bHasData=false;
    UPROPERTY(BlueprintReadOnly,Category="Habitat") FName SpeciesId=NAME_None;
    UPROPERTY(BlueprintReadOnly,Category="Habitat") float Suitability=0.0f;
    UPROPERTY(BlueprintReadOnly,Category="Habitat") float Moisture=0.0f;
    UPROPERTY(BlueprintReadOnly,Category="Habitat") float Canopy=0.0f;
    UPROPERTY(BlueprintReadOnly,Category="Habitat") float Danger=0.0f;
    UPROPERTY(BlueprintReadOnly,Category="Habitat") float HumanDisturbance=0.0f;
    UPROPERTY(BlueprintReadOnly,Category="Habitat") float Corruption=0.0f;
};
/** Scores wildlife habitat using hydrology, forest succession, biome pressure and local disturbance. */
UCLASS()
class HAUNTEDKINGDOM_API UHKWildlifeHabitatSubsystem:public UWorldSubsystem
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable,Category="Haunted Kingdom|Wildlife") FHKWildlifeHabitatSample EvaluateHabitat(const FVector& Position,FName SpeciesId) const;
    UFUNCTION(BlueprintCallable,Category="Haunted Kingdom|Wildlife") void ReportDisturbance(const FVector& Position,float Amount);
    void RegisterRegion(AHKWildlifeHabitatRegion* Region);
    void UnregisterRegion(AHKWildlifeHabitatRegion* Region);
protected:
    UPROPERTY(EditAnywhere,Category="Wildlife|Habitat",meta=(ClampMin="0",ClampMax="1")) float DefaultCanopy=0.42f;
private:
    UPROPERTY(Transient) TArray<TObjectPtr<AHKWildlifeHabitatRegion>> Regions;
    AHKWildlifeHabitatRegion* FindRegion(const FVector& Position) const;
};
