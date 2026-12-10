#include "HKForestSpeciesProfile.h"
namespace
{
    float HKBellCurve(float Value, float Ideal, float Tolerance)
    {
        const float SafeTolerance = FMath::Max(0.02f, Tolerance);
        const float Normalized = (Value - Ideal) / SafeTolerance;
        return FMath::Exp(-0.5f * Normalized * Normalized);
    }
}
float UHKForestSpeciesProfile::EvaluateClimateSuitability(
    float Moisture, float Nutrients, float Shade, float ColdStress) const
{
    const float MoistureScore = HKBellCurve(FMath::Clamp(Moisture, 0.0f, 1.0f), IdealMoisture, MoistureTolerance);
    const float NutrientScore = HKBellCurve(FMath::Clamp(Nutrients, 0.0f, 1.0f), IdealNutrients, NutrientTolerance);
    const float ShadeScore = FMath::Lerp(1.0f, FMath::Clamp(ShadeTolerance + 0.25f, 0.0f, 1.0f), FMath::Clamp(Shade, 0.0f, 1.0f));
    const float ColdScore = 1.0f - FMath::Clamp(ColdStress, 0.0f, 1.0f) * (1.0f - FMath::Clamp(ColdTolerance, 0.0f, 1.0f));
    return FMath::Clamp(FMath::Pow(MoistureScore, 0.38f) * FMath::Pow(NutrientScore, 0.28f) *
        FMath::Pow(ShadeScore, 0.18f) * FMath::Pow(ColdScore, 0.16f), 0.0f, 1.0f);
}
float UHKForestSpeciesProfile::EvaluateWindStability(float WindSpeedCmPerSecond, float TreeHeightCm) const
{
    const float HeightFactor = FMath::Sqrt(FMath::Max(0.1f, TreeHeightCm / 1000.0f));
    const float Exposure = FMath::Clamp(WindSpeedCmPerSecond / (850.0f * FMath::Max(0.15f, WindResistance)), 0.0f, 2.0f);
    const float FlexBenefit = FMath::Lerp(0.78f, 1.12f, FMath::Clamp(Flexibility, 0.0f, 1.0f));
    return FMath::Clamp(1.0f - Exposure * HeightFactor * 0.34f / FlexBenefit, 0.05f, 1.0f);
}
