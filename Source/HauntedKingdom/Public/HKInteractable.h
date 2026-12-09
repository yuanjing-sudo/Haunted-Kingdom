#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "HKInteractable.generated.h"

UINTERFACE(BlueprintType)
class HAUNTEDKINGDOM_API UHKInteractable : public UInterface
{
    GENERATED_BODY()
};

class HAUNTEDKINGDOM_API IHKInteractable
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
    void Interact(AActor* InteractingActor);

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
    FText GetInteractionPrompt() const;
};