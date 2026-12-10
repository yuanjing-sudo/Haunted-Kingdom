#include "HKHydrologySubsystem.h"
#include "HKWorldSimulationSubsystem.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"
void UHKHydrologySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);Accumulator=0.0f;Cursor=0;
    if(const UWorld* World=GetWorld()) WorldSeed=HashCombine(GetTypeHash(World->GetMapName()),18473);
}
void UHKHydrologySubsystem::Deinitialize(){Cells.Reset();CellKeys.Reset();PendingRunoff.Reset();Super::Deinitialize();}
TStatId UHKHydrologySubsystem::GetStatId() const{return RETURN_QUICK_DECLARE_CYCLE_STAT(UHKHydrologySubsystem,STATGROUP_Tickables);}
bool UHKHydrologySubsystem::IsTickable() const{return !IsTemplate()&&GetWorld()&&GetWorld()->IsGameWorld();}
void UHKHydrologySubsystem::Tick(float DeltaTime)
{
    if(!FMath::IsFinite(DeltaTime)||DeltaTime<=0.0f||CellKeys.IsEmpty())return;
    Accumulator+=FMath::Min(DeltaTime,0.5f);const float Step=FMath::Max(0.1f,StepSeconds);int32 Steps=0;
    while(Accumulator>=Step&&Steps<3)
    {
        Accumulator-=Step;float Intensity=0.0f;const float RainRate=GetWeatherRainRate(Intensity);
        const int32 Work=FMath::Min(FMath::Max(1,MaxCellsPerStep),CellKeys.Num());
        PendingRunoff.Reset();
        for(int32 I=0;I<Work;++I){const int32 K=(Cursor+I)%CellKeys.Num();if(FHKHydrologyCell* C=Cells.Find(CellKeys[K]))SimulateCell(*C,Step,RainRate*Intensity);}
        // Apply transfers only after this batch has been simulated. This avoids
        // iteration-order bias where a cell could receive and re-export water
        // during the same step merely because of its position in CellKeys.
        for(const TPair<FIntPoint,float>& Transfer:PendingRunoff)
            if(FHKHydrologyCell* Destination=Cells.Find(Transfer.Key))
                Destination->SurfaceWater=FMath::Clamp(Destination->SurfaceWater+Transfer.Value,0.0f,1.5f);
        Cursor=CellKeys.IsEmpty()?0:(Cursor+Work)%CellKeys.Num();++Steps;
    }
    if(Steps==3&&Accumulator>Step*3.0f)Accumulator=Step*3.0f;
}
FIntPoint UHKHydrologySubsystem::ToGrid(const FVector& P) const
{
    const float S=FMath::Max(200.0f,CellSizeCm);return FIntPoint(FMath::FloorToInt(P.X/S),FMath::FloorToInt(P.Y/S));
}
FHKHydrologyCell& UHKHydrologySubsystem::FindOrCreateCell(const FVector& P)
{
    const FIntPoint G=ToGrid(P);if(FHKHydrologyCell* Existing=Cells.Find(G))return *Existing;
    FHKHydrologyCell& C=Cells.FindOrAdd(G);C.Grid=G;
    C.RandomSeed=static_cast<int32>(HashCombine(HashCombine(GetTypeHash(G.X),GetTypeHash(G.Y)),GetTypeHash(WorldSeed)));
    FRandomStream R(C.RandomSeed);C.SoilMoisture=R.FRandRange(0.32f,0.68f);C.Compaction=R.FRandRange(0.0f,0.12f);C.ElevationCm=P.Z;
    if(bSampleTerrainElevation&&GetWorld())
    {
        FHitResult Hit;FCollisionQueryParams Params(SCENE_QUERY_STAT(HKHydrologyElevation),true);
        const FVector Start(P.X,P.Y,P.Z+TerrainTraceUpCm),End(P.X,P.Y,P.Z-TerrainTraceDownCm);
        if(GetWorld()->LineTraceSingleByChannel(Hit,Start,End,ECC_Visibility,Params))C.ElevationCm=Hit.ImpactPoint.Z;
    }
    CellKeys.Add(G);return C;
}
FHKHydrologySample UHKHydrologySubsystem::SampleAt(const FVector& P)
{
    FindOrCreateCell(P);
    return SampleExistingAt(P);
}
FHKHydrologySample UHKHydrologySubsystem::SampleExistingAt(const FVector& P) const
{
    FHKHydrologySample S;
    const FHKHydrologyCell* C=Cells.Find(ToGrid(P));
    if(!C)return S;
    S.SoilMoisture=C->SoilMoisture;S.SurfaceWater=C->SurfaceWater;S.Compaction=C->Compaction;S.ElevationCm=C->ElevationCm;
    S.FlowDirection=FVector(C->FlowDirection.X,C->FlowDirection.Y,0);S.FloodRisk=FMath::Clamp(C->SurfaceWater*1.8f+C->SoilMoisture*0.18f,0.0f,1.0f);S.bHasData=true;return S;
}
void UHKHydrologySubsystem::ApplyRainfall(const FVector& P,float Radius,float Amount)
{
    const float R=FMath::Max(0.0f,Radius),A=FMath::Max(0.0f,Amount);
    if(R<=KINDA_SMALL_NUMBER){FHKHydrologyCell& C=FindOrCreateCell(P);C.SurfaceWater=FMath::Clamp(C.SurfaceWater+A,0.0f,1.5f);return;}
    const float S=FMath::Max(200.0f,CellSizeCm);const int32 N=FMath::Clamp(FMath::CeilToInt(R/S)+1,1,13);
    const FIntPoint Center=ToGrid(P);
    for(int32 Y=-N;Y<=N;++Y)for(int32 X=-N;X<=N;++X)
    {
        const FIntPoint Grid=Center+FIntPoint(X,Y);
        const float MinX=Grid.X*S,MaxX=(Grid.X+1)*S,MinY=Grid.Y*S,MaxY=(Grid.Y+1)*S;
        const float ClosestX=FMath::Clamp(P.X,MinX,MaxX),ClosestY=FMath::Clamp(P.Y,MinY,MaxY);
        const float D=FVector::Dist2D(P,FVector(ClosestX,ClosestY,P.Z));if(D>R)continue;
        const FVector Q((Grid.X+0.5f)*S,(Grid.Y+0.5f)*S,P.Z);
        FHKHydrologyCell& C=FindOrCreateCell(Q);C.SurfaceWater=FMath::Clamp(C.SurfaceWater+A*(1.0f-D/FMath::Max(1.0f,R)),0.0f,1.5f);
    }
}
void UHKHydrologySubsystem::CaptureSaveData(TArray<FHKHydrologySaveCell>& OutCells,int32 MaxCells) const
{
    OutCells.Reset();
    TArray<FIntPoint> SortedKeys;
    Cells.GetKeys(SortedKeys);
    SortedKeys.Sort([](const FIntPoint& A,const FIntPoint& B)
    {
        return A.Y==B.Y?A.X<B.X:A.Y<B.Y;
    });
    const int32 Limit=FMath::Clamp(MaxCells,0,8192);
    OutCells.Reserve(FMath::Min(SortedKeys.Num(),Limit));
    for(int32 Index=0;Index<SortedKeys.Num()&&Index<Limit;++Index)
    {
        const FHKHydrologyCell* Cell=Cells.Find(SortedKeys[Index]);
        if(!Cell)continue;
        FHKHydrologySaveCell& Saved=OutCells.AddDefaulted_GetRef();
        Saved.Grid=Cell->Grid;Saved.SoilMoisture=Cell->SoilMoisture;
        Saved.SurfaceWater=Cell->SurfaceWater;Saved.Compaction=Cell->Compaction;
        Saved.ElevationCm=Cell->ElevationCm;Saved.Sediment=Cell->Sediment;
        Saved.FlowDirection=Cell->FlowDirection;Saved.RandomSeed=Cell->RandomSeed;
    }
}
void UHKHydrologySubsystem::RestoreSaveData(const TArray<FHKHydrologySaveCell>& SavedCells)
{
    Cells.Reset();CellKeys.Reset();PendingRunoff.Reset();Accumulator=0.0f;Cursor=0;
    const int32 RestoreLimit=FMath::Min(SavedCells.Num(),8192);
    for(int32 Index=0;Index<RestoreLimit;++Index)
    {
        const FHKHydrologySaveCell& Saved=SavedCells[Index];
        if(Cells.Contains(Saved.Grid)||!FMath::IsFinite(Saved.SoilMoisture)||
            !FMath::IsFinite(Saved.SurfaceWater)||!FMath::IsFinite(Saved.Compaction)||
            !FMath::IsFinite(Saved.ElevationCm)||!FMath::IsFinite(Saved.Sediment)||
            !FMath::IsFinite(Saved.FlowDirection.X)||!FMath::IsFinite(Saved.FlowDirection.Y))continue;
        FHKHydrologyCell Cell;
        Cell.Grid=Saved.Grid;Cell.SoilMoisture=FMath::Clamp(Saved.SoilMoisture,0.0f,1.0f);
        Cell.SurfaceWater=FMath::Clamp(Saved.SurfaceWater,0.0f,1.5f);
        Cell.Compaction=FMath::Clamp(Saved.Compaction,0.0f,1.0f);
        Cell.ElevationCm=Saved.ElevationCm;Cell.Sediment=FMath::Clamp(Saved.Sediment,0.0f,1.0f);
        Cell.FlowDirection=Saved.FlowDirection.GetClampedToMaxSize(1.0f);
        Cell.RandomSeed=Saved.RandomSeed;
        Cells.Add(Cell.Grid,Cell);CellKeys.Add(Cell.Grid);
    }
}

