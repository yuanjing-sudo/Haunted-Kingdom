#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HKChaosBreakableActor.generated.h"
class UPrimitiveComponent;
class UBoxComponent;

/**
 * Reusable trigger/impulse controller for Chaos Geometry Collection assets.
 * Assign a GeometryCollectionComponent to FractureComponent in the editor or Blueprint.
 */
UCLASS(Blueprintable)
class HAUNTEDKINGDOM_API AHKChaosBreakableActor : public AActor
{
 GENERATED_BODY()
public:
 AHKChaosBreakableActor();
 UFUNCTION(BlueprintCallable, Category="Chaos Destruction") void BreakApart(FVector WorldOrigin, float Radius=450.0f, float Strength=180000.0f);
 UFUNCTION(BlueprintCallable, Category="Chaos Destruction") void ResetBreakable();
protected:
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Chaos Destruction") TObjectPtr<USceneComponent> SceneRoot;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Chaos Destruction") TObjectPtr<UBoxComponent> Trigger;
 UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="Chaos Destruction") TObjectPtr<UPrimitiveComponent> FractureComponent;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Chaos Destruction") bool bBreakOnOverlap=false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Chaos Destruction") float DefaultRadius=450.0f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Chaos Destruction") float DefaultStrength=180000.0f;
 UFUNCTION() void HandleTriggerOverlap(UPrimitiveComponent* OverlappedComponent,AActor* OtherActor,UPrimitiveComponent* OtherComponent,int32 OtherBodyIndex,bool bFromSweep,const FHitResult& SweepResult);
};