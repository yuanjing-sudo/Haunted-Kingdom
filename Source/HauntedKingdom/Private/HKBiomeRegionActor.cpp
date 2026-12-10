#include "HKBiomeRegionActor.h"
#include "Components/BoxComponent.h"
#include "PCGComponent.h"
#include "PCGGraph.h"
#include "PCGNode.h"
#include "PCGSettings.h"
#include "UObject/UnrealType.h"
#include "UObject/UObjectGlobals.h"
#include "HKBiomeDefinition.h"
#include "HKWorldSimulationSubsystem.h"
#include "HKForestEcologySubsystem.h"

AHKBiomeRegionActor::AHKBiomeRegionActor()
{
    PrimaryActorTick.bCanEverTick = false;
    RegionBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("BiomeBounds"));
    SetRootComponent(RegionBounds);
    RegionBounds->SetBoxExtent(RegionExtent);
    RegionBounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    RegionBounds->SetHiddenInGame(true);
    RegionBounds->SetCanEverAffectNavigation(false);

    PCGComponent = CreateDefaultSubobject<UPCGComponent>(TEXT("BiomePCG"));
    PCGComponent->SetupAttachment(RegionBounds);
}

void AHKBiomeRegionActor::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    if (RegionBounds)
    {
        RegionBounds->SetBoxExtent(RegionExtent);
    }
    ApplyBiomeConfiguration();
    if (bGenerateInEditor && BiomeDefinition && BiomeDefinition->GenerationGraph)
    {
        GenerateBiome();
    }
}

void AHKBiomeRegionActor::BeginPlay()
{
    Super::BeginPlay();
    if (BiomeDefinition)
    {
        if (UHKWorldSimulationSubsystem* Simulation = GetWorld() ? GetWorld()->GetSubsystem<UHKWorldSimulationSubsystem>() : nullptr)
        {
            FHKBiomeEcologyState Existing;
            if (!Simulation->GetBiomeState(BiomeDefinition->BiomeId, Existing))
                Simulation->RegisterBiome(BiomeDefinition->BiomeId, 0.52f, 0.0f);
        }
    }
    if (BiomeDefinition && BiomeDefinition->bGenerateAtRuntime)
    {
        RefreshEcologicalGeneration();
        if (bUseEcologyDrivenDensity && GetWorld())
            GetWorld()->GetTimerManager().SetTimer(EcologyRefreshTimer, this, &AHKBiomeRegionActor::RefreshEcologicalGeneration, FMath::Clamp(EcologyRefreshIntervalSeconds, 10.0f, 600.0f), true);
    }
}
void AHKBiomeRegionActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (UWorld* World = GetWorld()) World->GetTimerManager().ClearTimer(EcologyRefreshTimer);
    Super::EndPlay(EndPlayReason);
}
float AHKBiomeRegionActor::CalculateEcologicalDensityScale() const
{
    if (!BiomeDefinition || !GetWorld()) return 1.0f;
    float Health = 1.0f, Corruption = 0.0f, Moisture = 0.5f;
    if (const UHKWorldSimulationSubsystem* Simulation = GetWorld()->GetSubsystem<UHKWorldSimulationSubsystem>())
    {
        FHKBiomeEcologyState State;
        if (Simulation->GetBiomeState(BiomeDefinition->BiomeId, State))
        { Health = State.VegetationHealth; Corruption = State.Corruption; Moisture = State.Moisture; }
    }
    float SiteSuitability = 1.0f;
    if (UHKForestEcologySubsystem* Ecology = GetWorld()->GetSubsystem<UHKForestEcologySubsystem>())
    {
        const int32 Resolution = FMath::Clamp(EcologySampleGridResolution, 1, 5);
        const FVector Extent = RegionBounds ? RegionBounds->GetScaledBoxExtent() : FVector(1000.0f);
        float Total = 0.0f; int32 Count = 0;
        for (int32 Y = 0; Y < Resolution; ++Y) for (int32 X = 0; X < Resolution; ++X)
        {
            const float U = (static_cast<float>(X) + 0.5f) / Resolution * 2.0f - 1.0f;
            const float V = (static_cast<float>(Y) + 0.5f) / Resolution * 2.0f - 1.0f;
            const FVector Point = GetActorLocation() + GetActorRightVector() * (U * Extent.X * 0.8f) + GetActorForwardVector() * (V * Extent.Y * 0.8f);
            const FHKForestSiteSample Sample = Ecology->EvaluateSite(Point);
            if (Sample.bHasEcologyData) { Total += Sample.Suitability; ++Count; }
        }
        if (Count > 0) SiteSuitability = Total / static_cast<float>(Count);
    }
    return UHKBiomeDefinition::EvaluateEcologicalDensityScale(Health, Corruption, Moisture, SiteSuitability);
}
void AHKBiomeRegionActor::RefreshEcologicalGeneration()
{
    if (!BiomeDefinition || !BiomeDefinition->bGenerateAtRuntime) return;
    const float Scale = FMath::Clamp(bUseEcologyDrivenDensity ? CalculateEcologicalDensityScale() : 1.0f, 0.06f, 1.12f);
    if (LastEcologicalDensityScale >= 0.0f && FMath::Abs(Scale - LastEcologicalDensityScale) < FMath::Max(0.01f, EcologyRegenerationThreshold)) return;
    LastEcologicalDensityScale = Scale;
    ApplyBiomeConfiguration(Scale);
    if (PCGComponent)
    {
        PCGComponent->Generate(true);
        UE_LOG(LogTemp, Log, TEXT("HK Biome: regenerated %s at ecological density %.2f."), *GetName(), Scale);
    }
}

