#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "HKBatColonySubsystem.generated.h"

class AHKBatCreature;
class AHKBatRoostActor;
class USkeletalMesh;
class UAnimationAsset;

UENUM(BlueprintType)
enum class EHKBatColonyPhase : uint8
{
    Roosting,
    Waking,
    Emergence,
    Foraging,
    Returning,
    Settling
};

USTRUCT(BlueprintType)
struct FHKBatColonyStats
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) int32 Alive = 0;
    UPROPERTY(BlueprintReadOnly) int32 Roosted = 0;
    UPROPERTY(BlueprintReadOnly) int32 InFlight = 0;
    UPROPERTY(BlueprintReadOnly) int32 AvailableRoostSlots = 0;
    UPROPERTY(BlueprintReadOnly) float NightProgress = 0.0f;
    UPROPERTY(BlueprintReadOnly) EHKBatColonyPhase Phase = EHKBatColonyPhase::Roosting;
};

/**
 * World-scoped colony director. It budgets wildlife work, staggers departures,
 * preserves roost reservations, and reacts to the day/night cycle without
 * ticking every bat at full AI frequency.
 */
UCLASS()
class HAUNTEDKINGDOM_API UHKBatColonySubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;

    UFUNCTION(BlueprintCallable, Category="Wildlife|Bats")
    void RegisterRoost(AHKBatRoostActor* Roost);

    UFUNCTION(BlueprintCallable, Category="Wildlife|Bats")
    void UnregisterRoost(AHKBatRoostActor* Roost);

    UFUNCTION(BlueprintCallable, Category="Wildlife|Bats")
    void ConfigureColony(TSubclassOf<AHKBatCreature> CreatureClass,int32 DesiredPopulation,int32 RandomSeed);

    UFUNCTION(BlueprintCallable, Category="Wildlife|Habitat")
    void SetHabitatContext(FName SpeciesId,FName BiomeId);
    UFUNCTION(BlueprintCallable,Category="Wildlife|Bats")
    void SetAppearanceAssets(USkeletalMesh* Mesh,UAnimationAsset* Hanging,UAnimationAsset* Perched,
        UAnimationAsset* Takeoff,UAnimationAsset* Flying,UAnimationAsset* Landing,UAnimationAsset* Grooming);

    UFUNCTION(BlueprintCallable, Category="Wildlife|Bats")
    void SetDayProgress(float NormalizedDayProgress);

    UFUNCTION(BlueprintCallable, Category="Wildlife|Bats")
    void ScareRoost(AHKBatRoostActor* Roost,FVector EscapeDirection,float Strength);

    UFUNCTION(BlueprintCallable, Category="Wildlife|Bats")
    void RefreshPopulation();

    UFUNCTION(BlueprintPure, Category="Wildlife|Bats")
    FHKBatColonyStats GetStats() const;

protected:
    UPROPERTY(EditAnywhere, Category="Wildlife|Bats", meta=(ClampMin="0",ClampMax="256"))
    int32 DesiredPopulation = 48;

    UPROPERTY(EditAnywhere, Category="Wildlife|Bats", meta=(ClampMin="0.1"))
    float SimulationInterval = 2.0f;

    UPROPERTY(EditAnywhere, Category="Wildlife|Bats", meta=(ClampMin="0.0",ClampMax="1.0"))
    float NightStart = 0.76f;

    UPROPERTY(EditAnywhere, Category="Wildlife|Bats", meta=(ClampMin="0.0",ClampMax="1.0"))
    float DawnStart = 0.22f;

    UPROPERTY(EditAnywhere, Category="Wildlife|Bats", meta=(ClampMin="0.0"))
    float DepartureStaggerSeconds = 0.65f;

    UPROPERTY(EditAnywhere, Category="Wildlife|Bats", meta=(ClampMin="100.0"))
    float ForageRadius = 2400.0f;

    UPROPERTY(EditAnywhere, Category="Wildlife|Bats")
    TSubclassOf<AHKBatCreature> BatClass;
    UPROPERTY(Transient) TObjectPtr<USkeletalMesh> BatSkeletalMesh;
    UPROPERTY(Transient) TObjectPtr<UAnimationAsset> HangAnimation;
    UPROPERTY(Transient) TObjectPtr<UAnimationAsset> PerchAnimation;
    UPROPERTY(Transient) TObjectPtr<UAnimationAsset> TakeoffAnimation;
    UPROPERTY(Transient) TObjectPtr<UAnimationAsset> FlightAnimation;
    UPROPERTY(Transient) TObjectPtr<UAnimationAsset> LandingAnimation;
    UPROPERTY(Transient) TObjectPtr<UAnimationAsset> GroomAnimation;

    UPROPERTY(EditAnywhere, Category="Wildlife|Habitat")
    FName HabitatSpeciesId = TEXT("Bat");

    UPROPERTY(EditAnywhere, Category="Wildlife|Habitat")
    FName HabitatBiomeId = TEXT("TemperateForest");

private:
    struct FResident
    {
        TWeakObjectPtr<AHKBatCreature> Actor;
        TWeakObjectPtr<AHKBatRoostActor> Roost;
        int32 Slot = INDEX_NONE;
        int32 StableId = INDEX_NONE;
        bool bInFlight = false;
    };

    TArray<TWeakObjectPtr<AHKBatRoostActor>> Roosts;
    TArray<FResident> Residents;
    FTimerHandle SimulationTimer;
    FTimerHandle DepartureTimer;
    mutable FRandomStream Random;
    EHKBatColonyPhase Phase = EHKBatColonyPhase::Roosting;
    float DayProgress = 0.5f;
    float PhaseElapsed = 0.0f;
    int32 NextResidentId = 1;
    int32 DepartureCursor = 0;
    bool bInitialized = false;

    void SimulationStep();
    void PruneInvalidResidents();
    void AssignRoosts();
    void BeginEmergence();
    void ReleaseNextBat();
    void BeginReturn();
    void ReturnResidents();
    bool TryAssignRoost(FResident& Resident);
    void SetPhase(EHKBatColonyPhase NewPhase);
    FVector ChooseForageTarget(const AHKBatCreature* Bat) const;
    FVector ChooseEscapeTarget(const AHKBatCreature* Bat,const FVector& Direction,float Strength) const;
    bool IsNight() const;
    int32 CountAvailableSlots() const;
};
