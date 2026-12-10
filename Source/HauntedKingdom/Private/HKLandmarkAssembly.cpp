#include "HKLandmarkAssembly.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "PCGComponent.h"
#include "PCGGraph.h"
#include "UObject/UObjectGlobals.h"

AHKLandmarkAssembly::AHKLandmarkAssembly()
{
    PrimaryActorTick.bCanEverTick = false;
    Tags.AddUnique(TEXT("PCG_BiomeExclusion"));
    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("LandmarkRoot"));
    SetRootComponent(SceneRoot);
    ProceduralDressingBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("ProceduralDressingBounds"));
    ProceduralDressingBounds->SetupAttachment(SceneRoot);
    ProceduralDressingBounds->SetBoxExtent(DressingBoundsExtent);
    ProceduralDressingBounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ProceduralDressingBounds->SetGenerateOverlapEvents(false);
    ProceduralDressingBounds->ComponentTags.Add(TEXT("HK.PCG.DressingBounds"));
    SurroundingPCG = CreateDefaultSubobject<UPCGComponent>(TEXT("SurroundingPCG"));
}

void AHKLandmarkAssembly::ClearLandmark()
{
    for (UStaticMeshComponent* C : GeneratedModuleComponents) if (IsValid(C)) C->DestroyComponent();
    GeneratedModuleComponents.Reset();
    for (USceneComponent* C : GeneratedAnchorComponents) if (IsValid(C)) C->DestroyComponent();
    GeneratedAnchorComponents.Reset();
    for (UBoxComponent* C : GeneratedProtectedZoneComponents) if (IsValid(C)) C->DestroyComponent();
    GeneratedProtectedZoneComponents.Reset();
}

void AHKLandmarkAssembly::BuildAuthoredModules()
{
    int32 MissingRequired = 0;
    for (const FHKLandmarkModule& Module : AuthoredModules)
    {
        if (!Module.Mesh)
        {
            if (Module.bRequiredHeroPiece)
            {
                ++MissingRequired;
                UE_LOG(LogTemp, Warning, TEXT("[%s] Required hero module '%s' has no Static Mesh assigned."),
                    *LandmarkId.ToString(), *Module.ModuleId.ToString());
            }
            continue;
        }
        const FName ComponentName = MakeUniqueObjectName(this, UStaticMeshComponent::StaticClass(),
            Module.ModuleId.IsNone() ? FName(TEXT("LandmarkModule")) : Module.ModuleId);
        UStaticMeshComponent* MeshComponent = NewObject<UStaticMeshComponent>(
            this, UStaticMeshComponent::StaticClass(), ComponentName, RF_Transactional);
        if (!MeshComponent) continue;
        MeshComponent->SetStaticMesh(Module.Mesh);
        MeshComponent->SetMobility(EComponentMobility::Static);
        MeshComponent->SetCollisionEnabled(Module.bEnableCollision ?
            ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
        MeshComponent->SetupAttachment(SceneRoot);
        MeshComponent->SetRelativeTransform(Module.RelativeTransform);
        AddInstanceComponent(MeshComponent);
        MeshComponent->RegisterComponent();
        GeneratedModuleComponents.Add(MeshComponent);
    }
    if (MissingRequired > 0)
        UE_LOG(LogTemp, Error, TEXT("[%s] Landmark assembly has %d missing required hero modules."),
            *LandmarkId.ToString(), MissingRequired);
}

void AHKLandmarkAssembly::BuildAnchors()
{
    for (const FHKLandmarkAnchor& Anchor : GameplayAndCinematicAnchors)
    {
        if (Anchor.AnchorId.IsNone()) continue;
        const FName ComponentName = MakeUniqueObjectName(this, USceneComponent::StaticClass(), Anchor.AnchorId);
        USceneComponent* C = NewObject<USceneComponent>(this, USceneComponent::StaticClass(), ComponentName, RF_Transactional);
        if (!C) continue;
        C->ComponentTags.Add(TEXT("HK.Landmark.Anchor"));
        C->ComponentTags.Add(Anchor.AnchorId);
        C->SetupAttachment(SceneRoot);
        C->SetRelativeTransform(Anchor.RelativeTransform);
        AddInstanceComponent(C);
        C->RegisterComponent();
        GeneratedAnchorComponents.Add(C);
    }
}

void AHKLandmarkAssembly::BuildProtectedZones()
{
    for (const FHKLandmarkProtectedZone& Zone : ProtectedZones)
    {
        const FName ComponentName = MakeUniqueObjectName(this, UBoxComponent::StaticClass(),
            Zone.ZoneId.IsNone() ? FName(TEXT("PCGProtectedZone")) : Zone.ZoneId);
        UBoxComponent* Box = NewObject<UBoxComponent>(this, UBoxComponent::StaticClass(), ComponentName, RF_Transactional);
        if (!Box) continue;
        Box->SetBoxExtent(Zone.HalfExtent);
        Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Box->SetGenerateOverlapEvents(false);
        Box->ComponentTags.Add(TEXT("HK.PCG.Exclusion"));
        Box->ComponentTags.Add(TEXT("BiomeExclusion"));
        if (!Zone.ZoneId.IsNone()) Box->ComponentTags.Add(Zone.ZoneId);
        Box->SetupAttachment(SceneRoot);
        Box->SetRelativeTransform(Zone.RelativeTransform);
        AddInstanceComponent(Box);
        Box->RegisterComponent();
        GeneratedProtectedZoneComponents.Add(Box);
    }
}

void AHKLandmarkAssembly::RebuildLandmark()
{
    ClearLandmark();
    ProceduralDressingBounds->SetBoxExtent(DressingBoundsExtent);
    BuildAuthoredModules();
    BuildAnchors();
    BuildProtectedZones();
    UE_LOG(LogTemp, Display, TEXT("[%s] Authored landmark rebuilt: %d modules, %d anchors, %d protected zones."),
        *LandmarkId.ToString(), GeneratedModuleComponents.Num(), GeneratedAnchorComponents.Num(),
        GeneratedProtectedZoneComponents.Num());
    if (bGenerateProceduralSurroundings) GenerateSurroundingDressing();
}

USceneComponent* AHKLandmarkAssembly::FindLandmarkAnchor(FName AnchorId) const
{
    for (USceneComponent* C : GeneratedAnchorComponents)
        if (IsValid(C) && C->ComponentTags.Contains(AnchorId)) return C;
    return nullptr;
}

void AHKLandmarkAssembly::GenerateSurroundingDressing()
{
    if (!SurroundingPCG || !SurroundingDressingGraph)
    {
        UE_LOG(LogTemp, Warning, TEXT("[%s] Assign a surrounding-dressing PCG graph before generating."),
            *LandmarkId.ToString());
        return;
    }
    ProceduralDressingBounds->SetBoxExtent(DressingBoundsExtent);
    SurroundingPCG->SetGraphLocal(SurroundingDressingGraph);
    SurroundingPCG->GenerateLocal(true);
    UE_LOG(LogTemp, Display, TEXT("[%s] Requested surrounding PCG generation."), *LandmarkId.ToString());
}
