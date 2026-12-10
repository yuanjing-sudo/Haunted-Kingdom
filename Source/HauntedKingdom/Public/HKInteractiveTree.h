#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HKInteractiveTree.generated.h"

class UStaticMeshComponent;
class USkeletalMeshComponent;
class USceneComponent;
class UPhysicsConstraintComponent;
class UPhysicalMaterial;
class UPrimitiveComponent;

/**
 * High-fidelity hero tree physics.
 *
 * Preferred path: a skeletal tree with a properly authored Physics Asset containing
 * trunk/limb bodies and constrained branch joints. The root body is attached to the
 * world through a breakable constraint; branch bodies articulate through their own
 * Physics Asset constraints. A static-mesh fallback still gets a constrained,
 * mass-configured trunk, but cannot bend individual branches.
 */
UCLASS(Blueprintable)
class HAUNTEDKINGDOM_API AHKInteractiveTree : public AActor
{
    GENERATED_BODY()

public:
    AHKInteractiveTree();

    UFUNCTION(BlueprintCallable, Category="Haunted Kingdom|Nature|Physics")
    void ApplyTreeImpact(float ImpactImpulseNs, FVector ImpactPoint, FVector ImpulseDirection);

    UFUNCTION(BlueprintCallable, Category="Haunted Kingdom|Nature|Physics")
    void RegrowTree();

    UFUNCTION(BlueprintPure, Category="Haunted Kingdom|Nature")
    bool IsTreeFallen() const { return bIsFallen; }

    UFUNCTION(BlueprintPure, Category="Haunted Kingdom|Nature|Physics")
    bool UsesArticulatedPhysics() const { return SkeletalTree != nullptr && SkeletalTree->GetSkeletalMeshAsset() != nullptr; }

    virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
        AController* EventInstigator, AActor* DamageCauser) override;

protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Tree")
    TObjectPtr<USceneComponent> SceneRoot;

    /** Fallback trunk mesh. Used only when SkeletalTree has no skeletal mesh assigned. */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Tree|Meshes")
    TObjectPtr<UStaticMeshComponent> Trunk;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Tree|Meshes")
    TObjectPtr<UStaticMeshComponent> Canopy;

    /** Assign a tree skeletal mesh with a multi-body Physics Asset for physically articulated branches. */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Tree|Meshes")
    TObjectPtr<USkeletalMeshComponent> SkeletalTree;

    /** Breakable world joint at the root. Configure the skeletal Physics Asset's internal branch joints separately. */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Tree|Physics")
    TObjectPtr<UPhysicsConstraintComponent> RootConstraint;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Physics|Mass", meta=(ClampMin="1.0"))
    float TrunkMassKg = 450.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Physics|Mass", meta=(ClampMin="0.0"))
    float LinearDamping = 0.12f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Physics|Mass", meta=(ClampMin="0.0"))
    float AngularDamping = 0.8f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Physics|Root Joint", meta=(ClampMin="0.1", ClampMax="89.0"))
    float StandingLeanLimitDegrees = 7.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Physics|Root Joint", meta=(ClampMin="1.0"))
    float RootBreakTorque = 18000000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Physics|Root Joint", meta=(ClampMin="1.0"))
    float RootBreakForce = 9000000.0f;

    /** Impact is specified in N*s. Converted to Unreal's cm-based impulse units internally. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Physics|Impact", meta=(ClampMin="0.0"))
    float FallThresholdImpulseNs = 1800.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Physics|Impact", meta=(ClampMin="0.0"))
    float DamageToImpulseScale = 45.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Physics|Impact", meta=(ClampMin="0.0"))
    float ImpactImpulseMultiplier = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Physics|Impact")
    bool bEnableCollisionDrivenFelling = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Physics|Impact", meta=(ClampMin="0.0"))
    float CollisionImpulseThresholdNs = 2600.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Physics|Materials")
    TObjectPtr<UPhysicalMaterial> BarkPhysicalMaterial;

    /** Wind model uses SI air density/area/speed, then converts force to Unreal cm-kg-s units. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Wind")
    bool bEnablePhysicalWind = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Wind", meta=(ClampMin="0.0", ClampMax="1.0"))
    float WindExposure = 0.75f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Wind", meta=(ClampMin="0.0"))
    float CrownProjectedAreaM2 = 7.5f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Wind", meta=(ClampMin="0.0"))
    float DragCoefficient = 0.85f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Wind", meta=(ClampMin="0.0"))
    float BaseWindSpeedMps = 3.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Wind", meta=(ClampMin="0.0"))
    float GustAmplitudeMps = 5.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Wind", meta=(ClampMin="0.01"))
    float GustFrequencyHz = 0.12f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Wind")
    FVector PrevailingWindDirection = FVector(1.0f, 0.2f, 0.0f);

    /** Names must match bodies/bones in the assigned skeletal mesh Physics Asset. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Wind")
    TArray<FName> WindAffectedBones;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Navigation")
    bool bAffectNavigation = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Navigation")
    bool bBlockPawnWhenStanding = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Regrowth")
    bool bAllowRegrowth = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Tree|Regrowth", meta=(ClampMin="0.0"))
    float RegrowthDelay = 90.0f;

private:
    FTransform InitialTrunkTransform;
    FTransform InitialCanopyTransform;
    FTransform InitialSkeletalTransform;
    FTimerHandle RegrowthTimer;
    bool bIsFallen = false;
    bool bHasArticulatedRig = false;

    UFUNCTION()
    void HandlePhysicsHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
        UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit);

    void ConfigureRigidBody(UPrimitiveComponent* Body);
    void ConfigureRootConstraint(UPrimitiveComponent* Body, FName BoneName);
    void ApplyWindForces(float DeltaSeconds);
    void BreakRootAndFall(float ImpactImpulseNs, const FVector& Point, const FVector& Direction);
    UPrimitiveComponent* GetActivePhysicsComponent() const;
};
