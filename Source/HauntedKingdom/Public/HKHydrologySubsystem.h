#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "HKHydrologySubsystem.generated.h"
USTRUCT(BlueprintType)
struct FHKHydrologySample
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly,Category="Hydrology") float SoilMoisture=0.45f;
    UPROPERTY(BlueprintReadOnly,Category="Hydrology") float SurfaceWater=0.0f;
    UPROPERTY(BlueprintReadOnly,Category="Hydrology") float Compaction=0.0f;
    UPROPERTY(BlueprintReadOnly,Category="Hydrology") float ElevationCm=0.0f;
    UPROPERTY(BlueprintReadOnly,Category="Hydrology") FVector FlowDirection=FVector::ZeroVector;
    UPROPERTY(BlueprintReadOnly,Category="Hydrology") float FloodRisk=0.0f;
    UPROPERTY(BlueprintReadOnly,Category="Hydrology") bool bHasData=false;
};
struct FHKHydrologyCell
{
    FIntPoint Grid=FIntPoint::ZeroValue;
    float SoilMoisture=0.45f,SurfaceWater=0.0f,Compaction=0.0f,ElevationCm=0.0f,Sediment=0.0f;
    FVector2D FlowDirection=FVector2D::ZeroVector;
    int32 RandomSeed=1;
};
USTRUCT()
struct FHKHydrologySaveCell
{
    GENERATED_BODY()
    UPROPERTY(SaveGame) FIntPoint Grid=FIntPoint::ZeroValue;
    UPROPERTY(SaveGame) float SoilMoisture=0.45f;
    UPROPERTY(SaveGame) float SurfaceWater=0.0f;
    UPROPERTY(SaveGame) float Compaction=0.0f;
    UPROPERTY(SaveGame) float ElevationCm=0.0f;
    UPROPERTY(SaveGame) float Sediment=0.0f;
    UPROPERTY(SaveGame) FVector2D FlowDirection=FVector2D::ZeroVector;
    UPROPERTY(SaveGame) int32 RandomSeed=1;
};
UCLASS()
class HAUNTEDKINGDOM_API UHKHydrologySubsystem:public UTickableWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override;
    virtual bool IsTickable() const override;
    UFUNCTION(BlueprintCallable,Category="Haunted Kingdom|Hydrology") FHKHydrologySample SampleAt(const FVector& WorldPosition);
    UFUNCTION(BlueprintPure,Category="Haunted Kingdom|Hydrology") FHKHydrologySample SampleExistingAt(const FVector& WorldPosition) const;
    UFUNCTION(BlueprintCallable,Category="Haunted Kingdom|Hydrology") void ApplyRainfall(const FVector& WorldPosition,float RadiusCm,float Amount);
    UFUNCTION(BlueprintCallable,Category="Haunted Kingdom|Hydrology") void AddRunoff(const FVector& WorldPosition,const FVector& FlowDirection,float Amount);
    UFUNCTION(BlueprintCallable,Category="Haunted Kingdom|Hydrology") float DrainSurfaceWater(const FVector& WorldPosition,float RadiusCm,float MaximumAmount);
    UFUNCTION(BlueprintCallable,Category="Haunted Kingdom|Hydrology") void ApplyCompaction(const FVector& WorldPosition,float RadiusCm,float Severity);
    UFUNCTION(BlueprintPure,Category="Haunted Kingdom|Hydrology") int32 GetActiveCellCount() const{return Cells.Num();}
    void CaptureSaveData(TArray<FHKHydrologySaveCell>& OutCells,int32 MaxCells=8192) const;
    void RestoreSaveData(const TArray<FHKHydrologySaveCell>& SavedCells);
protected:
    UPROPERTY(EditAnywhere,Category="Hydrology|Simulation",meta=(ClampMin="200.0")) float CellSizeCm=1000.0f;
    UPROPERTY(EditAnywhere,Category="Hydrology|Simulation",meta=(ClampMin="0.1")) float StepSeconds=2.0f;
    UPROPERTY(EditAnywhere,Category="Hydrology|Simulation",meta=(ClampMin="1",ClampMax="2048")) int32 MaxCellsPerStep=192;
    UPROPERTY(EditAnywhere,Category="Hydrology|Simulation",meta=(ClampMin="0.0",ClampMax="1.0")) float InfiltrationRate=0.035f;
    UPROPERTY(EditAnywhere,Category="Hydrology|Simulation",meta=(ClampMin="0.0",ClampMax="1.0")) float EvaporationRate=0.0015f;
    UPROPERTY(EditAnywhere,Category="Hydrology|Terrain") bool bSampleTerrainElevation=true;
    UPROPERTY(EditAnywhere,Category="Hydrology|Terrain",meta=(ClampMin="100.0")) float TerrainTraceUpCm=6000.0f;
    UPROPERTY(EditAnywhere,Category="Hydrology|Terrain",meta=(ClampMin="100.0")) float TerrainTraceDownCm=14000.0f;
private:
    TMap<FIntPoint,FHKHydrologyCell> Cells;
    TArray<FIntPoint> CellKeys;
    TMap<FIntPoint,float> PendingRunoff;
    float Accumulator=0.0f;
    int32 Cursor=0,WorldSeed=18473;
    FIntPoint ToGrid(const FVector& Position) const;
    FHKHydrologyCell& FindOrCreateCell(const FVector& Position);
    void SimulateCell(FHKHydrologyCell& Cell,float DeltaSeconds,float RainRate);
    float GetWeatherRainRate(float& OutIntensity) const;
};
