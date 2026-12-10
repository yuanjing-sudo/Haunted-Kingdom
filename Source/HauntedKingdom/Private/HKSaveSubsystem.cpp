#include "HKSaveSubsystem.h"

#include "HKCharacter.h"
#include "HKHealthComponent.h"
#include "HKInventoryComponent.h"
#include "HKWorldDirector.h"
#include "HKWorldSaveGame.h"
#include "HKQuestSubsystem.h"
#include "HKHydrologySubsystem.h"
#include "HKWorldSimulationSubsystem.h"
#include "HKForestEcologySubsystem.h"
#include "HKWildlifeHabitatRegion.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"

bool UHKSaveSubsystem::IsValidSlotName(const FString& SlotName) const
{
    return !SlotName.IsEmpty() && SlotName.Len() <= 64
        && !SlotName.Contains(TEXT("/")) && !SlotName.Contains(TEXT("\\"));
}

bool UHKSaveSubsystem::DoesCheckpointExist(const FString& SlotName, int32 UserIndex) const
{
    return IsValidSlotName(SlotName) && UGameplayStatics::DoesSaveGameExist(SlotName, UserIndex);
}

bool UHKSaveSubsystem::SaveCheckpoint(const FString& SlotName, int32 UserIndex)
{
    if (!IsValidSlotName(SlotName) || !GetWorld()) return false;

    APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
    AHKCharacter* Character = PC ? Cast<AHKCharacter>(PC->GetPawn()) : nullptr;
    if (!Character)
    {
        UE_LOG(LogTemp, Warning, TEXT("HK Save: possessed pawn is not AHKCharacter."));
        return false;
    }

    UHKWorldSaveGame* SaveObject = Cast<UHKWorldSaveGame>(
        UGameplayStatics::CreateSaveGameObject(UHKWorldSaveGame::StaticClass()));
    if (!SaveObject) return false;

    SaveObject->SaveVersion = 4;
    SaveObject->PlayerTransform = Character->GetActorTransform();
    if (const UHKHealthComponent* Health = Character->GetHealthComponent())
        SaveObject->PlayerHealth = Health->GetHealth();
    if (const UHKInventoryComponent* Inventory = Character->GetInventory())
        SaveObject->InventoryItems = Inventory->GetItemsSnapshot();

    if (UGameInstance* GameInstance = GetGameInstance())
    {
        if (UHKQuestSubsystem* Quests = GameInstance->GetSubsystem<UHKQuestSubsystem>())
        {
            SaveObject->QuestProgress = Quests->GetProgressSnapshot();
        }
    }

    for (TActorIterator<AHKWorldDirector> It(GetWorld()); It; ++It)
    {
        SaveObject->WorldTimeOfDay = It->GetTimeOfDay();
        SaveObject->WeatherState = static_cast<uint8>(It->GetWeather());
        break;
    }
    if(UHKWorldSimulationSubsystem* Simulation=GetWorld()->GetSubsystem<UHKWorldSimulationSubsystem>())
    {
        const FHKWorldSnapshot Snapshot=Simulation->GetSnapshot();
        SaveObject->SimulationWorldHours=Snapshot.WorldHours;
        SaveObject->SimulationDayNumber=Snapshot.DayNumber;
        SaveObject->SimulationWeatherState=static_cast<uint8>(Snapshot.Weather);
        SaveObject->SimulationWeatherIntensity=Snapshot.WeatherIntensity;
        Simulation->CaptureBiomeStates(SaveObject->BiomeStates);
        Simulation->CaptureHabitatDisturbanceStates(SaveObject->HabitatDisturbanceStates);
    }
    if(UHKHydrologySubsystem* Hydrology=GetWorld()->GetSubsystem<UHKHydrologySubsystem>())
        Hydrology->CaptureSaveData(SaveObject->HydrologyCells);
    if(UHKForestEcologySubsystem* Ecology=GetWorld()->GetSubsystem<UHKForestEcologySubsystem>())
        Ecology->CaptureSaveData(SaveObject->ForestCells,SaveObject->ForestSimulationYears);
    TArray<AHKWildlifeHabitatRegion*> HabitatActors;
    for(TActorIterator<AHKWildlifeHabitatRegion> It(GetWorld());It;++It)HabitatActors.Add(*It);
    HabitatActors.Sort([](const AHKWildlifeHabitatRegion* A,const AHKWildlifeHabitatRegion* B)
    {
        if(!A)return false;
        if(!B)return true;
        return A->GetFName().ToString()<B->GetFName().ToString();
    });
    for(int32 Index=0;Index<HabitatActors.Num()&&Index<256;++Index)
    {
        AHKWildlifeHabitatRegion* Region=HabitatActors[Index];if(!IsValid(Region))continue;
        FHKHabitatRegionSaveData& RegionSave=SaveObject->HabitatRegions.AddDefaulted_GetRef();
        RegionSave.PersistentRegionId=Region->GetPersistentRegionId();
        RegionSave.ActorName=Region->GetFName();
        RegionSave.HumanDisturbance=Region->GetHumanDisturbance();
    }

    const bool bSaved = UGameplayStatics::SaveGameToSlot(SaveObject, SlotName, UserIndex);
    if (!bSaved) UE_LOG(LogTemp, Error, TEXT("HK Save: failed to write slot '%s'."), *SlotName);
    return bSaved;
}

