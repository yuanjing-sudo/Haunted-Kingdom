#include "HKNoiseSubsystem.h"
#include "Engine/World.h"
#include "TimerManager.h"

void UHKNoiseSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    if (UWorld* World = GetWorld())
        World->GetTimerManager().SetTimer(PruneTimer, this, &UHKNoiseSubsystem::PruneOldStimuli, 1.0f, true);
}
void UHKNoiseSubsystem::Deinitialize()
{
    if (UWorld* World = GetWorld()) World->GetTimerManager().ClearTimer(PruneTimer);
    RecentStimuli.Reset();
    OnNoise.Clear();
    Super::Deinitialize();
}
void UHKNoiseSubsystem::ReportNoise(AActor* Instigator, FVector Location, float Loudness, float Radius, EHKNoiseKind Kind, FName Tag)
{
    if (!GetWorld() || Radius <= 0.0f || Loudness <= 0.0f) return;
    FHKNoiseStimulus Stimulus;
    Stimulus.Location = Location;
    Stimulus.Loudness = FMath::Clamp(Loudness, 0.0f, 10.0f);
    Stimulus.Radius = FMath::Clamp(Radius, 0.0f, 20000.0f);
    Stimulus.Kind = Kind;
    Stimulus.Instigator = Instigator;
    Stimulus.Tag = Tag;
    Stimulus.WorldTime = GetWorld()->GetTimeSeconds();
    RecentStimuli.Add(Stimulus);
    if (RecentStimuli.Num() > 256)
        RecentStimuli.RemoveAt(0, RecentStimuli.Num() - 256, EAllowShrinking::No);
    OnNoise.Broadcast(Stimulus);
}
void UHKNoiseSubsystem::ReportActorNoise(AActor* Instigator, FVector Location, float Loudness, float Radius, EHKNoiseKind Kind, FName Tag)
{
    if (IsValid(Instigator)) ReportNoise(Instigator, Location, Loudness, Radius, Kind, Tag);
}
void UHKNoiseSubsystem::ReportActorNoise(AActor* Instigator, float Loudness, float Radius, EHKNoiseKind Kind, FName Tag)
{
    if (IsValid(Instigator)) ReportNoise(Instigator, Instigator->GetActorLocation(), Loudness, Radius, Kind, Tag);
}
void UHKNoiseSubsystem::QueryRecentStimuli(FVector Origin, float Radius, TArray<FHKNoiseStimulus>& OutStimuli) const
{
    OutStimuli.Reset();
    if (!GetWorld() || Radius <= 0.0f) return;
    const double Now = GetWorld()->GetTimeSeconds();
    for (const FHKNoiseStimulus& Stimulus : RecentStimuli)
    {
        if (Now - Stimulus.WorldTime > RetentionSeconds) continue;
        const float EffectiveRadius = FMath::Min(Radius, Stimulus.Radius);
        if (FVector::DistSquared(Origin, Stimulus.Location) <= FMath::Square(EffectiveRadius))
            OutStimuli.Add(Stimulus);
    }
}
void UHKNoiseSubsystem::PruneOldStimuli()
{
    if (!GetWorld()) return;
    const double Cutoff = GetWorld()->GetTimeSeconds() - RetentionSeconds;
    RecentStimuli.RemoveAll([Cutoff](const FHKNoiseStimulus& Item)
    {
        const bool bExpired = Item.WorldTime < Cutoff;
        const bool bDestroyedInstigator = Item.Instigator != nullptr && !IsValid(Item.Instigator);
        return bExpired || bDestroyedInstigator;
    });
}