void UHKHydrologySubsystem::AddRunoff(const FVector& P,const FVector& Direction,float Amount)
{
    if(Amount<=0.0f)return;FHKHydrologyCell& C=FindOrCreateCell(P);C.SurfaceWater=FMath::Clamp(C.SurfaceWater+Amount,0.0f,1.5f);
    const FVector2D D(Direction.X,Direction.Y);if(!D.IsNearlyZero())C.FlowDirection=FMath::Lerp(C.FlowDirection,D.GetSafeNormal(),0.65f).GetSafeNormal();
}
float UHKHydrologySubsystem::DrainSurfaceWater(const FVector& P,float Radius,float MaximumAmount)
{
    const float R=FMath::Max(0.0f,Radius),Budget=FMath::Max(0.0f,MaximumAmount);if(Budget<=0.0f)return 0.0f;
    if(R<=KINDA_SMALL_NUMBER){FHKHydrologyCell& C=FindOrCreateCell(P);const float Take=FMath::Min(C.SurfaceWater,Budget);C.SurfaceWater-=Take;return Take;}
    const float S=FMath::Max(200.0f,CellSizeCm);const int32 N=FMath::Clamp(FMath::CeilToInt(R/S)+1,1,13);
    const FIntPoint Center=ToGrid(P);float Removed=0.0f;
    for(int32 Y=-N;Y<=N&&Removed<Budget;++Y)for(int32 X=-N;X<=N&&Removed<Budget;++X)
    {
        const FIntPoint Grid=Center+FIntPoint(X,Y);
        const float MinX=Grid.X*S,MaxX=(Grid.X+1)*S,MinY=Grid.Y*S,MaxY=(Grid.Y+1)*S;
        const float ClosestX=FMath::Clamp(P.X,MinX,MaxX),ClosestY=FMath::Clamp(P.Y,MinY,MaxY);
        if(FVector::Dist2D(P,FVector(ClosestX,ClosestY,P.Z))>R)continue;
        const FVector Q((Grid.X+0.5f)*S,(Grid.Y+0.5f)*S,P.Z);
        FHKHydrologyCell& C=FindOrCreateCell(Q);
        const float Take=FMath::Min(C.SurfaceWater,Budget-Removed);C.SurfaceWater-=Take;Removed+=Take;
    }
    return Removed;
}
void UHKHydrologySubsystem::ApplyCompaction(const FVector& P,float Radius,float Severity)
{
    const float R=FMath::Max(0.0f,Radius),V=FMath::Clamp(Severity,0.0f,1.0f),S=FMath::Max(200.0f,CellSizeCm);
    const int32 N=FMath::Clamp(FMath::CeilToInt(R/S)+1,1,13);
    const FIntPoint Center=ToGrid(P);
    for(int32 Y=-N;Y<=N;++Y)for(int32 X=-N;X<=N;++X)
    {
        const FIntPoint Grid=Center+FIntPoint(X,Y);
        const float MinX=Grid.X*S,MaxX=(Grid.X+1)*S,MinY=Grid.Y*S,MaxY=(Grid.Y+1)*S;
        const float ClosestX=FMath::Clamp(P.X,MinX,MaxX),ClosestY=FMath::Clamp(P.Y,MinY,MaxY);
        const float D=FVector::Dist2D(P,FVector(ClosestX,ClosestY,P.Z));if(D>R)continue;
        const FVector Q((Grid.X+0.5f)*S,(Grid.Y+0.5f)*S,P.Z);
        FHKHydrologyCell& C=FindOrCreateCell(Q);const float F=R>0?1.0f-D/R:1.0f;
        C.Compaction=FMath::Clamp(C.Compaction+V*F*0.35f,0.0f,1.0f);C.SoilMoisture=FMath::Clamp(C.SoilMoisture-V*F*0.08f,0.0f,1.0f);
    }
}
float UHKHydrologySubsystem::GetWeatherRainRate(float& OutIntensity) const
{
    OutIntensity=0.25f;const UHKWorldSimulationSubsystem* W=GetWorld()?GetWorld()->GetSubsystem<UHKWorldSimulationSubsystem>():nullptr;
    if(!W)return 0.00002f;const FHKWorldSnapshot S=W->GetSnapshot();OutIntensity=FMath::Clamp(S.WeatherIntensity,0.0f,1.0f);
    switch(S.Weather){case EHKWeatherState::Rain:return 0.00016f;case EHKWeatherState::HeavyRain:return 0.00034f;
    case EHKWeatherState::Storm:return 0.00052f;case EHKWeatherState::Snow:return 0.00007f;case EHKWeatherState::Mist:return 0.000025f;
    case EHKWeatherState::SupernaturalFog:return 0.000018f;default:return 0.000008f;}
}
void UHKHydrologySubsystem::SimulateCell(FHKHydrologyCell& C,float Dt,float RainRate)
{
    const float Rain=FMath::Max(0.0f,RainRate)*Dt;
    const float Infiltration=FMath::Min(C.SurfaceWater,InfiltrationRate*(1.0f-C.Compaction)*(0.35f+C.SoilMoisture)*Dt);
    const float Evaporation=EvaporationRate*(1.0f-C.Compaction)*Dt;
    C.SurfaceWater=FMath::Clamp(C.SurfaceWater+Rain-Infiltration-Evaporation,0.0f,1.5f);
    C.SoilMoisture=FMath::Clamp(C.SoilMoisture+Infiltration+Rain*0.18f-Evaporation*0.3f,0.0f,1.0f);
    const FIntPoint Neighbours[4]={C.Grid+FIntPoint(1,0),C.Grid+FIntPoint(-1,0),C.Grid+FIntPoint(0,1),C.Grid+FIntPoint(0,-1)};
    const FVector2D Directions[4]={FVector2D(1,0),FVector2D(-1,0),FVector2D(0,1),FVector2D(0,-1)};
    float LowestHead=C.ElevationCm+C.SurfaceWater*120.0f;FHKHydrologyCell* Lowest=nullptr;FVector2D Flow=FVector2D::ZeroVector;
    for(int32 I=0;I<4;++I)if(FHKHydrologyCell* N=Cells.Find(Neighbours[I]))
    {const float Head=N->ElevationCm+N->SurfaceWater*120.0f;if(Head<LowestHead){LowestHead=Head;Lowest=N;Flow=Directions[I];}}
    if(Lowest&&C.SurfaceWater>0.001f)
    {
        const float Difference=FMath::Max(0.0f,C.ElevationCm+C.SurfaceWater*120.0f-LowestHead);
        const float Transfer=FMath::Min(C.SurfaceWater*0.2f,Difference*0.000035f*Dt);
        C.SurfaceWater-=Transfer;PendingRunoff.FindOrAdd(Lowest->Grid)+=Transfer;
        C.FlowDirection=Flow;C.Sediment=FMath::Clamp(C.Sediment+Transfer*0.012f,0.0f,1.0f);
    }
    else C.FlowDirection=FMath::Lerp(C.FlowDirection,FVector2D::ZeroVector,FMath::Clamp(Dt*0.08f,0.0f,1.0f));
}
