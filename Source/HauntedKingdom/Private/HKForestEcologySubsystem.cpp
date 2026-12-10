#include "HKForestEcologySubsystem.h"
#include "HKForestEcologyRegion.h"
#include "HKForestSpeciesProfile.h"
#include "HKWindFieldSubsystem.h"
#include "HKWorldSimulationSubsystem.h"
#include "HKHydrologySubsystem.h"
#include "Engine/World.h"

void UHKForestEcologySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection); Accumulator=0.0f; SimulationYears=0.0f; Cursor=0; StepsSinceCompaction=0;
}
void UHKForestEcologySubsystem::Deinitialize()
{
    Regions.Reset(); Cells.Reset(); CellKeys.Reset(); Super::Deinitialize();
}
TStatId UHKForestEcologySubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UHKForestEcologySubsystem, STATGROUP_Tickables);
}
bool UHKForestEcologySubsystem::IsTickable() const
{
    return !IsTemplate() && GetWorld() && GetWorld()->IsGameWorld();
}
void UHKForestEcologySubsystem::Tick(float DeltaTime)
{
    if (!FMath::IsFinite(DeltaTime) || DeltaTime<=0.0f) return;
    Accumulator+=FMath::Min(DeltaTime,0.5f)*FMath::Max(0.0f,TimeScale);
    const float Step=FMath::Max(0.1f,SimulationStepSeconds);
    int32 Steps=0;
    while (Accumulator>=Step && Steps<4)
    {
        Accumulator-=Step;
        const float SimulatedDays=Step*InGameDaysPerRealSecond;
        SimulationYears+=SimulatedDays/365.0f;
        if (CellKeys.Num()>0)
        {
            const int32 Work=FMath::Min(MaxCellsPerStep,CellKeys.Num());
            for (int32 Index=0;Index<Work;++Index)
            {
                const int32 KeyIndex=(Cursor+Index)%CellKeys.Num();
                if (FHKForestCellState* Cell=Cells.Find(CellKeys[KeyIndex])) SimulateCell(*Cell,Step);
            }
            Cursor=(Cursor+Work)%CellKeys.Num();
        }
        ++Steps; ++StepsSinceCompaction;
        if (StepsSinceCompaction>=120) {CompactRegions();StepsSinceCompaction=0;}
    }
    if (Steps==4 && Accumulator>Step*4.0f) Accumulator=Step*4.0f;
}
void UHKForestEcologySubsystem::CaptureSaveData(TArray<FHKForestCellSaveData>& OutCells,float& OutSimulationYears,int32 MaxCells) const
{
    OutCells.Reset();OutSimulationYears=SimulationYears;
    TArray<FIntPoint> SortedKeys;Cells.GetKeys(SortedKeys);
    SortedKeys.Sort([](const FIntPoint& A,const FIntPoint& B){return A.Y==B.Y?A.X<B.X:A.Y<B.Y;});
    const int32 Limit=FMath::Clamp(MaxCells,0,8192);
    OutCells.Reserve(FMath::Min(SortedKeys.Num(),Limit));
    for(int32 Index=0;Index<SortedKeys.Num()&&Index<Limit;++Index)
    {
        const FHKForestCellState* Cell=Cells.Find(SortedKeys[Index]);if(!Cell)continue;
        FHKForestCellSaveData& Saved=OutCells.AddDefaulted_GetRef();
        Saved.Grid=Cell->Grid;Saved.SpeciesId=Cell->SpeciesId;Saved.Moisture=Cell->Moisture;
        Saved.Nutrients=Cell->Nutrients;Saved.Canopy=Cell->Canopy;Saved.Biomass=Cell->Biomass;
        Saved.Health=Cell->Health;Saved.AgeYears=Cell->AgeYears;Saved.Recovery=Cell->Recovery;
        Saved.GrowthRatePercent=Cell->GrowthRatePercent;Saved.LifespanYears=Cell->LifespanYears;
        Saved.MaximumDensity=Cell->MaximumDensity;Saved.RandomSeed=Cell->RandomSeed;
    }
}
void UHKForestEcologySubsystem::RestoreSaveData(const TArray<FHKForestCellSaveData>& SavedCells,float SavedSimulationYears)
{
    Cells.Reset();CellKeys.Reset();Accumulator=0.0f;Cursor=0;StepsSinceCompaction=0;
    SimulationYears=FMath::IsFinite(SavedSimulationYears)?FMath::Max(0.0f,SavedSimulationYears):0.0f;
    const int32 RestoreLimit=FMath::Min(SavedCells.Num(),8192);
    for(int32 Index=0;Index<RestoreLimit;++Index)
    {
        const FHKForestCellSaveData& Saved=SavedCells[Index];
        if(Cells.Contains(Saved.Grid)||!FMath::IsFinite(Saved.Moisture)||!FMath::IsFinite(Saved.Nutrients)||
            !FMath::IsFinite(Saved.Canopy)||!FMath::IsFinite(Saved.Biomass)||!FMath::IsFinite(Saved.Health)||
            !FMath::IsFinite(Saved.AgeYears)||!FMath::IsFinite(Saved.Recovery)||
            !FMath::IsFinite(Saved.GrowthRatePercent)||!FMath::IsFinite(Saved.LifespanYears)||
            !FMath::IsFinite(Saved.MaximumDensity))continue;
        FHKForestCellState Cell;Cell.Grid=Saved.Grid;Cell.SpeciesId=Saved.SpeciesId;
        Cell.Moisture=FMath::Clamp(Saved.Moisture,0.0f,1.0f);Cell.Nutrients=FMath::Clamp(Saved.Nutrients,0.0f,1.0f);
        Cell.Canopy=FMath::Clamp(Saved.Canopy,0.0f,1.0f);Cell.Biomass=FMath::Clamp(Saved.Biomass,0.0f,1.0f);
        Cell.Health=FMath::Clamp(Saved.Health,0.0f,1.0f);Cell.AgeYears=FMath::Max(0.0f,Saved.AgeYears);
        Cell.Recovery=FMath::Max(0.0f,Saved.Recovery);Cell.GrowthRatePercent=FMath::Clamp(Saved.GrowthRatePercent,0.0f,100.0f);
        Cell.LifespanYears=FMath::Max(1.0f,Saved.LifespanYears);Cell.MaximumDensity=FMath::Clamp(Saved.MaximumDensity,0.0f,1.0f);
        Cell.RandomSeed=Saved.RandomSeed;Cell.bInitialized=true;
        Cells.Add(Cell.Grid,Cell);CellKeys.Add(Cell.Grid);
    }
}

