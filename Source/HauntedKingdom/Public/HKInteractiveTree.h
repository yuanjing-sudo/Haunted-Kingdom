#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HKInteractiveTree.generated.h"

class UStaticMeshComponent;
class USceneComponent;
class UPrimitiveComponent;

/** A reusable tree prop that can receive gameplay impacts, fall under Chaos rigid-body physics and regrow. */
UCLASS(Blueprintable)
class HAUNTEDKINGDOM_API AHKInteractiveTree : public AActor
{
    GENERATED_BODY()
public:
    AHKInteractiveTree();
    UFUNCTION(BlueprintCallable, Category="Haunted Kingdom|Nature|Physics")
    void ApplyTreeImpact(float ImpactStrength, FVector ImpactPoint, FVector ImpulseDirection);
    UFUNCTION(BlueprintCallable, Category="Haunted Kingdom|Nature|Physics")
    void RegrowTree();
    UFUNCTION(BlueprintPure, Category="Haunted Kingdom|Nature")
    bool IsTreeFallen() const { return bIsFallen; }
    virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
        AController* EventInstigator, AActor* DamageCauser) override;

protected:
    virtual void BeginPlay() override;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Tree") TObjectPtr<USceneComponent> SceneRoot;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Tree|Meshes") TObjectPtr<UStaticMeshComponent> Trunk;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Tree|Meshes") TObjectPtr<UStaticMeshComponent> Canopy;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Physics", meta=(ClampMin="1.0")) float FallThreshold = 45.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Physics", meta=(ClampMin="0.0")) float ImpulseScale = 1.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Physics", meta=(ClampMin="0.0")) float MinimumImpulse = 12000.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Regrowth", meta=(ClampMin="0.0")) float RegrowthDelay = 90.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Navigation") bool bAffectNavigation = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Navigation") bool bBlockPawnWhenStanding = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Physics") bool bAllowRegrowth = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Physics") bool bCanBeKnockedDown = true;

private:
    FTransform InitialTrunkTransform;
    FTransform InitialCanopyTransform;
    FTimerHandle RegrowthTimer;
    bool bIsFallen = false;
    void FallTree(float Strength, const FVector& Point, const FVector& Direction);
};
