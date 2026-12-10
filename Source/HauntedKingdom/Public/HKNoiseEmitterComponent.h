#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HKNoiseSubsystem.h"
#include "HKNoiseEmitterComponent.generated.h"

/** Converts movement and explicit gameplay actions into sound stimuli for AI. */
UCLASS(ClassGroup=(HauntedKingdom),meta=(BlueprintSpawnableComponent))
class HAUNTEDKINGDOM_API UHKNoiseEmitterComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UHKNoiseEmitterComponent();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void TickComponent(float DeltaTime,ELevelTick TickType,FActorComponentTickFunction* ThisTickFunction) override;

    UFUNCTION(BlueprintCallable,Category="AI|Noise")
    void EmitNoise(float Loudness,float Radius,EHKNoiseKind Kind,FName Tag=NAME_None);

    UFUNCTION(BlueprintCallable,Category="AI|Noise")
    void SetMovementNoiseEnabled(bool bEnabled) { bMovementNoiseEnabled=bEnabled; }

protected:
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AI|Noise",meta=(ClampMin="0.05"))
    float FootstepInterval=0.48f;

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AI|Noise",meta=(ClampMin="0"))
    float WalkingRadius=650.0f;

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AI|Noise",meta=(ClampMin="0"))
    float SprintRadius=1350.0f;

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AI|Noise",meta=(ClampMin="0"))
    float WalkingLoudness=0.42f;

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AI|Noise",meta=(ClampMin="0"))
    float SprintLoudness=0.9f;

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AI|Noise",meta=(ClampMin="0"))
    float MinimumMovementSpeed=90.0f;

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AI|Noise")
    bool bMovementNoiseEnabled=true;

private:
    float StepAccumulator=0.0f;
    TWeakObjectPtr<UHKNoiseSubsystem> NoiseSubsystem;
    void EmitMovementStep(float Speed);
};
