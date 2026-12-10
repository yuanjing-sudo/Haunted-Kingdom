#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "HKNoiseSubsystem.generated.h"

UENUM(BlueprintType)
enum class EHKNoiseKind : uint8
{
    Footstep,
    Sprint,
    Landing,
    Door,
    Impact,
    Creature,
    Trap,
    Environmental,
    Custom
};

USTRUCT(BlueprintType)
struct FHKNoiseStimulus
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) FVector Location = FVector::ZeroVector;
    UPROPERTY(BlueprintReadOnly) float Loudness = 1.0f;
    UPROPERTY(BlueprintReadOnly) float Radius = 1000.0f;
    UPROPERTY(BlueprintReadOnly) EHKNoiseKind Kind = EHKNoiseKind::Custom;
    UPROPERTY(BlueprintReadOnly) TObjectPtr<AActor> Instigator = nullptr;
    UPROPERTY(BlueprintReadOnly) FName Tag = NAME_None;
    UPROPERTY(BlueprintReadOnly) double WorldTime = 0.0;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FHKNoiseBroadcast,const FHKNoiseStimulus&);

/** Centralized sound-stimulus bus for gameplay AI; not an audio playback system. */
UCLASS()
class HAUNTEDKINGDOM_API UHKNoiseSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable,Category="AI|Noise")
    void ReportNoise(AActor* Instigator,FVector Location,float Loudness,float Radius,EHKNoiseKind Kind,FName Tag=NAME_None);

    UFUNCTION(BlueprintCallable,Category="AI|Noise")
    void ReportActorNoise(AActor* Instigator,float Loudness,float Radius,EHKNoiseKind Kind,FName Tag=NAME_None);

    UFUNCTION(BlueprintPure,Category="AI|Noise")
    int32 GetRecentStimulusCount() const { return RecentStimuli.Num(); }

    FHKNoiseBroadcast OnNoise;
    void QueryRecentStimuli(FVector Origin,float Radius,TArray<FHKNoiseStimulus>& OutStimuli) const;

protected:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

private:
    UPROPERTY() TArray<FHKNoiseStimulus> RecentStimuli;
    FTimerHandle PruneTimer;
    void PruneOldStimuli();
    static constexpr float RetentionSeconds = 8.0f;
};
