#pragma once
#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "HKInteractableInterface.generated.h"
UINTERFACE(BlueprintType)
class HAUNTEDKINGDOM_API UHKInteractableInterface : public UInterface
{
    GENERATED_BODY()
};
class HAUNTEDKINGDOM_API IHKInteractableInterface
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintNativeEvent,BlueprintCallable,Category="Interaction") bool CanInteract(AActor* InteractingActor) const;
    UFUNCTION(BlueprintNativeEvent,BlueprintCallable,Category="Interaction") FText GetInteractionPrompt(AActor* InteractingActor) const;
    UFUNCTION(BlueprintNativeEvent,BlueprintCallable,Category="Interaction") void Interact(AActor* InteractingActor);
};
