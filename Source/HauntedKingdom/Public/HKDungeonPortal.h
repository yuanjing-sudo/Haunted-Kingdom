#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HKDungeonPortal.generated.h"
class UBoxComponent; class UPrimitiveComponent;
UCLASS()
class HAUNTEDKINGDOM_API AHKDungeonPortal:public AActor
{
 GENERATED_BODY()
public: AHKDungeonPortal();
protected:
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Portal") TObjectPtr<USceneComponent> SceneRoot;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Portal") TObjectPtr<UBoxComponent> Trigger;
 UPROPERTY(EditInstanceOnly,BlueprintReadWrite,Category="Portal") TObjectPtr<AActor> Destination;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Portal") bool bUseDestinationRotation=true;
 UFUNCTION() void OnPortalOverlap(UPrimitiveComponent*,AActor*,UPrimitiveComponent*,int32,bool,const FHitResult&);
private: TSet<TWeakObjectPtr<AActor>> RecentlyTeleported;
};