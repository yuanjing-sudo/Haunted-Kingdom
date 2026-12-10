#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "HKThreatMemoryComponent.h"
#include "HKEnemyCharacter.generated.h"
class UHKHearingComponent;
class UHKThreatMemoryComponent;
class UAnimMontage;

UENUM(BlueprintType)
enum class EHKEnemyArchetype : uint8 { Stalker, Guardian, Scout, Brute, Warden };

UCLASS(Blueprintable)
class HAUNTEDKINGDOM_API AHKEnemyCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    AHKEnemyCharacter();
    virtual void BeginPlay() override;
    UFUNCTION(BlueprintPure, Category="Enemy|Components") UHKHearingComponent* GetHearingSensor() const { return HearingSensor; }
    UFUNCTION(BlueprintPure, Category="Enemy|Components") UHKThreatMemoryComponent* GetThreatMemory() const { return ThreatMemory; }
    UFUNCTION(BlueprintPure, Category="Enemy|State") EHKEnemyArchetype GetArchetype() const { return Archetype; }
    UFUNCTION(BlueprintCallable, Category="Enemy|State") void SetInvestigating(bool bValue);
    UFUNCTION(BlueprintCallable, Category="Enemy|Movement") void SetMovementProfile(float Walk, float Pursuit, float Search);
    UFUNCTION(BlueprintCallable, Category="Enemy|Movement") void SetAlertMovement(bool bAlert);
    UFUNCTION(BlueprintCallable, Category="Enemy|Combat") void SetAttackReady(bool bReady);
    UFUNCTION(BlueprintPure, Category="Enemy|Combat") bool IsAttackReady() const { return bAttackReady; }
    UFUNCTION(BlueprintCallable, Category="Enemy|Combat") void NotifyAttackStarted();
    UFUNCTION(BlueprintCallable, Category="Enemy|Combat") void NotifyAttackFinished();
    UFUNCTION(BlueprintImplementableEvent, Category="Enemy|Animation") void OnEnemyAlertChanged(bool bAlert);
    UFUNCTION(BlueprintImplementableEvent, Category="Enemy|Animation") void OnEnemyAttackRequested(AActor* Target);
protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Enemy|Perception") TObjectPtr<UHKHearingComponent> HearingSensor;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Enemy|Perception") TObjectPtr<UHKThreatMemoryComponent> ThreatMemory;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Enemy|Identity") EHKEnemyArchetype Archetype = EHKEnemyArchetype::Stalker;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Enemy|Movement", meta=(ClampMin="0")) float PatrolSpeed = 230.0f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Enemy|Movement", meta=(ClampMin="0")) float PursuitSpeed = 470.0f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Enemy|Movement", meta=(ClampMin="0")) float SearchSpeed = 310.0f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Enemy|Combat") float AttackCooldown = 1.8f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Enemy|Combat") float AttackRange = 180.0f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Enemy|Perception") float VisionRange = 1800.0f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Enemy|Perception", meta=(ClampMin="0", ClampMax="180")) float VisionHalfAngle = 58.0f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Enemy|Perception") float PeripheralVisionRange = 650.0f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Enemy|Perception") float VisualEvidenceGain = 0.42f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Enemy|Perception") TEnumAsByte<ECollisionChannel> VisionTraceChannel = ECC_Visibility;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Enemy|Behaviour") bool bCanInvestigate = true;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Enemy|Behaviour") bool bCanPursue = true;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Enemy|Behaviour") bool bCanCallForHelp = true;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Enemy|Behaviour") float CallForHelpRadius = 1600.0f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Enemy|Behaviour") float PreferredEngagementDistance = 145.0f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Enemy|Behaviour") float DisengageDistance = 2400.0f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Enemy|Animation") TObjectPtr<UAnimMontage> AttackMontage;
private:
    bool bInvestigating = false;
    bool bAlert = false;
    bool bAttackReady = true;
    FTimerHandle AttackCooldownTimer;
    UFUNCTION() void HandleThreatStateChanged(AActor* Suspect, EHKThreatState NewState, FVector LastKnownLocation);
    void BroadcastAlertToNearbyEnemies(AActor* Suspect);
};
