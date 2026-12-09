#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "HKSaveSubsystem.generated.h"

class UHKWorldSaveGame;

/** Central checkpoint API. Call from UI, checkpoints or quest logic through the Game Instance. */
UCLASS()
class HAUNTEDKINGDOM_API UHKSaveSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="Haunted Kingdom|Save")
    bool SaveCheckpoint(const FString& SlotName = TEXT("HauntedKingdom_Auto"), int32 UserIndex = 0);

    UFUNCTION(BlueprintCallable, Category="Haunted Kingdom|Save")
    bool LoadCheckpoint(const FString& SlotName = TEXT("HauntedKingdom_Auto"), int32 UserIndex = 0);

    UFUNCTION(BlueprintCallable, Category="Haunted Kingdom|Save")
    bool DoesCheckpointExist(const FString& SlotName = TEXT("HauntedKingdom_Auto"), int32 UserIndex = 0) const;

private:
    bool IsValidSlotName(const FString& SlotName) const;
};
