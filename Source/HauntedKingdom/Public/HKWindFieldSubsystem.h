#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "HKWindFieldSubsystem.generated.h"

class AHKWindZoneActor;

USTRUCT(BlueprintType)
struct FHKWindSample
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="Wind")
    FVector Direction = FVector(1.0, 0.0, 0.0);

    UPROPERTY(BlueprintReadOnly, Category="Wind")
    float SpeedCmPerSecond = 0.0f;

    UPROPERTY(BlueprintReadOnly, Category="Wind")
    float Gust = 0.0f;

    UPROPERTY(BlueprintReadOnly, Category="Wind")
    float Turbulence = 0.0f;

    UPROPERTY(BlueprintReadOnly, Category="Wind")
    float TimeSeconds = 0.0f;

    UPROPERTY(BlueprintReadOnly, Category="Wind")
    int32 DominantZonePriority = INDEX_NONE;

    UPROPERTY(BlueprintReadOnly, Category="Wind")
    bool bInsideLocalZone = false;

    FVector GetVelocity() const
    {
        return Direction.GetSafeNormal() * SpeedCmPerSecond;
    }
};

/**
 * World-scoped deterministic wind field.
 *
 * Wind zones are registered by AHKWindZoneActor. Queries are read-only and safe
 * for foliage, audio, Niagara and gameplay consumers. A zone with the highest
 * priority containing the query point wins; equal-priority zones are blended
 * by inverse distance to their bounds centre.
 */
UCLASS()
class HAUNTEDKINGDOM_API UHKWindFieldSubsystem : public UTickableWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override;
    virtual bool IsTickable() const override;

    UFUNCTION(BlueprintCallable, Category="Haunted Kingdom|Environment|Wind")
    FHKWindSample SampleWindAt(const FVector& WorldPosition) const;

    UFUNCTION(BlueprintCallable, Category="Haunted Kingdom|Environment|Wind")
    void SetGlobalWind(const FVector& Direction, float SpeedCmPerSecond,
                       float GustAmplitude, float Turbulence);

    UFUNCTION(BlueprintPure, Category="Haunted Kingdom|Environment|Wind")
    float GetSimulationTime() const { return SimulationTime; }

    void RegisterZone(AHKWindZoneActor* Zone);
    void UnregisterZone(AHKWindZoneActor* Zone);

protected:
    UPROPERTY(EditAnywhere, Category="Wind|Global", meta=(ClampMin="0.0"))
    FVector GlobalDirection = FVector(1.0, 0.0, 0.0);

    UPROPERTY(EditAnywhere, Category="Wind|Global", meta=(ClampMin="0.0", ClampMax="5000.0"))
    float GlobalSpeed = 280.0f;

    UPROPERTY(EditAnywhere, Category="Wind|Global", meta=(ClampMin="0.0", ClampMax="1.0"))
    float GlobalGustAmplitude = 0.22f;

    UPROPERTY(EditAnywhere, Category="Wind|Global", meta=(ClampMin="0.0", ClampMax="1.0"))
    float GlobalTurbulence = 0.18f;

    UPROPERTY(EditAnywhere, Category="Wind|Simulation", meta=(ClampMin="0.0"))
    float TimeScale = 1.0f;

    UPROPERTY(EditAnywhere, Category="Wind|Simulation", meta=(ClampMin="0.01"))
    float GustPeriodSeconds = 8.0f;

private:
    UPROPERTY(Transient)
    TArray<TObjectPtr<AHKWindZoneActor>> RegisteredZones;

    float SimulationTime = 0.0f;
    uint32 WorldSeed = 73129u;

    void CompactZoneList();
    float EvaluateGust(const FVector& Position, float PhaseOffset) const;
};