void UHKForestEcologySubsystem::RegisterRegion(AHKForestEcologyRegion* Region)
{
    if (!IsValid(Region)) return;
    Regions.RemoveAll([](const TObjectPtr<AHKForestEcologyRegion>& Item){return !IsValid(Item.Get());});
    if (!Regions.Contains(Region)) Regions.Add(Region);
}
void UHKForestEcologySubsystem::UnregisterRegion(AHKForestEcologyRegion* Region) {Regions.Remove(Region);}
void UHKForestEcologySubsystem::CompactRegions()
{
    Regions.RemoveAll([](const TObjectPtr<AHKForestEcologyRegion>& Item){
        return !IsValid(Item.Get()) || Item->IsActorBeingDestroyed();
    });
}
FIntPoint UHKForestEcologySubsystem::ToGrid(const FVector& Position) const
{
    const float Size=FMath::Max(100.0f,CellSizeCm);
    return FIntPoint(FMath::FloorToInt(Position.X/Size),FMath::FloorToInt(Position.Y/Size));
}
int32 UHKForestEcologySubsystem::MakeCellSeed(const FIntPoint& Grid) const
{
    uint32 Hash=HashCombine(GetTypeHash(Grid.X),GetTypeHash(Grid.Y));
    Hash=HashCombine(Hash,GetTypeHash(WorldSeed));
    return static_cast<int32>(Hash&0x7fffffff);
}
AHKForestEcologyRegion* UHKForestEcologySubsystem::FindRegion(const FVector& Position) const
{
    AHKForestEcologyRegion* Best=nullptr;
    for (const TObjectPtr<AHKForestEcologyRegion>& Entry:Regions)
    {
        AHKForestEcologyRegion* Region=Entry.Get();
        if (!IsValid(Region)||!Region->ContainsPoint(Position)) continue;
        if (!Best||Region->GetPriority()>Best->GetPriority()) Best=Region;
    }
    return Best;
}
FHKForestCellState& UHKForestEcologySubsystem::FindOrCreateCell(const FVector& Position,AHKForestEcologyRegion* Region)
{
    const FIntPoint Grid=ToGrid(Position);
    if (FHKForestCellState* Existing=Cells.Find(Grid)) return *Existing;
    FHKForestCellState& Cell=Cells.FindOrAdd(Grid);
    CellKeys.Add(Grid);
    Cell.Grid=Grid;
    Cell.RandomSeed=MakeCellSeed(Grid);
    InitializeCell(Cell,Position,Region);
    return Cell;
}
void UHKForestEcologySubsystem::InitializeCell(FHKForestCellState& Cell,const FVector& Position,AHKForestEcologyRegion* Region)
{
    FRandomStream Random(Cell.RandomSeed);
    Cell.Moisture=FMath::Clamp(0.5f+0.22f*FMath::Sin(Position.X*0.00013f+Position.Y*0.00007f)+Random.FRandRange(-0.13f,0.13f),0.05f,0.98f);
    Cell.Nutrients=Random.FRandRange(0.28f,0.82f);
    Cell.Canopy=Random.FRandRange(0.08f,0.36f);
    Cell.Biomass=Random.FRandRange(0.12f,0.48f);
    Cell.Health=Random.FRandRange(0.72f,1.0f);
    Cell.AgeYears=Random.FRandRange(2.0f,45.0f);
    Cell.Recovery=0.0f;Cell.SpeciesId=NAME_None;
    float EffectiveMoisture = Cell.Moisture;
    float EffectiveColdStress = Region ? Region->ColdStress : 0.0f;
    if (UHKHydrologySubsystem* Hydrology = GetWorld() ? GetWorld()->GetSubsystem<UHKHydrologySubsystem>() : nullptr)
    {
        const FHKHydrologySample Water = Hydrology->SampleExistingAt(Position);
        if (Water.bHasData) EffectiveMoisture = FMath::Lerp(EffectiveMoisture, Water.SoilMoisture, 0.42f);
    }
    if (const UHKWorldSimulationSubsystem* WorldSimulation = GetWorld() ? GetWorld()->GetSubsystem<UHKWorldSimulationSubsystem>() : nullptr)
    {
        FHKBiomeEcologyState BiomeState;
        if (Region && WorldSimulation->GetBiomeState(Region->BiomeId, BiomeState))
            EffectiveMoisture = FMath::Lerp(EffectiveMoisture, BiomeState.Moisture, 0.2f);
        EffectiveColdStress = FMath::Clamp(EffectiveColdStress +
            FMath::Max(0.0f, 5.0f - WorldSimulation->GetSnapshot().TemperatureC) / 25.0f, 0.0f, 1.0f);
    }
    if (Region)
    {
        float Best=-1.0f;
        for (const TObjectPtr<UHKForestSpeciesProfile>& Profile:Region->SpeciesProfiles)
        {
            if (!IsValid(Profile)) continue;
            const float Score=Profile->EvaluateClimateSuitability(EffectiveMoisture,Cell.Nutrients,Cell.Canopy,EffectiveColdStress);
            if (Score>Best)
            {
                Best=Score;Cell.SpeciesId=Profile->SpeciesId;
                Cell.GrowthRatePercent=FMath::Max(0.0f,Profile->AnnualGrowthPercent);
                Cell.LifespanYears=FMath::Max(1.0f,Profile->ExpectedLifespanYears);
                Cell.MaximumDensity=FMath::Clamp(Profile->MaximumDensity,0.0f,1.0f);
            }
        }
    }
    Cell.bInitialized=true;
}
FHKForestSiteSample UHKForestEcologySubsystem::BuildSample(const FVector& Position,AHKForestEcologyRegion* Region,FHKForestCellState& Cell) const
{
    FHKForestSiteSample Result;
    if (!Region) return Result;
    Result.bHasEcologyData=true;
    float EffectiveMoisture=Cell.Moisture;
    float Corruption=0.0f;
    float BiomeVegetationHealth=1.0f;
    float TemperatureC=10.0f;
    if (const UHKWorldSimulationSubsystem* WorldSim=GetWorld()?GetWorld()->GetSubsystem<UHKWorldSimulationSubsystem>():nullptr)
    {
        const FHKWorldSnapshot Snapshot=WorldSim->GetSnapshot();
        TemperatureC=Snapshot.TemperatureC;
        FHKBiomeEcologyState BiomeState;
        if (WorldSim->GetBiomeState(Region->BiomeId,BiomeState))
        {
            EffectiveMoisture=FMath::Lerp(Cell.Moisture,BiomeState.Moisture,0.28f);
            Corruption=BiomeState.Corruption;
            BiomeVegetationHealth=BiomeState.VegetationHealth;
        }
    }
    Result.SoilMoisture=EffectiveMoisture;Result.SoilNutrients=Cell.Nutrients;
    Result.CanopyCover=Cell.Canopy;Result.Health=Cell.Health;
    Result.Corruption=Corruption;Result.BiomeVegetationHealth=BiomeVegetationHealth;
    Result.VegetationDensityScale=FMath::Clamp(BiomeVegetationHealth*(1.0f-Corruption*0.72f),0.06f,1.0f);
    if (UHKHydrologySubsystem* Hydrology = GetWorld() ? GetWorld()->GetSubsystem<UHKHydrologySubsystem>() : nullptr)
    {
        const FHKHydrologySample Water = Hydrology->SampleExistingAt(Position);
        if (Water.bHasData)
        {
            EffectiveMoisture = FMath::Lerp(EffectiveMoisture, Water.SoilMoisture, 0.42f);
            Result.SoilMoisture = EffectiveMoisture;
        }
    }
    const float EffectiveColdStress=FMath::Clamp(Region->ColdStress+FMath::Max(0.0f,5.0f-TemperatureC)/25.0f,0.0f,1.0f);
    const UHKForestSpeciesProfile* BestProfile=nullptr;float BestScore=-1.0f;
    for (const TObjectPtr<UHKForestSpeciesProfile>& Profile:Region->SpeciesProfiles)
    {
        if (!IsValid(Profile)) continue;
        const float Score=Profile->EvaluateClimateSuitability(EffectiveMoisture,Cell.Nutrients,Cell.Canopy,EffectiveColdStress);
        if (Score>BestScore) {BestScore=Score;BestProfile=Profile;}
    }
    if (!BestProfile) {Result.bHasEcologyData=false;return Result;}
    Result.SpeciesId=BestProfile->SpeciesId;
    const UHKWindFieldSubsystem* Wind=GetWorld()?GetWorld()->GetSubsystem<UHKWindFieldSubsystem>():nullptr;
    const FHKWindSample WindSample=Wind?Wind->SampleWindAt(Position):FHKWindSample();
    const float WindSpeed=WindSample.SpeedCmPerSecond*(1.0f+WindSample.Gust*0.6f);
    Result.WindStability=BestProfile->EvaluateWindStability(WindSpeed,BestProfile->MatureHeightCm*FMath::Max(0.2f,Cell.Biomass));
    float FloodPenalty = 1.0f;
    if (UHKHydrologySubsystem* Hydrology = GetWorld() ? GetWorld()->GetSubsystem<UHKHydrologySubsystem>() : nullptr)
        FloodPenalty = 1.0f - Hydrology->SampleExistingAt(Position).FloodRisk * 0.28f;
    Result.Suitability=BestScore*FMath::Lerp(0.55f,1.0f,Result.WindStability)*
        FMath::Lerp(1.0f,0.68f,Corruption)*FMath::Lerp(0.65f,1.0f,Cell.Health)*
        FMath::Lerp(0.35f,1.0f,BiomeVegetationHealth)*FloodPenalty;
    Result.VegetationScale=FMath::Lerp(BestProfile->ScaleRange.X,BestProfile->ScaleRange.Y,FMath::Clamp(Cell.Biomass,0.0f,1.0f));
    return Result;
}
FHKForestSiteSample UHKForestEcologySubsystem::EvaluateSite(const FVector& WorldPosition)
{
    AHKForestEcologyRegion* Region=FindRegion(WorldPosition);
    if (!Region) return FHKForestSiteSample();
    FHKForestCellState& Cell=FindOrCreateCell(WorldPosition,Region);
    return BuildSample(WorldPosition,Region,Cell);
}
void UHKForestEcologySubsystem::ApplyDisturbance(const FVector& WorldPosition,float RadiusCm,float Severity,float SoilRecovery)
{
    const float Radius=FMath::Max(0.0f,RadiusCm),RadiusSq=FMath::Square(FMath::Max(0.0f,RadiusCm));
    const float SafeSeverity=FMath::Clamp(Severity,0.0f,1.0f);
    for (TPair<FIntPoint,FHKForestCellState>& Pair:Cells)
    {
        const FVector Center((Pair.Key.X+0.5f)*CellSizeCm,(Pair.Key.Y+0.5f)*CellSizeCm,WorldPosition.Z);
        const float DistanceSq=FVector::DistSquared2D(Center,WorldPosition);
        if (DistanceSq>RadiusSq) continue;
        const float Falloff=1.0f-FMath::Sqrt(DistanceSq)/FMath::Max(1.0f,Radius);
        const float Impact=SafeSeverity*Falloff;
        Pair.Value.Health=FMath::Clamp(Pair.Value.Health-Impact*0.7f,0.0f,1.0f);
        Pair.Value.Biomass=FMath::Clamp(Pair.Value.Biomass-Impact*0.55f,0.0f,1.0f);
        Pair.Value.Canopy=FMath::Clamp(Pair.Value.Canopy-Impact*0.6f,0.0f,1.0f);
        Pair.Value.Nutrients=FMath::Clamp(Pair.Value.Nutrients+Impact*0.12f,0.0f,1.0f);
        Pair.Value.Recovery=FMath::Max(Pair.Value.Recovery,FMath::Max(0.0f,SoilRecovery));
    }
    if (UHKHydrologySubsystem* Hydrology = GetWorld() ? GetWorld()->GetSubsystem<UHKHydrologySubsystem>() : nullptr)
        Hydrology->ApplyCompaction(WorldPosition, Radius, SafeSeverity * 0.35f);
}
void UHKForestEcologySubsystem::SimulateCell(FHKForestCellState& Cell,float StepSeconds)
{
    const float Days=StepSeconds*InGameDaysPerRealSecond;
    const float Years=Days/365.0f;
    FRandomStream Random(Cell.RandomSeed+FMath::FloorToInt(SimulationYears*10000.0f));
    const float Rain=0.5f+0.5f*FMath::Sin(SimulationYears*2.0f*PI);
    float WeatherRainFactor=1.0f;
    float TemperatureFactor=1.0f;
    if (const UHKWorldSimulationSubsystem* WorldSim=GetWorld()?GetWorld()->GetSubsystem<UHKWorldSimulationSubsystem>():nullptr)
    {
        const FHKWorldSnapshot Snapshot=WorldSim->GetSnapshot();
        switch (Snapshot.Weather)
        {
            case EHKWeatherState::Rain: WeatherRainFactor=1.8f; break;
            case EHKWeatherState::HeavyRain: WeatherRainFactor=2.6f; break;
            case EHKWeatherState::Storm: WeatherRainFactor=3.2f; break;
            case EHKWeatherState::Snow: WeatherRainFactor=0.72f; break;
            case EHKWeatherState::Mist: WeatherRainFactor=1.25f; break;
            case EHKWeatherState::SupernaturalFog: WeatherRainFactor=0.9f; break;
            default: WeatherRainFactor=0.75f; break;
        }
        TemperatureFactor=FMath::Clamp(1.0f+(Snapshot.TemperatureC-10.0f)*0.025f,0.5f,1.6f);
    }
    const float Evaporation=(0.00012f+Cell.Canopy*0.00008f)*Days*TemperatureFactor;
    const float RainRecharge=(0.00018f+Rain*0.00034f)*Days*WeatherRainFactor;
    Cell.Moisture=FMath::Clamp(Cell.Moisture+RainRecharge-Evaporation,0.02f,1.0f);
    if (UHKHydrologySubsystem* Hydrology = GetWorld() ? GetWorld()->GetSubsystem<UHKHydrologySubsystem>() : nullptr)
    {
        const FVector CellPosition((Cell.Grid.X + 0.5f) * CellSizeCm, (Cell.Grid.Y + 0.5f) * CellSizeCm, 0.0f);
        const FHKHydrologySample Water = Hydrology->SampleExistingAt(CellPosition);
        if (Water.bHasData) Cell.Moisture = FMath::Lerp(Cell.Moisture, Water.SoilMoisture, 0.35f);
    }
    Cell.Nutrients=FMath::Clamp(Cell.Nutrients+Days*(0.000015f-Cell.Biomass*0.000022f),0.02f,1.0f);
    if (Cell.Recovery>0.0f)
    {
        const float Recovery=FMath::Min(Cell.Recovery,Years);
        Cell.Health=FMath::Min(1.0f,Cell.Health+Recovery*0.08f);
        Cell.Biomass=FMath::Min(Cell.MaximumDensity,Cell.Biomass+Recovery*0.025f);
        Cell.Recovery=FMath::Max(0.0f,Cell.Recovery-Recovery);
    }
    const float Stress=(1.0f-Cell.Moisture)*0.22f+(1.0f-Cell.Nutrients)*0.12f;
    const float Growth=FMath::Max(0.0f,Cell.GrowthRatePercent/100.0f-Stress*0.04f)*Years;
    Cell.Biomass=FMath::Clamp(Cell.Biomass+Growth,0.0f,Cell.MaximumDensity);
    Cell.Canopy=FMath::Clamp(Cell.Canopy+Growth*0.62f,0.0f,1.0f);
    Cell.AgeYears+=Years;
    Cell.Health=FMath::Clamp(Cell.Health-Stress*Years*0.012f+Random.FRandRange(-0.00002f,0.00002f),0.0f,1.0f);
    if (Cell.AgeYears>Cell.LifespanYears*0.65f)
    {
        const float Senescence=FMath::Clamp((Cell.AgeYears/Cell.LifespanYears-0.65f)*0.12f,0.0f,0.12f);
        Cell.Health=FMath::Max(0.0f,Cell.Health-Years*Senescence);
    }
    if (Cell.Health<=0.03f)
    {
        Cell.Biomass=FMath::Max(0.0f,Cell.Biomass-Years*0.08f);
        Cell.Canopy=FMath::Max(0.0f,Cell.Canopy-Years*0.1f);
    }
}
