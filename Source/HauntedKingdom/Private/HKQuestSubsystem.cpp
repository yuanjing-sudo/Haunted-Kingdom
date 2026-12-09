#include "HKQuestSubsystem.h"

bool UHKQuestSubsystem::StartQuest(UHKQuestDefinition* Definition)
{
    if (!Definition || Definition->QuestId.IsNone() || Definition->Objectives.IsEmpty())
    {
        UE_LOG(LogTemp, Warning, TEXT("HK Quest: invalid definition or empty objective list."));
        return false;
    }

    TSet<FName> UniqueIds;
    for (const FHKQuestObjectiveDefinition& Objective : Definition->Objectives)
    {
        if (Objective.ObjectiveId.IsNone() || Objective.RequiredCount < 1 || UniqueIds.Contains(Objective.ObjectiveId))
        {
            UE_LOG(LogTemp, Warning, TEXT("HK Quest: '%s' contains an invalid or duplicate objective."), *Definition->QuestId.ToString());
            return false;
        }
        UniqueIds.Add(Objective.ObjectiveId);
    }

    Definitions.Add(Definition->QuestId, Definition);
    FHKQuestProgressRecord& Record = Progress.FindOrAdd(Definition->QuestId);
    Record.bStarted = true;
    for (const FHKQuestObjectiveDefinition& Objective : Definition->Objectives)
    {
        int32& Count = Record.ObjectiveCounts.FindOrAdd(Objective.ObjectiveId, 0);
        Count = FMath::Clamp(Count, 0, Objective.RequiredCount);
    }
    Record.bCompleted = HasAllObjectivesCompleted(Definition->QuestId);
    OnQuestChanged.Broadcast(Definition->QuestId);
    return true;
}

bool UHKQuestSubsystem::AddObjectiveProgress(FName QuestId, FName ObjectiveId, int32 Amount)
{
    const TObjectPtr<UHKQuestDefinition>* DefinitionPtr = Definitions.Find(QuestId);
    FHKQuestProgressRecord* Record = Progress.Find(QuestId);
    if (!DefinitionPtr || !*DefinitionPtr || !Record || !Record->bStarted || Record->bCompleted || Amount <= 0)
    {
        return false;
    }

    const FHKQuestObjectiveDefinition* Objective = (*DefinitionPtr)->Objectives.FindByPredicate(
        [ObjectiveId](const FHKQuestObjectiveDefinition& Entry) { return Entry.ObjectiveId == ObjectiveId; });
    if (!Objective) return false;

    int32& Current = Record->ObjectiveCounts.FindOrAdd(ObjectiveId, 0);
    Current = (Amount >= Objective->RequiredCount - Current) ? Objective->RequiredCount : Current + Amount;
    Record->bCompleted = HasAllObjectivesCompleted(QuestId);
    OnQuestChanged.Broadcast(QuestId);
    return true;
}

bool UHKQuestSubsystem::IsQuestActive(FName QuestId) const
{
    const FHKQuestProgressRecord* Record = Progress.Find(QuestId);
    return Record && Record->bStarted && !Record->bCompleted;
}

bool UHKQuestSubsystem::IsQuestComplete(FName QuestId) const
{
    const FHKQuestProgressRecord* Record = Progress.Find(QuestId);
    return Record && Record->bCompleted;
}

int32 UHKQuestSubsystem::GetObjectiveProgress(FName QuestId, FName ObjectiveId) const
{
    const FHKQuestProgressRecord* Record = Progress.Find(QuestId);
    if (!Record) return 0;
    const int32* Count = Record->ObjectiveCounts.Find(ObjectiveId);
    return Count ? *Count : 0;
}

bool UHKQuestSubsystem::HasAllObjectivesCompleted(FName QuestId) const
{
    const TObjectPtr<UHKQuestDefinition>* DefinitionPtr = Definitions.Find(QuestId);
    const FHKQuestProgressRecord* Record = Progress.Find(QuestId);
    if (!DefinitionPtr || !*DefinitionPtr || !Record) return false;

    for (const FHKQuestObjectiveDefinition& Objective : (*DefinitionPtr)->Objectives)
    {
        const int32* Count = Record->ObjectiveCounts.Find(Objective.ObjectiveId);
        if (!Count || *Count < Objective.RequiredCount) return false;
    }
    return true;
}

void UHKQuestSubsystem::RestoreProgress(const TMap<FName, FHKQuestProgressRecord>& SavedProgress)
{
    Progress = SavedProgress;
    for (TPair<FName, FHKQuestProgressRecord>& Pair : Progress)
    {
        if (Pair.Key.IsNone())
        {
            Pair.Value.bStarted = false;
            Pair.Value.bCompleted = false;
        }
        else
        {
            Pair.Value.bCompleted = Pair.Value.bCompleted && Pair.Value.bStarted;
        }
    }

    // Definitions may be loaded after the save is restored. StartQuest normalizes their
    // objective counts and recomputes completion when each definition becomes available.
    for (const TPair<FName, TObjectPtr<UHKQuestDefinition>>& Pair : Definitions)
    {
        if (FHKQuestProgressRecord* Record = Progress.Find(Pair.Key))
        {
            for (const FHKQuestObjectiveDefinition& Objective : Pair.Value->Objectives)
            {
                int32& Count = Record->ObjectiveCounts.FindOrAdd(Objective.ObjectiveId, 0);
                Count = FMath::Clamp(Count, 0, Objective.RequiredCount);
            }
            Record->bCompleted = HasAllObjectivesCompleted(Pair.Key);
        }
        OnQuestChanged.Broadcast(Pair.Key);
    }
}
