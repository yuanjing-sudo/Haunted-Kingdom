#include "HKWindFieldSubsystem.h"
#include "HKWindZoneActor.h"
#include "Engine/World.h"

void UHKWindFieldSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    SimulationTime = 0.0f;
    if (const UWorld* World = GetWorld())
    {
        WorldSeed = HashCombine(GetTypeHash(World->GetMapName()), 73129u);
    }
}

void UHKWindFieldSubsystem::Deinitialize()
{
    RegisteredZones.Reset();
    Super::Deinitialize();
}

void UHKWindFieldSubsystem::Tick(float DeltaTime)
{
    if (!FMath::IsFinite(DeltaTime) || DeltaTime <= 0.0f) return;
    SimulationTime += FMath::Min(DeltaTime, 0.25f) * FMath::Max(0.0f, TimeScale);
    if ((FMath::FloorToInt(SimulationTime) & 7) == 0)
    {
        CompactZoneList();
    }
}

TStatId UHKWindFieldSubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UHKWindFieldSubsystem, STATGROUP_Tickables);
}

bool UHKWindFieldSubsystem::IsTickable() const
{
    return !IsTemplate() && GetWorld() && GetWorld()->IsGameWorld();
}

void UHKWindFieldSubsystem::SetGlobalWind(const FVector& Direction, float SpeedCmPerSecond,
                                          float GustAmplitude, float Turbulence)
{
    GlobalDirection = Direction.GetSafeNormal(FVector(1.0, 0.0, 0.0));
    GlobalSpeed = FMath::Clamp(SpeedCmPerSecond, 0.0f, 5000.0f);
    GlobalGustAmplitude = FMath::Clamp(GustAmplitude, 0.0f, 1.0f);
    GlobalTurbulence = FMath::Clamp(Turbulence, 0.0f, 1.0f);
}

void UHKWindFieldSubsystem::RegisterZone(AHKWindZoneActor* Zone)
{
    if (!IsValid(Zone)) return;
    RegisteredZones.RemoveAll([](const TObjectPtr<AHKWindZoneActor>& Item)
    {
        return !IsValid(Item.Get());
    });
    if (!RegisteredZones.Contains(Zone))
    {
        RegisteredZones.Add(Zone);
    }
}

void UHKWindFieldSubsystem::UnregisterZone(AHKWindZoneActor* Zone)
{
    RegisteredZones.Remove(Zone);
}

void UHKWindFieldSubsystem::CompactZoneList()
{
    RegisteredZones.RemoveAll([](const TObjectPtr<AHKWindZoneActor>& Item)
    {
        return !IsValid(Item.Get()) || Item->IsActorBeingDestroyed();
    });
}

float UHKWindFieldSubsystem::EvaluateGust(const FVector& Position, float PhaseOffset) const
{
    const float Period = FMath::Max(0.1f, GustPeriodSeconds);
    const float SpatialPhase = FVector::DotProduct(Position, FVector(0.00017f, 0.00011f, 0.00007f));
    const float T = (SimulationTime / Period) + PhaseOffset + SpatialPhase;
    const float Broad = 0.5f + 0.5f * FMath::Sin(T * 2.0f * PI);
    const float Detail = 0.5f + 0.5f * FMath::Sin(T * 2.0f * PI * 2.73f + 1.7f);
    const float Envelope = FMath::InterpEaseInOut(0.0f, 1.0f, Broad, 2.0f);
    return FMath::Clamp(Envelope * (0.72f + Detail * 0.28f), 0.0f, 1.0f);
}

FHKWindSample UHKWindFieldSubsystem::SampleWindAt(const FVector& WorldPosition) const
{
    FHKWindSample Result;
    Result.TimeSeconds = SimulationTime;
    Result.Direction = GlobalDirection.GetSafeNormal(FVector(1.0, 0.0, 0.0));
    Result.SpeedCmPerSecond = GlobalSpeed;
    Result.Gust = EvaluateGust(WorldPosition, 0.0f) * GlobalGustAmplitude;
    Result.Turbulence = GlobalTurbulence;

    int32 HighestPriority = INDEX_NONE;
    TArray<const AHKWindZoneActor*> Candidates;
    for (const TObjectPtr<AHKWindZoneActor>& Entry : RegisteredZones)
    {
        const AHKWindZoneActor* Zone = Entry.Get();
        if (!IsValid(Zone)) continue;
        const float Weight = Zone->GetDistanceWeight(WorldPosition);
        if (Weight <= 0.0f) continue;
        if (Zone->Priority > HighestPriority)
        {
            HighestPriority = Zone->Priority;
            Candidates.Reset();
        }
        if (Zone->Priority == HighestPriority)
        {
            Candidates.Add(Zone);
        }
    }

    if (Candidates.IsEmpty()) return Result;

    FVector DirectionSum = FVector::ZeroVector;
    float SpeedSum = 0.0f;
    float GustSum = 0.0f;
    float TurbulenceSum = 0.0f;
    float WeightSum = 0.0f;
    for (const AHKWindZoneActor* Zone : Candidates)
    {
        const float Weight = FMath::Max(KINDA_SMALL_NUMBER, Zone->GetDistanceWeight(WorldPosition));
        DirectionSum += Zone->GetWorldWindDirection() * Weight;
        SpeedSum += FMath::Clamp(Zone->SpeedCmPerSecond, 0.0f, 5000.0f) * Weight;
        GustSum += EvaluateGust(WorldPosition, Zone->PhaseOffset) *
                   FMath::Clamp(Zone->GustAmplitude, 0.0f, 1.0f) * Weight;
        TurbulenceSum += FMath::Clamp(Zone->Turbulence, 0.0f, 1.0f) * Weight;
        WeightSum += Weight;
    }

    if (WeightSum > KINDA_SMALL_NUMBER)
    {
        Result.Direction = DirectionSum.GetSafeNormal(Result.Direction);
        Result.SpeedCmPerSecond = SpeedSum / WeightSum;
        Result.Gust = GustSum / WeightSum;
        Result.Turbulence = TurbulenceSum / WeightSum;
        Result.DominantZonePriority = HighestPriority;
        Result.bInsideLocalZone = true;
    }
    return Result;
}
