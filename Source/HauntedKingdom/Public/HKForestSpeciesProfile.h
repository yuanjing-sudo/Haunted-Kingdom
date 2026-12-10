#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "HKForestSpeciesProfile.generated.h"

UCLASS(BlueprintType)
class HAUNTEDKINGDOM_API UHKForestSpeciesProfile : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Identity")
    FName SpeciesId = TEXT("TemperateBroadleaf");
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Climate", meta=(ClampMin="0.0", ClampMax="1.0"))
    float IdealMoisture = 0.58f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Climate", meta=(ClampMin="0.0", ClampMax="1.0"))
    float MoistureTolerance = 0.34f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Climate", meta=(ClampMin="0.0", ClampMax="1.0"))
    float IdealNutrients = 0.52f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Climate", meta=(ClampMin="0.0", ClampMax="1.0"))
    float NutrientTolerance = 0.42f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Climate", meta=(ClampMin="0.0", ClampMax="1.0"))
    float ShadeTolerance = 0.55f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Climate", meta=(ClampMin="0.0", ClampMax="1.0"))
    float ColdTolerance = 0.62f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Growth", meta=(ClampMin="0.0", ClampMax="100.0"))
    float AnnualGrowthPercent = 4.0f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Growth", meta=(ClampMin="1.0"))
    float MatureHeightCm = 1800.0f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Growth", meta=(ClampMin="1.0"))
    float MatureCanopyRadiusCm = 420.0f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Growth", meta=(ClampMin="1.0"))
    float ExpectedLifespanYears = 180.0f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Population", meta=(ClampMin="0.0", ClampMax="1.0"))
    float MaximumDensity = 0.78f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Population", meta=(ClampMin="0.0", ClampMax="1.0"))
    float SeedSpreadChance = 0.16f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Wind", meta=(ClampMin="0.0", ClampMax="1.0"))
    float WindResistance = 0.72f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Wind", meta=(ClampMin="0.0", ClampMax="1.0"))
    float Flexibility = 0.58f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Visual")
    FVector2D ScaleRange = FVector2D(0.72f, 1.42f);

    UFUNCTION(BlueprintPure, Category="Haunted Kingdom|Ecology")
    float EvaluateClimateSuitability(float Moisture, float Nutrients, float Shade, float ColdStress) const;
    UFUNCTION(BlueprintPure, Category="Haunted Kingdom|Ecology")
    float EvaluateWindStability(float WindSpeedCmPerSecond, float TreeHeightCm) const;
};
