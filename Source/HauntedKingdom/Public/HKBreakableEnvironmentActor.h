#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HKBreakableEnvironmentActor.generated.h"
class UStaticMeshComponent;\nclass UStaticMesh;\nclass USceneComponent;\nclass AController;\nclass AHKBreakableEnvironmentActor;\nstruct FDamageEvent;
class UParticleSystem;
class USoundBase;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHKEnvironmentBroken,AHKBreakableEnvironmentActor*,BrokenActor);

/** Reusable breakable prop for doors, barricades, crates, brittle stone and environmental set dressing. */
UCLASS(Blueprintable)
class HAUNTEDKINGDOM_API AHKBreakableEnvironmentActor : public AActor
{
    GENERATED_BODY()
public:
    AHKBreakableEnvironmentActor();
    virtual float TakeDamage(float DamageAmount,FDamageEvent const& DamageEvent,AController* EventInstigator,AActor* DamageCauser) override;
    UFUNCTION(BlueprintCallable,Category="Environment|Destruction") void ApplyImpact(FVector Impulse,FVector HitLocation,AActor* InstigatorActor=nullptr);
    UFUNCTION(BlueprintCallable,Category="Environment|Destruction") void BreakApart(FVector ImpulseDirection=FVector::ZeroVector);
    UFUNCTION(BlueprintCallable,Category="Environment|Destruction") void Repair();
    UFUNCTION(BlueprintPure,Category="Environment|Destruction") float GetIntegrityRatio() const;
    UPROPERTY(BlueprintAssignable,Category="Environment|Destruction") FHKEnvironmentBroken OnBroken;
    UFUNCTION(BlueprintImplementableEvent,Category="Environment|Destruction") void OnBreakPresentation(FVector Direction);
protected:
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly) TObjectPtr<USceneComponent> SceneRoot;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly) TObjectPtr<UStaticMeshComponent> MainMesh;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Destruction",meta=(ClampMin="1")) float MaximumIntegrity=100.0f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Destruction",meta=(ClampMin="0")) float ImpactDamageScale=0.025f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Destruction",meta=(ClampMin="0")) float MinimumBreakImpulse=18000.0f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Destruction") bool bSpawnDebris=true;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Destruction",meta=(ClampMin="0",ClampMax="32")) int32 MaximumDebrisPieces=8;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Destruction",meta=(ClampMin="0")) float DebrisLifetime=9.0f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Destruction") TArray<TObjectPtr<UStaticMesh>> DebrisMeshes;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Destruction") TObjectPtr<USoundBase> BreakSound;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Destruction") TObjectPtr<UParticleSystem> BreakEffect;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Destruction") bool bAllowRepair=false;
private:
    float CurrentIntegrity=100.0f;
    bool bBroken=false;
    void SpawnDebris(FVector Direction);
};
