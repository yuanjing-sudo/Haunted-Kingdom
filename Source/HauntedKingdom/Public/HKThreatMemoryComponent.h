#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HKHearingComponent.h"
#include "HKThreatMemoryComponent.generated.h"

UENUM(BlueprintType)
enum class EHKThreatState : uint8
{
    Unaware,
    Curious,
    Investigating,
    Alerted,
    Searching,
    Lost
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FHKThreatStateChanged,AActor*,Suspect,EHKThreatState,NewState,FVector,LastKnownLocation);

USTRUCT(BlueprintType)
struct FHKThreatRecord
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) TWeakObjectPtr<AActor> SuspectedActor;
    UPROPERTY(BlueprintReadOnly) FVector LastKnownLocation = FVector::ZeroVector;
    UPROPERTY(BlueprintReadOnly) float Suspicion = 0.0f;
    UPROPERTY(BlueprintReadOnly) float LastStimulusStrength = 0.0f;
    UPROPERTY(BlueprintReadOnly) double LastEvidenceTime = 0.0;
    UPROPERTY(BlueprintReadOnly) EHKThreatState State = EHKThreatState::Unaware;
};

/** Decaying evidence memory for AI investigation; deliberately does not own pathfinding. */
UCLASS(ClassGroup=(HauntedKingdom),meta=(BlueprintSpawnableComponent))
class HAUNTEDKINGDOM_API UHKThreatMemoryComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UHKThreatMemoryComponent();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    UPROPERTY(BlueprintAssignable,Category="AI|Threat")
    FHKThreatStateChanged OnThreatStateChanged;

    UFUNCTION(BlueprintCallable,Category="AI|Threat")
    void AddVisualEvidence(AActor* Suspect,FVector Location,float Confidence);

    UFUNCTION(BlueprintCallable,Category="AI|Threat")
    void ClearEvidence(AActor* Suspect);

    UFUNCTION(BlueprintCallable,Category="AI|Threat")
    void ClearAllEvidence();

    UFUNCTION(BlueprintPure,Category="AI|Threat")
    bool GetHighestThreat(FHKThreatRecord& OutRecord) const;

    UFUNCTION(BlueprintPure,Category="AI|Threat")
    int32 GetThreatCount() const { return Records.Num(); }

protected:
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AI|Threat",meta=(ClampMin="0"))
    float SuspicionGainPerStrength=0.32f;

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AI|Threat",meta=(ClampMin="0"))
    float SuspicionDecayPerSecond=0.045f;

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AI|Threat",meta=(ClampMin="0",ClampMax="1"))
    float CuriousThreshold=0.18f;

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AI|Threat",meta=(ClampMin="0",ClampMax="1"))
    float InvestigateThreshold=0.42f;

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AI|Threat",meta=(ClampMin="0",ClampMax="1"))
    float AlertThreshold=0.78f;

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AI|Threat",meta=(ClampMin="0.1"))
    float UpdateInterval=0.25f;

    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="AI|Threat",meta=(ClampMin="1"))
    float ForgetAfterSeconds=35.0f;

private:
    UPROPERTY() TObjectPtr<UHKHearingComponent> Hearing;
    UPROPERTY() TArray<FHKThreatRecord> Records;
    FTimerHandle DecayTimer;
    UFUNCTION() void HandleHeardNoise(const FHKNoiseStimulus& Stimulus,float PerceivedStrength);
    void DecayAndPrune();
    void UpdateRecordState(FHKThreatRecord& Record);
    int32 FindRecord(AActor* Suspect) const;
};
