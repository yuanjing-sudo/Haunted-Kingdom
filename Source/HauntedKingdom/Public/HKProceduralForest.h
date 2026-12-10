#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HKProceduralForest.generated.h"
class UHierarchicalInstancedStaticMeshComponent;
class USplineComponent;
class UHKWindResponseComponent;
UCLASS()
class HAUNTEDKINGDOM_API AHKProceduralForest:public AActor
{
 GENERATED_BODY()
public:
 AHKProceduralForest();
 UFUNCTION(CallInEditor,BlueprintCallable,Category="Generation") void GenerateForest();
 UFUNCTION(CallInEditor,BlueprintCallable,Category="Generation") void ClearForest();
protected:
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Generation") TObjectPtr<USceneComponent> SceneRoot;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Generation") TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Trees;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Generation") TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Rocks;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Generation") TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Pumpkins;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Generation|Navigation") TObjectPtr<USplineComponent> NavigationTrail;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Generation|Wind") TObjectPtr<UHKWindResponseComponent> WindResponse;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Generation|Meshes") TObjectPtr<UStaticMesh> TreeMesh;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Generation|Meshes") TObjectPtr<UStaticMesh> RockMesh;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Generation|Meshes") TObjectPtr<UStaticMesh> PumpkinMesh;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Generation|Layout",meta=(ClampMin="1",ClampMax="10000")) int32 InstanceCount=900;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Generation|Layout",meta=(ClampMin="100")) float Radius=6500.0f;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Generation|Layout",meta=(ClampMin="0")) float ClearRadius=900.0f;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Generation|Layout") int32 Seed=73129;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Generation|Layout",meta=(ClampMin="0.0")) float MinimumTreeSpacing=260.0f;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Generation|Navigation") bool bRespectNavigationTrail=true;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Generation|Navigation",meta=(ClampMin="0.0")) float NavigationClearanceRadius=420.0f;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Generation|Navigation") bool bTreesBlockNavigation=true;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Generation|Physics") bool bEnableTreeCollision=true;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Generation|Density",meta=(ClampMin="0",ClampMax="1")) float RockChance=0.22f;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Generation|Density",meta=(ClampMin="0",ClampMax="1")) float PumpkinChance=0.12f;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Generation|Density") float MinScale=0.75f;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Generation|Density") float MaxScale=1.65f;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Generation|Ground") bool bProjectToGround=true;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Generation|Ground",meta=(ClampMin="100")) float TraceStartHeight=5000.0f;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Generation|Ground",meta=(ClampMin="100")) float TraceDistance=12000.0f;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Generation|Ground",meta=(ClampMin="0",ClampMax="89")) float MaxSlopeDegrees=38.0f;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Generation|Ecology") bool bUseEcologySimulation=true;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Generation|Ecology",meta=(ClampMin="0.0",ClampMax="1.0")) float MinimumEcologySuitability=0.18f;
};