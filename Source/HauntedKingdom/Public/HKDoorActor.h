#pragma once
#include "CoreMinimal.h"
#include "HKInteractableActor.h"
#include "HKDoorActor.generated.h"
class UStaticMeshComponent;
UCLASS()
class HAUNTEDKINGDOM_API AHKDoorActor:public AHKInteractableActor
{
 GENERATED_BODY()
public: AHKDoorActor(); virtual void Tick(float DeltaSeconds)override; virtual void Interact_Implementation(AActor* InteractingActor)override;
protected:
 virtual void BeginPlay()override;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Door") TObjectPtr<USceneComponent> Hinge;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Door") TObjectPtr<UStaticMeshComponent> DoorMesh;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Door") float OpenYaw=105.0f;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Door") float MotionSpeed=2.4f;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Door") bool bLocked=false;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Door") FName KeyItemId="CastleKey";
private: float ClosedYaw=0.0f,TargetYaw=0.0f; bool bIsOpen=false;
};