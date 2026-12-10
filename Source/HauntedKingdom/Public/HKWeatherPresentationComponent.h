#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HKWorldSimulationSubsystem.h"
#include "HKWeatherPresentationComponent.generated.h"
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UAudioComponent;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FHKWeatherPresentationUpdated,EHKWeatherState,Weather,EHKWorldPhase,Phase);
/** Optional bridge from simulated weather/time to authored lighting, fog and ambience components. */
UCLASS(ClassGroup=(HauntedKingdom),meta=(BlueprintSpawnableComponent))
class HAUNTEDKINGDOM_API UHKWeatherPresentationComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UHKWeatherPresentationComponent();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Presentation") TObjectPtr<UDirectionalLightComponent> SunLight;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Presentation") TObjectPtr<UExponentialHeightFogComponent> HeightFog;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Presentation") TObjectPtr<UAudioComponent> AmbientAudio;
    UPROPERTY(BlueprintAssignable,Category="Presentation") FHKWeatherPresentationUpdated OnPresentationUpdated;
    UFUNCTION(BlueprintImplementableEvent,Category="Presentation") void OnWeatherVfxRequested(EHKWeatherState Weather,float Intensity,float Wind);
private:
    TWeakObjectPtr<UHKWorldSimulationSubsystem> Simulation;
    float BaseLightIntensity=5.0f;
    float BaseFogDensity=0.02f;
    UFUNCTION() void HandleSnapshot(FHKWorldSnapshot Snapshot);
    UFUNCTION() void HandleWeather(EHKWeatherState Previous,EHKWeatherState Current);
    void ApplySnapshot(const FHKWorldSnapshot& Snapshot);
};
