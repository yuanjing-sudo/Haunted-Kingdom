#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "HKQuestSubsystem.h"
#include "HKHydrologySubsystem.h"
#include "HKWorldSimulationSubsystem.h"
#include "HKForestEcologySubsystem.h"
#include "HKWorldSaveGame.generated.h"

USTRUCT()
struct FHKHabitatRegionSaveData
{
    GENERATED_BODY()
    UPROPERTY(SaveGame) FGuid PersistentRegionId;
    UPROPERTY(SaveGame) FName ActorName=NAME_None;
    UPROPERTY(SaveGame) float HumanDisturbance=0.0f;
};
UCLASS()
class HAUNTEDKINGDOM_API UHKWorldSaveGame : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY(VisibleAnywhere, SaveGame, Category="Save")
    int32 SaveVersion = 4;

    UPROPERTY(VisibleAnywhere, SaveGame, Category="Player")
    FTransform PlayerTransform = FTransform::Identity;

    UPROPERTY(VisibleAnywhere, SaveGame, Category="Player")
    float PlayerHealth = 100.0f;

    UPROPERTY(VisibleAnywhere, SaveGame, Category="Player")
    TMap<FName, int32> InventoryItems;

    UPROPERTY(VisibleAnywhere, SaveGame, Category="World")
    float WorldTimeOfDay = 0.72f;

    UPROPERTY(VisibleAnywhere, SaveGame, Category="World")
    uint8 WeatherState = 0;

    UPROPERTY(VisibleAnywhere, SaveGame, Category="World")
    double SimulationWorldHours = 18.0;

    UPROPERTY(VisibleAnywhere, SaveGame, Category="World")
    int32 SimulationDayNumber = 1;

    UPROPERTY(VisibleAnywhere, SaveGame, Category="World")
    uint8 SimulationWeatherState = static_cast<uint8>(EHKWeatherState::Mist);

    UPROPERTY(VisibleAnywhere, SaveGame, Category="World")
    float SimulationWeatherIntensity = 0.28f;

    UPROPERTY(VisibleAnywhere, SaveGame, Category="World")
    TArray<FHKSavedHydrologyCell> HydrologyCells;

    UPROPERTY(VisibleAnywhere, SaveGame, Category="World")
    TArray<FHKBiomeEcologyState> BiomeStates;

    UPROPERTY(VisibleAnywhere, SaveGame, Category="World")
    TArray<FHKForestCellSaveData> ForestCells;

    UPROPERTY(VisibleAnywhere, SaveGame, Category="World")
    float ForestSimulationYears = 0.0f;

    UPROPERTY(VisibleAnywhere, SaveGame, Category="World")
    TArray<FHKHabitatRegionSaveData> HabitatRegions;

    UPROPERTY(VisibleAnywhere, SaveGame, Category="World")
    TArray<FHKHabitatDisturbanceState> HabitatDisturbanceStates;

    UPROPERTY(VisibleAnywhere, SaveGame, Category="Quest")
    TMap<FName, FHKQuestProgressRecord> QuestProgress;
};
