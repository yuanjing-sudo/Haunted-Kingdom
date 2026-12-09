#include "HKSaveSubsystem.h"

#include "HKCharacter.h"
#include "HKHealthComponent.h"
#include "HKInventoryComponent.h"
#include "HKWorldDirector.h"
#include "HKWorldSaveGame.h"
#include "HKQuestSubsystem.h"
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

    SaveObject->SaveVersion = 2;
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
    if (!SaveObject || (SaveObject->SaveVersion != 1 && SaveObject->SaveVersion != 2))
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
    return true;
}
