#include "HKObjectiveSubsystem.h"
bool UHKObjectiveSubsystem::RegisterObjective(FName Id,FText Description,int32 RequiredProgress,bool bActivate)
{
    if (Id.IsNone()||RequiredProgress<1) return false;
    FHKObjectiveState State; State.ObjectiveId=Id; State.Description=Description; State.RequiredProgress=RequiredProgress;
    State.Status=bActivate?EHKObjectiveStatus::Active:EHKObjectiveStatus::Inactive;
    Objectives.Add(Id,State); Broadcast(Objectives.FindChecked(Id)); return true;
}
bool UHKObjectiveSubsystem::ActivateObjective(FName Id)
{
    FHKObjectiveState* State=Objectives.Find(Id); if (!State||State->Status==EHKObjectiveStatus::Completed||State->Status==EHKObjectiveStatus::Failed) return false;
    State->Status=EHKObjectiveStatus::Active; Broadcast(*State); return true;
}
bool UHKObjectiveSubsystem::AddProgress(FName Id,int32 Amount)
{
    FHKObjectiveState* State=Objectives.Find(Id); if (!State||State->Status!=EHKObjectiveStatus::Active||Amount<=0) return false;
    State->CurrentProgress=FMath::Min(State->RequiredProgress,State->CurrentProgress+Amount);
    if (State->CurrentProgress>=State->RequiredProgress) State->Status=EHKObjectiveStatus::Completed;
    Broadcast(*State); return true;
}
bool UHKObjectiveSubsystem::CompleteObjective(FName Id)
{
    FHKObjectiveState* State=Objectives.Find(Id); if (!State||State->Status==EHKObjectiveStatus::Failed) return false;
    State->CurrentProgress=State->RequiredProgress; State->Status=EHKObjectiveStatus::Completed; Broadcast(*State); return true;
}
bool UHKObjectiveSubsystem::FailObjective(FName Id)
{
    FHKObjectiveState* State=Objectives.Find(Id); if (!State||State->Status==EHKObjectiveStatus::Completed) return false;
    State->Status=EHKObjectiveStatus::Failed; Broadcast(*State); return true;
}
void UHKObjectiveSubsystem::ResetObjectives()
{
    for (TPair<FName,FHKObjectiveState>& Pair:Objectives) { Pair.Value.CurrentProgress=0; Pair.Value.Status=EHKObjectiveStatus::Inactive; Broadcast(Pair.Value); }
}
bool UHKObjectiveSubsystem::GetObjective(FName Id,FHKObjectiveState& OutState) const
{
    const FHKObjectiveState* State=Objectives.Find(Id); if (!State) return false; OutState=*State; return true;
}
TArray<FHKObjectiveState> UHKObjectiveSubsystem::GetActiveObjectives() const
{
    TArray<FHKObjectiveState> Result; for (const auto& Pair:Objectives) if (Pair.Value.Status==EHKObjectiveStatus::Active) Result.Add(Pair.Value); return Result;
}
void UHKObjectiveSubsystem::Broadcast(FHKObjectiveState& State) { OnObjectiveChanged.Broadcast(State); }
