#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HKPlayerStealthComponent.generated.h"
class UHKNoiseEmitterComponent;

USTRUCT(BlueprintType)
struct FHKStealthSignature
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) float VisualSignature=1.0f;
    UPROPERTY(BlueprintReadOnly) float AcousticSignature=1.0f;
    UPROPERTY(BlueprintReadOnly) float CoverFactor=0.0f;
    UPROPERTY(BlueprintReadOnly) float LightExposure=1.0f;
    UPROPERTY(BlueprintReadOnly) bool bCrouched=false;
    UPROPERTY(BlueprintReadOnly) bool bMoving=false;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHKStealthSignatureChanged,FHKStealthSignature,Signature);

/** Computes a gameplay stealth signature. Lighting and cover are supplied by level/character presentation logic. */
UCLASS(ClassGroup=(HauntedKingdom),meta=(BlueprintSpawnableComponent))
class HAUNTEDKINGDOM_API UHKPlayerStealthComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UHKPlayerStealthComponent();
    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime,ELevelTick TickType,FActorComponentTickFunction* ThisTickFunction) override;
    UPROPERTY(BlueprintAssignable,Category="Stealth") FHKStealthSignatureChanged OnSignatureChanged;
    UFUNCTION(BlueprintCallable,Category="Stealth") void SetCoverFactor(float Value);
    UFUNCTION(BlueprintCallable,Category="Stealth") void SetLightExposure(float Value);
    UFUNCTION(BlueprintCallable,Category="Stealth") void SetDisguiseModifier(float Value);
    UFUNCTION(BlueprintCallable,Category="Stealth") void SetStealthEnabled(bool bEnabled);
    UFUNCTION(BlueprintPure,Category="Stealth") FHKStealthSignature GetSignature() const { return Signature; }
    UFUNCTION(BlueprintPure,Category="Stealth") float GetVisualDetectability() const { return Signature.VisualSignature; }
    UFUNCTION(BlueprintPure,Category="Stealth") float GetAcousticDetectability() const { return Signature.AcousticSignature; }
protected:
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Stealth|Movement",meta=(ClampMin="0",ClampMax="1")) float CrouchVisualMultiplier=0.58f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Stealth|Movement",meta=(ClampMin="0",ClampMax="1")) float CrouchNoiseMultiplier=0.62f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Stealth|Movement",meta=(ClampMin="0",ClampMax="1")) float SprintVisualMultiplier=1.35f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Stealth|Movement",meta=(ClampMin="0",ClampMax="1")) float SprintNoiseMultiplier=1.7f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Stealth|Movement",meta=(ClampMin="0")) float MovementSpeedThreshold=12.0f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Stealth|Noise",meta=(ClampMin="0")) float NoiseSignatureScale=0.45f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Stealth|Update",meta=(ClampMin="0.02")) float UpdateInterval=0.12f;
private:
    UPROPERTY() FHKStealthSignature Signature;
    TWeakObjectPtr<UHKNoiseEmitterComponent> NoiseEmitter;
    float CoverFactor=0.0f;
    float LightExposure=1.0f;
    float DisguiseModifier=1.0f;
    float UpdateAccumulator=0.0f;
    bool bEnabled=true;
    void RecalculateSignature();
};
