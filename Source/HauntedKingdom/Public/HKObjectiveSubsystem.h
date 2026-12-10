#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "HKObjectiveSubsystem.generated.h"
UENUM(BlueprintType)
enum class EHKObjectiveStatus : uint8 { Inactive, Active, Completed, Failed };
USTRUCT(BlueprintType)
struct FHKObjectiveState
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) FName ObjectiveId=NAME_None;
    UPROPERTY(BlueprintReadOnly) FText Description;
    UPROPERTY(BlueprintReadOnly) int32 CurrentProgress=0;
    UPROPERTY(BlueprintReadOnly) int32 RequiredProgress=1;
    UPROPERTY(BlueprintReadOnly) EHKObjectiveStatus Status=EHKObjectiveStatus::Inactive;
};
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHKObjectiveChanged,FHKObjectiveState,Objective);
UCLASS()
class HAUNTEDKINGDOM_API UHKObjectiveSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintAssignable,Category="Objectives") FHKObjectiveChanged OnObjectiveChanged;
    UFUNCTION(BlueprintCallable,Category="Objectives") bool RegisterObjective(FName Id,FText Description,int32 RequiredProgress=1,bool bActivate=false);
    UFUNCTION(BlueprintCallable,Category="Objectives") bool ActivateObjective(FName Id);
    UFUNCTION(BlueprintCallable,Category="Objectives") bool AddProgress(FName Id,int32 Amount=1);
    UFUNCTION(BlueprintCallable,Category="Objectives") bool CompleteObjective(FName Id);
    UFUNCTION(BlueprintCallable,Category="Objectives") bool FailObjective(FName Id);
    UFUNCTION(BlueprintCallable,Category="Objectives") void ResetObjectives();
    UFUNCTION(BlueprintPure,Category="Objectives") bool GetObjective(FName Id,FHKObjectiveState& OutState) const;
    UFUNCTION(BlueprintPure,Category="Objectives") TArray<FHKObjectiveState> GetActiveObjectives() const;
private:
    UPROPERTY() TMap<FName,FHKObjectiveState> Objectives;
    void Broadcast(FHKObjectiveState& State);
};
