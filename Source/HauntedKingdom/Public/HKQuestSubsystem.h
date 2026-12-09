#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "HKQuestDefinition.h"
#include "HKQuestSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHKQuestChanged, FName, QuestId);

USTRUCT(BlueprintType)
struct FHKQuestProgressRecord
{
    GENERATED_BODY()

    UPROPERTY(SaveGame, BlueprintReadOnly, Category="Quest")
    TMap<FName, int32> ObjectiveCounts;

    UPROPERTY(SaveGame, BlueprintReadOnly, Category="Quest")
    bool bStarted = false;

    UPROPERTY(SaveGame, BlueprintReadOnly, Category="Quest")
    bool bCompleted = false;
};

/** Data-driven quest progress and event surface for UI, triggers and checkpoints. */
UCLASS()
class HAUNTEDKINGDOM_API UHKQuestSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="Haunted Kingdom|Quest")
    bool StartQuest(UHKQuestDefinition* Definition);

    UFUNCTION(BlueprintCallable, Category="Haunted Kingdom|Quest")
    bool AddObjectiveProgress(FName QuestId, FName ObjectiveId, int32 Amount = 1);

    UFUNCTION(BlueprintPure, Category="Haunted Kingdom|Quest")
    bool IsQuestActive(FName QuestId) const;

    UFUNCTION(BlueprintPure, Category="Haunted Kingdom|Quest")
    bool IsQuestComplete(FName QuestId) const;

    UFUNCTION(BlueprintPure, Category="Haunted Kingdom|Quest")
    int32 GetObjectiveProgress(FName QuestId, FName ObjectiveId) const;

    const TMap<FName, FHKQuestProgressRecord>& GetProgressSnapshot() const { return Progress; }
    void RestoreProgress(const TMap<FName, FHKQuestProgressRecord>& SavedProgress);

    UPROPERTY(BlueprintAssignable, Category="Haunted Kingdom|Quest")
    FHKQuestChanged OnQuestChanged;

private:
    bool HasAllObjectivesCompleted(FName QuestId) const;

    UPROPERTY(Transient)
    TMap<FName, TObjectPtr<UHKQuestDefinition>> Definitions;

    UPROPERTY(Transient)
    TMap<FName, FHKQuestProgressRecord> Progress;
};
