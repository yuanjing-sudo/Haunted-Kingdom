#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HKQuestTriggerActor.generated.h"

class UBoxComponent;
class UPrimitiveComponent;

/** Box trigger that reports one quest objective when the player enters its volume. */
UCLASS()
class HAUNTEDKINGDOM_API AHKQuestTriggerActor : public AActor
{
    GENERATED_BODY()
public:
    AHKQuestTriggerActor();

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Quest Trigger")
    TObjectPtr<UBoxComponent> TriggerVolume;

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Quest Trigger")
    FName QuestId = NAME_None;

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Quest Trigger")
    FName ObjectiveId = NAME_None;

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Quest Trigger", meta=(ClampMin="1"))
    int32 ProgressAmount = 1;

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Quest Trigger")
    bool bOneShot = true;

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Quest Trigger", meta=(EditCondition="bOneShot"))
    bool bDestroyAfterTrigger = false;

private:
    UFUNCTION()
    void HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
        const FHitResult& SweepResult);

    bool bHasTriggered = false;
};
