#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "HKCharacter.generated.h"
class UCameraComponent; class USpringArmComponent; class UHKInventoryComponent;
UCLASS()
class HAUNTEDKINGDOM_API AHKCharacter:public ACharacter
{
 GENERATED_BODY()
public:
 AHKCharacter(); virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)override;
 UFUNCTION(BlueprintPure,Category="Inventory") UHKInventoryComponent* GetInventory()const{return Inventory;}
protected:
 virtual void BeginPlay()override;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Camera") TObjectPtr<USpringArmComponent> CameraBoom;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Camera") TObjectPtr<UCameraComponent> FollowCamera;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Inventory") TObjectPtr<UHKInventoryComponent> Inventory;
 UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="Movement") float WalkSpeed=360.0f;
 UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="Movement") float SprintSpeed=620.0f;
 UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="Interaction") float InteractionDistance=350.0f;
 UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="Interaction") float InteractionRadius=12.0f;
private:
 void MoveForward(float Value); void MoveRight(float Value); void StartSprint(); void StopSprint(); void TryInteract();
};