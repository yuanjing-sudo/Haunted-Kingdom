#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "HKDamageTrap.generated.h"
class UBoxComponent; class UStaticMeshComponent; class UPrimitiveComponent;
UCLASS()
class HAUNTEDKINGDOM_API AHKDamageTrap:public AActor
{
 GENERATED_BODY()
public: AHKDamageTrap();
protected:
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Trap") TObjectPtr<USceneComponent> SceneRoot;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Trap") TObjectPtr<UBoxComponent> Trigger;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Trap") TObjectPtr<UStaticMeshComponent> VisualMesh;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Trap") float Damage=25.0f;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Trap") float ResetSeconds=2.0f;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Trap") bool bOneShot=false;
 UFUNCTION() void OnTrapOverlap(UPrimitiveComponent*,AActor*,UPrimitiveComponent*,int32,bool,const FHitResult&);
private: bool bArmed=true; FTimerHandle ResetTimer; void Rearm();
};