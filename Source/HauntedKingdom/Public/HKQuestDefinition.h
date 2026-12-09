#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "HKQuestDefinition.generated.h"

USTRUCT(BlueprintType)
struct FHKQuestObjectiveDefinition
{
    GENERATED_BODY()

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Quest")
    FName ObjectiveId = NAME_None;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Quest")
    FText Description;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Quest", meta=(ClampMin="1"))
    int32 RequiredCount = 1;
};

/** Authored quest data. Runtime progress is stored separately by UHKQuestSubsystem. */
UCLASS(BlueprintType)
class HAUNTEDKINGDOM_API UHKQuestDefinition : public UPrimaryDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Quest")
    FName QuestId = NAME_None;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Quest")
    FText Title;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Quest", meta=(MultiLine=true))
    FText Description;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Quest")
    TArray<FHKQuestObjectiveDefinition> Objectives;
};