void AHKBiomeRegionActor::ApplyBiomeConfiguration(float EcologicalDensityScale)
{
    if (!PCGComponent || !BiomeDefinition || !BiomeDefinition->GenerationGraph)
    {
        return;
    }

    // Never edit the shared Data Asset graph: two regions can use the same
    // biome definition but have different density multipliers and seeds.
    const float SafeDensityMultiplier = FMath::Clamp(BiomeDefinition->DensityMultiplier * FMath::Clamp(EcologicalDensityScale, 0.06f, 1.12f), 0.0f, 4.0f);
    const bool bNeedsRuntimeClone = !RuntimeGraph ||
        RuntimeGraphSource != BiomeDefinition->GenerationGraph ||
        !FMath::IsNearlyEqual(RuntimeAppliedDensityMultiplier, SafeDensityMultiplier);

    if (bNeedsRuntimeClone)
    {
        RuntimeGraph = DuplicateObject<UPCGGraph>(
            BiomeDefinition->GenerationGraph, this,
            MakeUniqueObjectName(this, UPCGGraph::StaticClass(), TEXT("RuntimeBiomeGraph")));

        if (!RuntimeGraph)
        {
            UE_LOG(LogTemp, Error, TEXT("HK Biome: failed to create a per-region PCG graph instance for %s."),
                *GetName());
            PCGComponent->SetGraph(BiomeDefinition->GenerationGraph);
            return;
        }

        RuntimeGraphSource = BiomeDefinition->GenerationGraph;
        RuntimeAppliedDensityMultiplier = SafeDensityMultiplier;
    }
    if (bNeedsRuntimeClone)
    {
        RuntimeGraph->ForEachNode([SafeDensityMultiplier](UPCGNode* Node)
        {
        if (!Node) return true;
        UPCGSettings* Settings = Node->GetSettings();
        if (!Settings) return true;

        // Surface Sampler exposes PointsPerSquaredMeter. Reflection keeps this
        // bridge independent of a hard dependency on a specific PCG element
        // header while still changing the real native node setting.
        if (FFloatProperty* DensityProperty =
            FindFProperty<FFloatProperty>(Settings->GetClass(), TEXT("PointsPerSquaredMeter")))
        {
            const float BaseDensity = DensityProperty->GetPropertyValue_InContainer(Settings);
            DensityProperty->SetPropertyValue_InContainer(
                Settings, FMath::Max(0.0f, BaseDensity * SafeDensityMultiplier));
        }
            return true;
        });
    }

    PCGComponent->SetGraph(RuntimeGraph);

    // Give every biome type a reproducible random stream, while allowing
    // designers to create deterministic variants with SeedOffset.
    const uint32 BiomeHash = GetTypeHash(BiomeDefinition->BiomeId);
    // Quantise the region origin to one metre so small editor float noise does
    // not reshuffle a biome, while separately placed regions do not tile the
    // exact same random pattern across their bounds.
    const FVector RegionLocation = GetActorLocation();
    uint32 RegionHash = HashCombine(
        GetTypeHash(FMath::RoundToInt(RegionLocation.X / 100.0f)),
        GetTypeHash(FMath::RoundToInt(RegionLocation.Y / 100.0f)));
    RegionHash = HashCombine(RegionHash,
        GetTypeHash(FMath::RoundToInt(RegionLocation.Z / 100.0f)));
    const uint32 StableSeed = 73129u + HashCombine(BiomeHash, RegionHash) +
        static_cast<uint32>(BiomeDefinition->SeedOffset);
    PCGComponent->Seed = static_cast<int32>(StableSeed);
}

void AHKBiomeRegionActor::GenerateBiome()
{
    if (!BiomeDefinition)
    {
        UE_LOG(LogTemp, Warning, TEXT("HK Biome: %s has no Biome Definition assigned."), *GetName());
        return;
    }
    if (!BiomeDefinition->GenerationGraph)
    {
        UE_LOG(LogTemp, Warning, TEXT("HK Biome: %s has no PCG Graph assigned."), *BiomeDefinition->GetName());
        return;
    }
    ApplyBiomeConfiguration();
    if (PCGComponent)
    {
        PCGComponent->Generate(BiomeDefinition->bRegenerateWhenGraphChanges);
    }
}

void AHKBiomeRegionActor::ClearBiome()
{
    if (PCGComponent)
    {
        PCGComponent->CleanupLocal(true);
    }
}
