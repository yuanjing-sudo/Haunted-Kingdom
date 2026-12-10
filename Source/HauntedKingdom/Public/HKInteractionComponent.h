#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HKInteractionComponent.generated.h"
class IHKInteractableInterface;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FHKInteractionFocusChanged,AActor*,FocusedActor,FText,Prompt);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHKInteractionExecuted,AActor*,TargetActor);
UCLASS(ClassGroup=(HauntedKingdom),meta=(BlueprintSpawnableComponent))
class HAUNTEDKINGDOM_API UHKInteractionComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UHKInteractionComponent();
    virtual void TickComponent(float DeltaTime,ELevelTick TickType,FActorComponentTickFunction* ThisTickFunction) override;
    UPROPERTY(BlueprintAssignable,Category="Interaction") FHKInteractionFocusChanged OnFocusChanged;
    UPROPERTY(BlueprintAssignable,Category="Interaction") FHKInteractionExecuted OnInteractionExecuted;
    UFUNCTION(BlueprintCallable,Category="Interaction") bool TryInteract();
    UFUNCTION(BlueprintCallable,Category="Interaction") void ClearFocus();
    UFUNCTION(BlueprintPure,Category="Interaction") AActor* GetFocusedActor() const { return FocusedActor.Get(); }
    UFUNCTION(BlueprintPure,Category="Interaction") FText GetFocusedPrompt() const { return FocusedPrompt; }
protected:
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Interaction",meta=(ClampMin="50")) float InteractionDistance=260.0f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Interaction") TEnumAsByte<ECollisionChannel> TraceChannel=ECC_Visibility;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Interaction") FVector TraceOffset=FVector(0,0,0);
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Interaction") bool bTraceFromView=true;
private:
    TWeakObjectPtr<AActor> FocusedActor;
    FText FocusedPrompt;
    void UpdateFocus();
    bool IsInteractable(AActor* Candidate) const;
};
