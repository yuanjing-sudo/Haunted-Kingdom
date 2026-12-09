#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HKInteractable.h"
#include "HKInteractableActor.generated.h"

UCLASS(Abstract)
class HAUNTEDKINGDOM_API AHKInteractableActor : public AActor, public IHKInteractable
{
    GENERATED_BODY()

public:
    AHKInteractableActor();

    virtual void Interact_Implementation(AActor* InteractingActor) override;
    virtual FText GetInteractionPrompt_Implementation() const override;

protected:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction")
    FText InteractionPrompt;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
    TObjectPtr<USceneComponent> SceneRoot;
};