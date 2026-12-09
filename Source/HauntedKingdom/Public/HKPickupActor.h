#pragma once
#include "CoreMinimal.h"
#include "HKInteractableActor.h"
#include "HKPickupActor.generated.h"
class UStaticMeshComponent;
UCLASS()
class HAUNTEDKINGDOM_API AHKPickupActor:public AHKInteractableActor
{
 GENERATED_BODY()
public: AHKPickupActor(); virtual void Interact_Implementation(AActor* InteractingActor)override;
protected:
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Pickup") TObjectPtr<UStaticMeshComponent> Mesh;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Pickup") FName ItemId="AncientCoin";
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Pickup",meta=(ClampMin="1")) int32 Amount=1;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Pickup") bool bDestroyOnPickup=true;
};