#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HKSequencePuzzleActor.generated.h"
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHKPuzzleProgress,int32,CorrectInputs);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FHKPuzzleSolved);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FHKPuzzleFailed);

/** Reusable symbol/lever/rune sequence puzzle with Blueprint-driven presentation. */
UCLASS(Blueprintable)
class HAUNTEDKINGDOM_API AHKSequencePuzzleActor : public AActor
{
    GENERATED_BODY()
public:
    AHKSequencePuzzleActor();
    UFUNCTION(BlueprintCallable,Category="Puzzle") bool SubmitInput(FName Symbol,AActor* InstigatorActor);
    UFUNCTION(BlueprintCallable,Category="Puzzle") void ResetPuzzle();
    UFUNCTION(BlueprintCallable,Category="Puzzle") void SetPuzzleEnabled(bool bEnabled);
    UFUNCTION(BlueprintPure,Category="Puzzle") bool IsSolved() const { return bSolved; }
    UFUNCTION(BlueprintPure,Category="Puzzle") int32 GetProgress() const { return CurrentIndex; }
    UPROPERTY(BlueprintAssignable,Category="Puzzle") FHKPuzzleProgress OnProgressChanged;
    UPROPERTY(BlueprintAssignable,Category="Puzzle") FHKPuzzleSolved OnPuzzleSolved;
    UPROPERTY(BlueprintAssignable,Category="Puzzle") FHKPuzzleFailed OnPuzzleFailed;
    UFUNCTION(BlueprintImplementableEvent,Category="Puzzle") void OnPuzzleInputAccepted(FName Symbol,int32 NewProgress);
    UFUNCTION(BlueprintImplementableEvent,Category="Puzzle") void OnPuzzleInputRejected(FName Symbol);
    UFUNCTION(BlueprintImplementableEvent,Category="Puzzle") void OnPuzzleCompletionPresentation();
protected:
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Puzzle|Sequence") TArray<FName> RequiredSequence;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Puzzle|Access") FName RequiredActorTag=NAME_None;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Puzzle|Rules") bool bResetOnWrongInput=true;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Puzzle|Rules") bool bAllowRetryAfterSolved=false;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Puzzle|Rules",meta=(ClampMin="0")) float FailureResetDelay=1.25f;
private:
    int32 CurrentIndex=0;
    bool bSolved=false;
    bool bEnabled=true;
    FTimerHandle ResetTimer;
    bool HasAccess(AActor* InstigatorActor) const;
};
