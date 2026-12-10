#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HKBatCreature.generated.h"

class USceneComponent;
class USkeletalMeshComponent;
class USphereComponent;
class UAnimationAsset;
class USkeletalMesh;

UENUM(BlueprintType)
enum class EHKBatState : uint8
{
    Hanging, Perched, TakingOff, Flying, Landing
};

/** Blueprint-configurable bat with authored skeletal animation clips and simple steering. */
UCLASS(Blueprintable)
class HAUNTEDKINGDOM_API AHKBatCreature : public AActor
{
    GENERATED_BODY()
public:
    AHKBatCreature();
    UFUNCTION(BlueprintCallable, Category="Haunted Kingdom|Bats")
    void HangFrom(USceneComponent* Support, FVector WorldLocation, FRotator WorldRotation);
    UFUNCTION(BlueprintCallable, Category="Haunted Kingdom|Bats")
    void PerchAt(USceneComponent* Support, FVector WorldLocation, FRotator WorldRotation);
    UFUNCTION(BlueprintCallable, Category="Haunted Kingdom|Bats")
    void TakeOffTo(FVector Destination);
    UFUNCTION(BlueprintCallable,Category="Haunted Kingdom|Bats")
    void ConfigureAppearance(USkeletalMesh* Mesh,UAnimationAsset* Hanging,UAnimationAsset* Perched,
        UAnimationAsset* Takeoff,UAnimationAsset* Flying,UAnimationAsset* Landing,UAnimationAsset* Grooming);
    UFUNCTION(BlueprintPure, Category="Haunted Kingdom|Bats")
    EHKBatState GetBatState() const { return State; }
protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Bat") TObjectPtr<USceneComponent> SceneRoot;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Bat") TObjectPtr<USphereComponent> FlightCollision;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Bat") TObjectPtr<USkeletalMeshComponent> BatMesh;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bat|Animation") TObjectPtr<UAnimationAsset> HangIdle;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bat|Animation") TObjectPtr<UAnimationAsset> PerchIdle;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bat|Animation") TObjectPtr<UAnimationAsset> TakeOff;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bat|Animation") TObjectPtr<UAnimationAsset> FlyLoop;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bat|Animation") TObjectPtr<UAnimationAsset> Land;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bat|Animation") TObjectPtr<UAnimationAsset> Groom;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bat|Roost") FRotator HangingRotationOffset = FRotator(180,0,0);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bat|Flight", meta=(ClampMin="1")) float CruiseSpeed = 620.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bat|Flight", meta=(ClampMin="1")) float Acceleration = 1100.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bat|Flight", meta=(ClampMin="0")) float TurnRate = 4.5f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bat|Flight", meta=(ClampMin="0",ClampMax="45")) float MaximumBankAngle = 24.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bat|Flight", meta=(ClampMin="0",ClampMax="100")) float FlightBobAmplitudeCm = 13.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bat|Flight", meta=(ClampMin="0.1",ClampMax="8")) float FlightBobFrequencyHz = 1.7f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bat|Flight", meta=(ClampMin="0",ClampMax="0.5")) float IndividualSpeedVariation = 0.16f;
private:
    EHKBatState State = EHKBatState::Perched;
    TWeakObjectPtr<USceneComponent> RoostSupport;
    FVector Destination = FVector::ZeroVector;
    FVector Velocity = FVector::ZeroVector;
    float StateTime = 0.0f;
    float IndividualSpeedScale = 1.0f;
    float FlightPhaseOffset = 0.0f;
    float PreviousBobOffset = 0.0f;
    FRandomStream AnimationRandom;
    FTimerHandle GroomTimer;
    void SetState(EHKBatState NewState);
    void Play(UAnimationAsset* Asset, bool bLoop);
    void UpdateFlight(float DeltaSeconds);
    void ScheduleGroom();
    void GroomOnce();
};