bool UHKSaveSubsystem::LoadCheckpoint(const FString& SlotName, int32 UserIndex)
{
    if (!IsValidSlotName(SlotName) || !GetWorld()
        || !UGameplayStatics::DoesSaveGameExist(SlotName, UserIndex)) return false;

    UHKWorldSaveGame* SaveObject = Cast<UHKWorldSaveGame>(
        UGameplayStatics::LoadGameFromSlot(SlotName, UserIndex));
    if (!SaveObject || (SaveObject->SaveVersion != 1 && SaveObject->SaveVersion != 2 && SaveObject->SaveVersion != 3 && SaveObject->SaveVersion != 4))
    {
        UE_LOG(LogTemp, Error, TEXT("HK Save: missing or unsupported save version in '%s'."), *SlotName);
        return false;
    }

    APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
    AHKCharacter* Character = PC ? Cast<AHKCharacter>(PC->GetPawn()) : nullptr;
    if (!Character) return false;

    Character->SetActorTransform(SaveObject->PlayerTransform, false, nullptr, ETeleportType::TeleportPhysics);
    if (UHKHealthComponent* Health = Character->GetHealthComponent())
        Health->SetHealth(SaveObject->PlayerHealth);
    if (UHKInventoryComponent* Inventory = Character->GetInventory())
        Inventory->ReplaceItems(SaveObject->InventoryItems);

    if (UGameInstance* GameInstance = GetGameInstance())
    {
        if (UHKQuestSubsystem* Quests = GameInstance->GetSubsystem<UHKQuestSubsystem>())
        {
            Quests->RestoreProgress(SaveObject->QuestProgress);
        }
    }

    if (SaveObject->WeatherState <= static_cast<uint8>(EHKWeather::Storm))
    {
        for (TActorIterator<AHKWorldDirector> It(GetWorld()); It; ++It)
        {
            It->SetTimeOfDay(SaveObject->WorldTimeOfDay);
            It->SetWeather(static_cast<EHKWeather>(SaveObject->WeatherState));
            break;
        }
    }
    if(SaveObject->SaveVersion>=3)
    {
        if(UHKWorldSimulationSubsystem* Simulation=GetWorld()->GetSubsystem<UHKWorldSimulationSubsystem>())
        {
            Simulation->SetWorldTime(SaveObject->SimulationWorldHours,SaveObject->SimulationDayNumber);
            if(SaveObject->SimulationWeatherState<=static_cast<uint8>(EHKWeatherState::SupernaturalFog))
                Simulation->SetWeather(static_cast<EHKWeatherState>(SaveObject->SimulationWeatherState),SaveObject->SimulationWeatherIntensity);
            Simulation->RestoreBiomeStates(SaveObject->BiomeStates);
            if (SaveObject->SaveVersion >= 4) Simulation->RestoreHabitatDisturbanceStates(SaveObject->HabitatDisturbanceStates);
        }
        if(UHKHydrologySubsystem* Hydrology=GetWorld()->GetSubsystem<UHKHydrologySubsystem>())
            Hydrology->RestoreSaveData(SaveObject->HydrologyCells);
        if(UHKForestEcologySubsystem* Ecology=GetWorld()->GetSubsystem<UHKForestEcologySubsystem>())
            Ecology->RestoreSaveData(SaveObject->ForestCells,SaveObject->ForestSimulationYears);
        TMap<FName,float> SavedDisturbance;
        const int32 HabitatRestoreLimit=FMath::Min(SaveObject->HabitatRegions.Num(),256);
        for(int32 Index=0;Index<HabitatRestoreLimit;++Index)
        {
            const FHKHabitatRegionSaveData& RegionSave=SaveObject->HabitatRegions[Index];
            if(!RegionSave.ActorName.IsNone())SavedDisturbance.Add(RegionSave.ActorName,FMath::Clamp(RegionSave.HumanDisturbance,0.0f,1.0f));
        }
        UHKWorldSimulationSubsystem* HabitatSimulation = GetWorld()->GetSubsystem<UHKWorldSimulationSubsystem>();
        for (TActorIterator<AHKWildlifeHabitatRegion> It(GetWorld()); It; ++It)
        {
            AHKWildlifeHabitatRegion* Region = *It; if (!IsValid(Region)) continue;
            if (SaveObject->SaveVersion >= 4 && Region->GetPersistentRegionId().IsValid())
            { float CurrentValue = Region->GetHumanDisturbance(); if (HabitatSimulation) HabitatSimulation->RegisterHabitatRegion(Region->GetPersistentRegionId(), CurrentValue); Region->RestoreHumanDisturbance(CurrentValue); }
            else if (const float* LegacyValue = SavedDisturbance.Find(Region->GetFName())) Region->RestoreHumanDisturbance(*LegacyValue);
        }
    }
    return true;
}
