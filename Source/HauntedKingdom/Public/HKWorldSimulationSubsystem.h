#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "HKWorldSimulationSubsystem.generated.h"

UENUM(BlueprintType)
enum class EHKWeatherState : uint8 { Clear, Overcast, Mist, Rain, HeavyRain, Storm, Snow, SupernaturalFog };
UENUM(BlueprintType)
enum class EHKWorldPhase : uint8 { Dawn, Day, Dusk, Night, DeepNight };

USTRUCT(BlueprintType)
struct FHKBiomeEcologyState
{
    GENERATED_BODY()
    UPROPERTY(SaveGame,BlueprintReadOnly) FName BiomeId = NAME_None;
    UPROPERTY(SaveGame,BlueprintReadOnly) float WildlifeActivity = 0.5f;
    UPROPERTY(SaveGame,BlueprintReadOnly) float PredatorPressure = 0.1f;
    UPROPERTY(SaveGame,BlueprintReadOnly) float VegetationHealth = 1.0f;
    UPROPERTY(SaveGame,BlueprintReadOnly) float Corruption = 0.0f;
    UPROPERTY(SaveGame,BlueprintReadOnly) float Moisture = 0.5f;
    UPROPERTY(SaveGame,BlueprintReadOnly) float AmbientDanger = 0.0f;
    UPROPERTY(SaveGame,BlueprintReadOnly) int32 ActivePopulationEstimate = 0;
    UPROPERTY(SaveGame,BlueprintReadOnly) double LastSimulationTime = 0.0;
};
USTRUCT(BlueprintType)
struct FHKHabitatDisturbanceState
{
    GENERATED_BODY()
    UPROPERTY(SaveGame, BlueprintReadOnly) FGuid RegionId;
    UPROPERTY(SaveGame, BlueprintReadOnly) float HumanDisturbance = 0.0f;
};
USTRUCT(BlueprintType)
struct FHKWorldSnapshot
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) double WorldHours = 18.0;
    UPROPERTY(BlueprintReadOnly) int32 DayNumber = 1;
    UPROPERTY(BlueprintReadOnly) EHKWorldPhase Phase = EHKWorldPhase::Dusk;
    UPROPERTY(BlueprintReadOnly) EHKWeatherState Weather = EHKWeatherState::Mist;
    UPROPERTY(BlueprintReadOnly) float WeatherIntensity = 0.25f;
    UPROPERTY(BlueprintReadOnly) float WindStrength = 0.2f;
    UPROPERTY(BlueprintReadOnly) float TemperatureC = 11.0f;
    UPROPERTY(BlueprintReadOnly) float SupernaturalInfluence = 0.0f;
};
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FHKWorldPhaseChanged,EHKWorldPhase,Previous,EHKWorldPhase,Current);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FHKWeatherChanged,EHKWeatherState,Previous,EHKWeatherState,Current);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHKWorldSnapshotUpdated,FHKWorldSnapshot,Snapshot);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHKBioStateChanged,FHKBiomeEcologyState,State);

UCLASS()
class HAUNTEDKINGDOM_API UHKWorldSimulationSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    UPROPERTY(BlueprintAssignable,Category="World|Time") FHKWorldPhaseChanged OnWorldPhaseChanged;
    UPROPERTY(BlueprintAssignable,Category="World|Weather") FHKWeatherChanged OnWeatherChanged;
    UPROPERTY(BlueprintAssignable,Category="World|Simulation") FHKWorldSnapshotUpdated OnSnapshotUpdated;
    UPROPERTY(BlueprintAssignable,Category="World|Ecology") FHKBioStateChanged OnBiomeStateChanged;
    UFUNCTION(BlueprintCallable,Category="World|Time") void SetWorldTime(double Hours,int32 Day);
    UFUNCTION(BlueprintCallable,Category="World|Time") void AdvanceWorldHours(double Hours);
    UFUNCTION(BlueprintCallable,Category="World|Weather") void SetWeather(EHKWeatherState NewWeather,float Intensity);
    UFUNCTION(BlueprintCallable,Category="World|Weather") void RequestWeatherTransition();
    UFUNCTION(BlueprintCallable,Category="World|Ecology") void RegisterBiome(FName BiomeId,float InitialMoisture=0.5f,float InitialCorruption=0.0f);
    UFUNCTION(BlueprintCallable,Category="World|Ecology") void AddBiomePressure(FName BiomeId,float PredatorDelta,float CorruptionDelta,float MoistureDelta);
    UFUNCTION(BlueprintCallable,Category="World|Ecology") void ReportWildlifePopulation(FName BiomeId,int32 PopulationEstimate);
    UFUNCTION(BlueprintPure,Category="World|Simulation") FHKWorldSnapshot GetSnapshot() const { return Snapshot; }
    UFUNCTION(BlueprintPure,Category="World|Ecology") bool GetBiomeState(FName BiomeId,FHKBiomeEcologyState& OutState) const;
    UFUNCTION(BlueprintPure,Category="World|Time") EHKWorldPhase GetWorldPhase() const { return Snapshot.Phase; }
    void CaptureBiomeStates(TArray<FHKBiomeEcologyState>& OutStates) const;
    void RestoreBiomeStates(const TArray<FHKBiomeEcologyState>& SavedStates);
    void RegisterHabitatRegion(const FGuid& RegionId, float& InOutDisturbance);
    void UnregisterHabitatRegion(const FGuid& RegionId, float HumanDisturbance);
    void CaptureHabitatDisturbanceStates(TArray<FHKHabitatDisturbanceState>& OutStates) const;
    void RestoreHabitatDisturbanceStates(const TArray<FHKHabitatDisturbanceState>& SavedStates);
protected:
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="World|Time",meta=(ClampMin="0.01")) float RealSecondsPerGameHour=90.0f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="World|Time") bool bAdvanceTimeAutomatically=true;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="World|Weather") float WeatherTransitionInterval=480.0f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="World|Ecology") float EcologyStepSeconds=15.0f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="World|Ecology") float CorruptionSpreadRate=0.003f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="World|Ecology") float VegetationRecoveryRate=0.0015f;
private:
    UPROPERTY() FHKWorldSnapshot Snapshot;
    UPROPERTY() TMap<FName,FHKBiomeEcologyState> Biomes;
    TMap<FGuid,float> HabitatDisturbanceById;
    FTimerHandle ClockTimer,WeatherTimer,EcologyTimer;
    FRandomStream RandomStream;
    void ClockStep();
    void EcologyStep();
    void ChooseNextWeather();
    void RecalculateDerivedWorldState();
    EHKWorldPhase CalculatePhase(double Hours) const;
    float CalculateDaylight(double Hours) const;
};
