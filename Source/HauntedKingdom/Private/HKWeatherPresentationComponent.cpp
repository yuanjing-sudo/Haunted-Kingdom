#include "HKWeatherPresentationComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"

UHKWeatherPresentationComponent::UHKWeatherPresentationComponent() { PrimaryComponentTick.bCanEverTick=false; }
void UHKWeatherPresentationComponent::BeginPlay()
{
    Super::BeginPlay();
    Simulation=GetWorld()?GetWorld()->GetSubsystem<UHKWorldSimulationSubsystem>():nullptr;
    if (Simulation.IsValid())
    {
        Simulation->OnSnapshotUpdated.AddDynamic(this,&UHKWeatherPresentationComponent::HandleSnapshot);
        Simulation->OnWeatherChanged.AddDynamic(this,&UHKWeatherPresentationComponent::HandleWeather);
        if (SunLight) BaseLightIntensity=SunLight->Intensity;
        if (HeightFog) BaseFogDensity=HeightFog->FogDensity;
        ApplySnapshot(Simulation->GetSnapshot());
    }
}
void UHKWeatherPresentationComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (Simulation.IsValid())
    {
        Simulation->OnSnapshotUpdated.RemoveDynamic(this,&UHKWeatherPresentationComponent::HandleSnapshot);
        Simulation->OnWeatherChanged.RemoveDynamic(this,&UHKWeatherPresentationComponent::HandleWeather);
    }
    Simulation.Reset(); Super::EndPlay(EndPlayReason);
}
void UHKWeatherPresentationComponent::HandleSnapshot(FHKWorldSnapshot Snapshot) { ApplySnapshot(Snapshot); }
void UHKWeatherPresentationComponent::HandleWeather(EHKWeatherState,EHKWeatherState) { if (Simulation.IsValid()) ApplySnapshot(Simulation->GetSnapshot()); }
void UHKWeatherPresentationComponent::ApplySnapshot(const FHKWorldSnapshot& Snapshot)
{
    const float DayFactor=FMath::Clamp((Snapshot.WorldHours>=5.0&&Snapshot.WorldHours<19.0)?1.0f:0.16f,0.0f,1.0f);
    float WeatherLight=1.0f,Fog=0.0f,Audio=0.0f;
    switch(Snapshot.Weather)
    {
        case EHKWeatherState::Clear: WeatherLight=1.0f; Fog=0.0f; Audio=0.0f; break;
        case EHKWeatherState::Overcast: WeatherLight=0.82f; Fog=0.12f; Audio=0.08f; break;
        case EHKWeatherState::Mist: WeatherLight=0.78f; Fog=0.48f; Audio=0.12f; break;
        case EHKWeatherState::Rain: WeatherLight=0.72f; Fog=0.22f; Audio=0.45f; break;
        case EHKWeatherState::HeavyRain: WeatherLight=0.58f; Fog=0.32f; Audio=0.78f; break;
        case EHKWeatherState::Storm: WeatherLight=0.46f; Fog=0.42f; Audio=1.0f; break;
        case EHKWeatherState::Snow: WeatherLight=0.84f; Fog=0.38f; Audio=0.32f; break;
        case EHKWeatherState::SupernaturalFog: WeatherLight=0.62f; Fog=0.88f; Audio=0.25f; break;
    }
    const float Intensity=FMath::Clamp(Snapshot.WeatherIntensity,0.0f,1.0f);
    if (SunLight)
    {
        const float NightIntensity=FMath::Min(BaseLightIntensity,0.12f);
        const float Target=FMath::Lerp(NightIntensity,BaseLightIntensity*WeatherLight,DayFactor);
        SunLight->SetIntensity(Target);
    }
    if (HeightFog)
    {
        const float TargetDensity=BaseFogDensity+Fog*(0.012f+0.045f*Intensity);
        HeightFog->SetFogDensity(TargetDensity);
        HeightFog->SetVolumetricFog(Snapshot.Weather==EHKWeatherState::Mist||Snapshot.Weather==EHKWeatherState::SupernaturalFog||Snapshot.Weather==EHKWeatherState::Storm);
    }
    if (AmbientAudio) AmbientAudio->SetVolumeMultiplier(FMath::Clamp(Audio*Intensity,0.0f,1.0f));
    OnWeatherVfxRequested(Snapshot.Weather,Intensity,Snapshot.WindStrength);
    OnPresentationUpdated.Broadcast(Snapshot.Weather,Snapshot.Phase);
}
