#pragma once
#include "CoreMinimal.h"
#include "HKInteractableActor.h"
#include "HKCheckpointActor.generated.h"
class UStaticMeshComponent;

/** World checkpoint that persists player, inventory, health, quest and world state. */
UCLASS(Blueprintable)
class HAUNTEDKINGDOM_API AHKCheckpointActor : public AHKInteractableActor
{
    GENERATED_BODY()
public:
    AHKCheckpointActor();
    virtual void Interact_Implementation(AActor* InteractingActor) override;
    virtual FText GetInteractionPrompt_Implementation() const override;
protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Checkpoint")
    TObjectPtr<UStaticMeshComponent> CheckpointMesh;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Checkpoint")
    FString SaveSlot = TEXT("HauntedKingdom_Auto");
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Checkpoint")
    bool bSaveOnlyOnce = false;
private:
    bool bHasSaved = false;
};