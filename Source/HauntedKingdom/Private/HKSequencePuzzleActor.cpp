#include "HKSequencePuzzleActor.h"
#include "Engine/World.h"
#include "TimerManager.h"
AHKSequencePuzzleActor::AHKSequencePuzzleActor() { PrimaryActorTick.bCanEverTick=false; }
bool AHKSequencePuzzleActor::HasAccess(AActor* InstigatorActor) const
{
    if (RequiredActorTag.IsNone()) return true;
    if (!IsValid(InstigatorActor)) return false;
    if (InstigatorActor->ActorHasTag(RequiredActorTag)) return true;
    for (const FName& Tag:InstigatorActor->Tags) if (Tag==RequiredActorTag) return true;
    return false;
}
bool AHKSequencePuzzleActor::SubmitInput(FName Symbol,AActor* InstigatorActor)
{
    if (!bEnabled||bSolved||RequiredSequence.Num()==0||Symbol.IsNone()||!HasAccess(InstigatorActor)) return false;
    if (RequiredSequence.IsValidIndex(CurrentIndex)&&RequiredSequence[CurrentIndex]==Symbol)
    {
        ++CurrentIndex; OnPuzzleInputAccepted(Symbol,CurrentIndex); OnProgressChanged.Broadcast(CurrentIndex);
        if (CurrentIndex>=RequiredSequence.Num())
        {
            bSolved=true; OnPuzzleSolved.Broadcast(); OnPuzzleCompletionPresentation(); return true;
        }
        return true;
    }
    OnPuzzleInputRejected(Symbol); OnPuzzleFailed.Broadcast();
    if (bResetOnWrongInput)
    {
        if (UWorld* World=GetWorld())
        {
            World->GetTimerManager().ClearTimer(ResetTimer);
            if (FailureResetDelay<=0.0f) ResetPuzzle();
            else World->GetTimerManager().SetTimer(ResetTimer,this,&AHKSequencePuzzleActor::ResetPuzzle,FailureResetDelay,false);
        }
    }
    return false;
}
void AHKSequencePuzzleActor::ResetPuzzle()
{
    if (bSolved&&!bAllowRetryAfterSolved) return;
    CurrentIndex=0; bSolved=false; OnProgressChanged.Broadcast(CurrentIndex);
}
void AHKSequencePuzzleActor::SetPuzzleEnabled(bool bValue) { bEnabled=bValue; }
