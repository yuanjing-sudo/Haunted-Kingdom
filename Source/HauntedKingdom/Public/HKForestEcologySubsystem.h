#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "HKForestEcologySubsystem.generated.h"
class AHKForestEcologyRegion;

USTRUCT(BlueprintType)
struct FHKForestSiteSample
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly, Category="Ecology") bool bHasEcologyData = false;
    UPROPERTY(BlueprintReadOnly, Category="Ecology") FName SpeciesId = NAME_None;
    UPROPERTY(BlueprintReadOnly, Category="Ecology") float Suitability = 1.0f;
    UPROPERTY(BlueprintReadOnly, Category="Ecology") float SoilMoisture = 0.5f;
    UPROPERTY(BlueprintReadOnly, Category="Ecology") float SoilNutrients = 0.5f;
    UPROPERTY(BlueprintReadOnly, Category="Ecology") float CanopyCover = 0.0f;
    UPROPERTY(BlueprintReadOnly, Category="Ecology") float VegetationScale = 1.0f;
    UPROPERTY(BlueprintReadOnly, Category="Ecology") float WindStability = 1.0f;
    UPROPERTY(BlueprintReadOnly, Category="Ecology") float Health = 1.0f;
    UPROPERTY(BlueprintReadOnly, Category="Ecology") float Corruption = 0.0f;
    UPROPERTY(BlueprintReadOnly, Category="Ecology") float BiomeVegetationHealth = 1.0f;
    UPROPERTY(BlueprintReadOnly, Category="Ecology") float VegetationDensityScale = 1.0f;
};
USTRUCT()
struct FHKForestCellState
{
    GENERATED_BODY()
    UPROPERTY() FIntPoint Grid = FIntPoint::ZeroValue;
    UPROPERTY() FName SpeciesId = NAME_None;
    UPROPERTY() float Moisture = 0.5f;
    UPROPERTY() float Nutrients = 0.5f;
    UPROPERTY() float Canopy = 0.0f;
    UPROPERTY() float Biomass = 0.0f;
    UPROPERTY() float Health = 1.0f;
    UPROPERTY() float AgeYears = 0.0f;
    UPROPERTY() float Recovery = 0.0f;
    UPROPERTY() float GrowthRatePercent = 4.0f;
    UPROPERTY() float LifespanYears = 180.0f;
    UPROPERTY() float MaximumDensity = 0.78f;
    UPROPERTY() int32 RandomSeed = 1;
    UPROPERTY() bool bInitialized = false;
};
USTRUCT()
struct FHKForestCellSaveData
{
    GENERATED_BODY()
    UPROPERTY(SaveGame) FIntPoint Grid=FIntPoint::ZeroValue;
    UPROPERTY(SaveGame) FName SpeciesId=NAME_None;
    UPROPERTY(SaveGame) float Moisture=0.5f;
    UPROPERTY(SaveGame) float Nutrients=0.5f;
    UPROPERTY(SaveGame) float Canopy=0.0f;
    UPROPERTY(SaveGame) float Biomass=0.0f;
    UPROPERTY(SaveGame) float Health=1.0f;
    UPROPERTY(SaveGame) float AgeYears=0.0f;
    UPROPERTY(SaveGame) float Recovery=0.0f;
    UPROPERTY(SaveGame) float GrowthRatePercent=4.0f;
    UPROPERTY(SaveGame) float LifespanYears=180.0f;
    UPROPERTY(SaveGame) float MaximumDensity=0.78f;
    UPROPERTY(SaveGame) int32 RandomSeed=1;
};
/** Deterministic, budgeted strategic-scale ecology simulation. */
UCLASS()
class HAUNTEDKINGDOM_API UHKForestEcologySubsystem : public UTickableWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override;
    virtual bool IsTickable() const override;
    UFUNCTION(BlueprintCallable, Category="Haunted Kingdom|Ecology")
    FHKForestSiteSample EvaluateSite(const FVector& WorldPosition);
    UFUNCTION(BlueprintCallable, Category="Haunted Kingdom|Ecology")
    void ApplyDisturbance(const FVector& WorldPosition, float RadiusCm, float Severity, float SoilRecovery);
    UFUNCTION(BlueprintPure, Category="Haunted Kingdom|Ecology")
    int32 GetSimulatedCellCount() const { return Cells.Num(); }
    void CaptureSaveData(TArray<FHKForestCellSaveData>& OutCells,float& OutSimulationYears,int32 MaxCells=8192) const;
    void RestoreSaveData(const TArray<FHKForestCellSaveData>& SavedCells,float SavedSimulationYears);
    void RegisterRegion(AHKForestEcologyRegion* Region);
    void UnregisterRegion(AHKForestEcologyRegion* Region);
protected:
    UPROPERTY(EditAnywhere, Category="Simulation", meta=(ClampMin="100.0")) float CellSizeCm = 1200.0f;
    UPROPERTY(EditAnywhere, Category="Simulation", meta=(ClampMin="0.1")) float SimulationStepSeconds = 3.0f;
    UPROPERTY(EditAnywhere, Category="Simulation", meta=(ClampMin="0.001", ClampMax="10.0"))
    float InGameDaysPerRealSecond = 0.08f;
    UPROPERTY(EditAnywhere, Category="Simulation", meta=(ClampMin="1", ClampMax="4096")) int32 MaxCellsPerStep = 256;
    UPROPERTY(EditAnywhere, Category="Simulation", meta=(ClampMin="0.0", ClampMax="10.0")) float TimeScale = 1.0f;
    UPROPERTY(EditAnywhere, Category="Simulation") int32 WorldSeed = 73129;
private:
    UPROPERTY(Transient) TArray<TObjectPtr<AHKForestEcologyRegion>> Regions;
    TMap<FIntPoint, FHKForestCellState> Cells;
    TArray<FIntPoint> CellKeys;
    float Accumulator = 0.0f;
    float SimulationYears = 0.0f;
    int32 Cursor = 0;
    int32 StepsSinceCompaction = 0;
    FIntPoint ToGrid(const FVector& Position) const;
    int32 MakeCellSeed(const FIntPoint& Grid) const;
    AHKForestEcologyRegion* FindRegion(const FVector& Position) const;
    FHKForestCellState& FindOrCreateCell(const FVector& Position, AHKForestEcologyRegion* Region);
    void InitializeCell(FHKForestCellState& Cell, const FVector& Position, AHKForestEcologyRegion* Region);
    FHKForestSiteSample BuildSample(const FVector& Position, AHKForestEcologyRegion* Region, FHKForestCellState& Cell) const;
    void SimulateCell(FHKForestCellState& Cell, float StepSeconds);
    void CompactRegions();
};
