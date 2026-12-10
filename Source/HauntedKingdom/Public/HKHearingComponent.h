#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HKNoiseSubsystem.h"
#include "HKHearingComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FHKHeardNoise,const FHKNoiseStimulus&,Stimulus,float,PerceivedStrength);

/** Hearing sensor with range falloff, facing preference, and optional wall occlusion. */
UCLASS(ClassGroup=(HauntedKingdom),meta=(BlueprintSpawnableComponent))
class HAUNTEDKINGDOM_API UHKHearingComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UHKHearingComponent();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    UPROPERTY(BlueprintAssignable,Category="AI|Perception")
    FHKHeardNoise OnHeardNoise;

    UFUNCTION(BlueprintCallable,Category="AI|Perception")
    void SetHearingEnabled(bool bEnabled);

    UFUNCTION(BlueprintPure,Category="AI|Perception")
    bool IsHearingEnabled() const { return bHearingEnabled; }

protected:
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AI|Perception",meta=(ClampMin="0"))
    float HearingRange=1800.0f;

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AI|Perception",meta=(ClampMin="0",ClampMax="1"))
    float MinimumPerceivedStrength=0.12f;

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AI|Perception",meta=(ClampMin="0",ClampMax="1"))
    float RearArcMultiplier=0.7f;

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AI|Perception")
    bool bUseOcclusionTrace=true;

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AI|Perception")
    bool bIgnoreInstigatorOwner=true;

private:
    bool bHearingEnabled=true;
    TWeakObjectPtr<UHKNoiseSubsystem> NoiseSubsystem;
    void HandleNoise(const FHKNoiseStimulus& Stimulus);
    float CalculatePerceivedStrength(const FHKNoiseStimulus& Stimulus) const;
};
