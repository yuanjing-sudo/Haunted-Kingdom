#include "HKWildlifeHabitatSubsystem.h"
#include "HKWildlifeHabitatRegion.h"
#include "HKWildlifeHabitatProfile.h"
#include "HKHydrologySubsystem.h"
#include "HKForestEcologySubsystem.h"
#include "HKWorldSimulationSubsystem.h"
#include "Engine/World.h"
void UHKWildlifeHabitatSubsystem::RegisterRegion(AHKWildlifeHabitatRegion* Region)
{
    if(!IsValid(Region))return;
    Regions.RemoveAll([](const TObjectPtr<AHKWildlifeHabitatRegion>& R){return !IsValid(R.Get());});
    if(!Regions.Contains(Region))Regions.Add(Region);
}
void UHKWildlifeHabitatSubsystem::UnregisterRegion(AHKWildlifeHabitatRegion* Region){Regions.Remove(Region);}
AHKWildlifeHabitatRegion* UHKWildlifeHabitatSubsystem::FindRegion(const FVector& Position) const
{
    AHKWildlifeHabitatRegion* Best=nullptr;
    for(const TObjectPtr<AHKWildlifeHabitatRegion>& Entry:Regions)
    {
        AHKWildlifeHabitatRegion* Region=Entry.Get();
        if(!IsValid(Region)||!Region->ContainsPoint(Position))continue;
        if(!Best||Region->GetPriority()>Best->GetPriority())Best=Region;
    }
    return Best;
}
FHKWildlifeHabitatSample UHKWildlifeHabitatSubsystem::EvaluateHabitat(const FVector& Position,FName SpeciesId) const
{
    FHKWildlifeHabitatSample Result;
    AHKWildlifeHabitatRegion* Region=FindRegion(Position);
    if(!Region)return Result;
    const UHKWildlifeHabitatProfile* Profile=nullptr;
    for(const TObjectPtr<UHKWildlifeHabitatProfile>& Candidate:Region->Profiles)
        if(IsValid(Candidate)&&Candidate->SpeciesId==SpeciesId){Profile=Candidate;break;}
    if(!Profile)return Result;

    float Moisture=0.5f,Canopy=DefaultCanopy,VegetationHealth=1.0f,Corruption=0.0f,Danger=0.0f;
    float Temperature=10.0f,NightFactor=0.0f,RainIntensity=0.0f;
    if(const UHKHydrologySubsystem* Hydrology=GetWorld()?GetWorld()->GetSubsystem<UHKHydrologySubsystem>():nullptr)
        Moisture=const_cast<UHKHydrologySubsystem*>(Hydrology)->SampleAt(Position).SoilMoisture;
    if(const UHKForestEcologySubsystem* Ecology=GetWorld()?GetWorld()->GetSubsystem<UHKForestEcologySubsystem>():nullptr)
    {
        const FHKForestSiteSample Forest=const_cast<UHKForestEcologySubsystem*>(Ecology)->EvaluateSite(Position);
        if(Forest.bHasEcologyData){Canopy=Forest.CanopyCover;VegetationHealth=Forest.Health;}
    }
    if(const UHKWorldSimulationSubsystem* Simulation=GetWorld()?GetWorld()->GetSubsystem<UHKWorldSimulationSubsystem>():nullptr)
    {
        const FHKWorldSnapshot Snapshot=Simulation->GetSnapshot();
        Temperature=Snapshot.TemperatureC;RainIntensity=Snapshot.WeatherIntensity;
        NightFactor=(Snapshot.Phase==EHKWorldPhase::Night||Snapshot.Phase==EHKWorldPhase::DeepNight)?1.0f:
            (Snapshot.Phase==EHKWorldPhase::Dusk||Snapshot.Phase==EHKWorldPhase::Dawn?0.5f:0.0f);
        FHKBiomeEcologyState Biome;
        if(Simulation->GetBiomeState(Region->BiomeId,Biome)){Corruption=Biome.Corruption;Danger=Biome.AmbientDanger;}
    }
    Result.bHasData=true;Result.SpeciesId=SpeciesId;Result.Moisture=Moisture;Result.Canopy=Canopy;
    Result.Danger=Danger;Result.Corruption=Corruption;Result.HumanDisturbance=Region->HumanDisturbance;
    const float ProfileScore=Profile->Evaluate(Moisture,Canopy,Temperature,Corruption,Danger,
        Region->HumanDisturbance,VegetationHealth,NightFactor,RainIntensity);
    Result.Suitability=FMath::Clamp(ProfileScore*Region->HabitatQuality*
        (1.0f+Region->ShelterFromWeather*0.12f),0.0f,1.0f);
    return Result;
}
void UHKWildlifeHabitatSubsystem::ReportDisturbance(const FVector& Position,float Amount)
{
    AHKWildlifeHabitatRegion* Region=FindRegion(Position);
    if(!Region)return;
    const float Safe=FMath::Clamp(Amount,0.0f,1.0f);
    Region->AddHumanDisturbance(Safe);
    if(UHKWorldSimulationSubsystem* Simulation=GetWorld()?GetWorld()->GetSubsystem<UHKWorldSimulationSubsystem>():nullptr)
        Simulation->AddBiomePressure(Region->BiomeId,Safe*0.12f,Safe*0.025f,0.0f);
}
