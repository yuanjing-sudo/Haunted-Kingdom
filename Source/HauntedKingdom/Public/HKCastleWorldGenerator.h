#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HKCastleWorldGenerator.generated.h"

class UHierarchicalInstancedStaticMeshComponent;
class UStaticMesh;

/**
 * Editor-callable procedural castle + surrounding landscape blockout.
 * Uses Unreal's built-in basic meshes so it works before third-party assets
 * are imported. Replace the mesh slots with production modular meshes later.
 */
UCLASS(Blueprintable)
class HAUNTEDKINGDOM_API AHKCastleWorldGenerator : public AActor
{
    GENERATED_BODY()
public:
    AHKCastleWorldGenerator();
    UFUNCTION(CallInEditor, BlueprintCallable, Category="Haunted Kingdom|Generation")
    void GenerateCastleAndLandscape();
    UFUNCTION(CallInEditor, BlueprintCallable, Category="Haunted Kingdom|Generation")
    void ClearGeneratedWorld();

protected:
    UPROPERTY(VisibleAnywhere, Category="Generated Components") TObjectPtr<USceneComponent> SceneRoot;
    UPROPERTY(VisibleAnywhere, Category="Generated Components") TObjectPtr<UHierarchicalInstancedStaticMeshComponent> TerrainTiles;
    UPROPERTY(VisibleAnywhere, Category="Generated Components") TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Stonework;
    UPROPERTY(VisibleAnywhere, Category="Generated Components") TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Towers;
    UPROPERTY(VisibleAnywhere, Category="Generated Components") TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Roofs;
    UPROPERTY(VisibleAnywhere, Category="Generated Components") TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Windows;
    UPROPERTY(VisibleAnywhere, Category="Generated Components") TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Paths;
    UPROPERTY(VisibleAnywhere, Category="Generated Components") TObjectPtr<UHierarchicalInstancedStaticMeshComponent> LandscapeDetails;

    UPROPERTY(EditAnywhere, Category="Generation|Landscape", meta=(ClampMin="20", ClampMax="100"))
    int32 LandscapeResolution = 48;
    UPROPERTY(EditAnywhere, Category="Generation|Landscape", meta=(ClampMin="200", ClampMax="1000"))
    float LandscapeTileSize = 500.0f;
    UPROPERTY(EditAnywhere, Category="Generation|Landscape")
    float LandscapeHeight = 1800.0f;
    UPROPERTY(EditAnywhere, Category="Generation|Castle")
    float CastleHalfExtent = 5200.0f;
    UPROPERTY(EditAnywhere, Category="Generation|Castle")
    float WallHeight = 1500.0f;
    UPROPERTY(EditAnywhere, Category="Generation|Castle", meta=(ClampMin="4", ClampMax="32"))
    int32 WallSegmentsPerSide = 16;
    UPROPERTY(EditAnywhere, Category="Generation|Details", meta=(ClampMin="0", ClampMax="10000"))
    int32 DetailCandidates = 2400;
    UPROPERTY(EditAnywhere, Category="Generation")
    int32 Seed = 90517;

private:
    UPROPERTY() TObjectPtr<UStaticMesh> CubeMesh;
    UPROPERTY() TObjectPtr<UStaticMesh> CylinderMesh;
    UPROPERTY() TObjectPtr<UStaticMesh> ConeMesh;
    UPROPERTY() TObjectPtr<UStaticMesh> SphereMesh;
    void AddBox(UHierarchicalInstancedStaticMeshComponent* Component, const FVector& Location,
        const FVector& Scale, const FRotator& Rotation = FRotator::ZeroRotator);
    void BuildLandscape(FRandomStream& Random);
    void BuildCastle();
    void BuildDetails(FRandomStream& Random);
};
