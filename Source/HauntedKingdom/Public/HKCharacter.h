#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "HKCharacter.generated.h"
class UCameraComponent;
class USpringArmComponent;
class UHKInventoryComponent;
class UHKHealthComponent;
class UHKPlayerStealthComponent;

UCLASS()
class HAUNTEDKINGDOM_API AHKCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    AHKCharacter();
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
    UFUNCTION(BlueprintPure, Category="Inventory") UHKInventoryComponent* GetInventory() const { return Inventory; }
    UFUNCTION(BlueprintPure, Category="Health") UHKHealthComponent* GetHealthComponent() const { return Health; }
    UFUNCTION(BlueprintPure, Category="Stealth") UHKPlayerStealthComponent* GetStealthComponent() const { return Stealth; }
protected:
    virtual void BeginPlay() override;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Camera") TObjectPtr<USpringArmComponent> CameraBoom;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Camera") TObjectPtr<UCameraComponent> FollowCamera;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Inventory") TObjectPtr<UHKInventoryComponent> Inventory;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Health") TObjectPtr<UHKHealthComponent> Health;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Stealth") TObjectPtr<UHKPlayerStealthComponent> Stealth;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Movement", meta=(ClampMin="1")) float WalkSpeed = 360.0f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Movement", meta=(ClampMin="1")) float SprintSpeed = 620.0f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Movement", meta=(ClampMin="1")) float CrouchSpeed = 165.0f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Interaction") float InteractionDistance = 350.0f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Interaction") float InteractionRadius = 12.0f;
private:
    void MoveForward(float Value);
    void MoveRight(float Value);
    void StartSprint();
    void StopSprint();
    void StartCrouch();
    void StopCrouch();
    void TryInteract();
    bool bSprintRequested = false;
};