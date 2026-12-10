#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "HKWildlifeHabitatProfile.generated.h"

/** Data-driven environmental tolerances for a wildlife species or creature family. */
UCLASS(BlueprintType)
class HAUNTEDKINGDOM_API UHKWildlifeHabitatProfile:public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Habitat") FName SpeciesId=TEXT("Bat");
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Habitat|Moisture",meta=(ClampMin="0",ClampMax="1")) float PreferredMoisture=0.58f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Habitat|Moisture",meta=(ClampMin="0.01",ClampMax="1")) float MoistureTolerance=0.34f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Habitat|Cover",meta=(ClampMin="0",ClampMax="1")) float PreferredCanopy=0.62f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Habitat|Cover",meta=(ClampMin="0.01",ClampMax="1")) float CanopyTolerance=0.42f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Habitat|Climate",meta=(ClampMin="-40",ClampMax="60")) float PreferredTemperatureC=12.0f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Habitat|Climate",meta=(ClampMin="1",ClampMax="50")) float TemperatureToleranceC=18.0f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Habitat|Threat",meta=(ClampMin="0",ClampMax="1")) float MaximumCorruption=0.72f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Habitat|Threat",meta=(ClampMin="0",ClampMax="1")) float MaximumDanger=0.55f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Habitat|Threat",meta=(ClampMin="0",ClampMax="1")) float MaximumHumanDisturbance=0.65f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Habitat|Cover",meta=(ClampMin="0",ClampMax="1")) float MinimumVegetationHealth=0.2f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Habitat|Activity",meta=(ClampMin="0",ClampMax="1")) float NocturnalPreference=0.85f;
    UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Habitat|Activity",meta=(ClampMin="0",ClampMax="1")) float RainTolerance=0.8f;

    UFUNCTION(BlueprintPure,Category="Habitat")
    float Evaluate(float Moisture,float Canopy,float TemperatureC,float Corruption,float Danger,
        float HumanDisturbance,float VegetationHealth,float NightFactor,float RainIntensity) const;
};
