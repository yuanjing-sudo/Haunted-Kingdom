#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HKLandmarkAssembly.generated.h"

class UBoxComponent;
class UPCGComponent;
class UPCGGraphInterface;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;

USTRUCT(BlueprintType)
struct FHKLandmarkModule
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landmark") FName ModuleId = NAME_None;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landmark") TObjectPtr<UStaticMesh> Mesh = nullptr;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landmark") FTransform RelativeTransform = FTransform::Identity;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landmark") bool bRequiredHeroPiece = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landmark") bool bEnableCollision = true;
};

USTRUCT(BlueprintType)
struct FHKLandmarkAnchor
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landmark") FName AnchorId = NAME_None;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landmark") FTransform RelativeTransform = FTransform::Identity;
};

USTRUCT(BlueprintType)
struct FHKLandmarkProtectedZone
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landmark|PCG Protection") FName ZoneId = NAME_None;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landmark|PCG Protection") FTransform RelativeTransform = FTransform::Identity;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landmark|PCG Protection", meta=(ClampMin="50.0")) FVector HalfExtent = FVector(500.0, 500.0, 500.0);
};

/** Authored hero architecture with a separate, bounded PCG dressing pass. */
UCLASS(Blueprintable)
class HAUNTEDKINGDOM_API AHKLandmarkAssembly : public AActor
{
    GENERATED_BODY()
public:
    AHKLandmarkAssembly();
    UFUNCTION(CallInEditor, BlueprintCallable, Category="Haunted Kingdom|Landmark") void RebuildLandmark();
    UFUNCTION(CallInEditor, BlueprintCallable, Category="Haunted Kingdom|Landmark") void ClearLandmark();
    UFUNCTION(BlueprintPure, Category="Haunted Kingdom|Landmark") USceneComponent* FindLandmarkAnchor(FName AnchorId) const;
    UFUNCTION(CallInEditor, BlueprintCallable, Category="Haunted Kingdom|Landmark|PCG") void GenerateSurroundingDressing();

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Landmark") TObjectPtr<USceneComponent> SceneRoot;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Landmark|PCG") TObjectPtr<UBoxComponent> ProceduralDressingBounds;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Landmark|PCG") TObjectPtr<UPCGComponent> SurroundingPCG;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Landmark|Design") FName LandmarkId = TEXT("UnassignedLandmark");
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Landmark|Design", meta=(MultiLine=true)) FText DesignIntent;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landmark|Design") TArray<FHKLandmarkModule> AuthoredModules;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landmark|Gameplay") TArray<FHKLandmarkAnchor> GameplayAndCinematicAnchors;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landmark|PCG Protection") TArray<FHKLandmarkProtectedZone> ProtectedZones;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landmark|PCG") TObjectPtr<UPCGGraphInterface> SurroundingDressingGraph;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landmark|PCG") bool bGenerateProceduralSurroundings = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Landmark|PCG", meta=(ClampMin="100.0")) FVector DressingBoundsExtent = FVector(9000.0, 9000.0, 2500.0);
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> GeneratedModuleComponents;
    UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> GeneratedAnchorComponents;
    UPROPERTY(Transient) TArray<TObjectPtr<UBoxComponent>> GeneratedProtectedZoneComponents;
private:
    void BuildAuthoredModules();
    void BuildAnchors();
    void BuildProtectedZones();
};
