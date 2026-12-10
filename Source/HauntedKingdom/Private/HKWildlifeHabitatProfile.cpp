#include "HKWildlifeHabitatProfile.h"

float UHKWildlifeHabitatProfile::Evaluate(float Moisture,float Canopy,float TemperatureC,float Corruption,
    float Danger,float HumanDisturbance,float VegetationHealth,float NightFactor,float RainIntensity) const
{
    const auto Bell=[](float Value,float Preferred,float Tolerance)
    {
        const float Normalized=(Value-Preferred)/FMath::Max(0.01f,Tolerance);
        return FMath::Exp(-0.5f*Normalized*Normalized);
    };
    const float MoistureScore=Bell(Moisture,PreferredMoisture,MoistureTolerance);
    const float CanopyScore=Bell(Canopy,PreferredCanopy,CanopyTolerance);
    const float TemperatureScore=Bell(TemperatureC,PreferredTemperatureC,TemperatureToleranceC);
    const float CorruptionScore=1.0f-FMath::Clamp(Corruption/FMath::Max(0.01f,MaximumCorruption),0.0f,1.0f)*0.85f;
    const float DangerScore=1.0f-FMath::Clamp(Danger/FMath::Max(0.01f,MaximumDanger),0.0f,1.0f)*0.9f;
    const float DisturbanceScore=1.0f-FMath::Clamp(HumanDisturbance/FMath::Max(0.01f,MaximumHumanDisturbance),0.0f,1.0f)*0.8f;
    const float HealthScore=FMath::Clamp(VegetationHealth/FMath::Max(0.01f,MinimumVegetationHealth),0.0f,1.0f);
    const float NightScore=FMath::Lerp(1.0f-NocturnalPreference,NocturnalPreference,FMath::Clamp(NightFactor,0.0f,1.0f));
    const float RainScore=1.0f-FMath::Max(0.0f,RainIntensity-RainTolerance)*0.8f;
    return FMath::Clamp(MoistureScore*0.22f+CanopyScore*0.18f+TemperatureScore*0.12f+
        CorruptionScore*0.12f+DangerScore*0.12f+DisturbanceScore*0.08f+
        HealthScore*0.06f+NightScore*0.06f+RainScore*0.04f,0.0f,1.0f);
}
