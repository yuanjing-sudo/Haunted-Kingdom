#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HKCastleDrainageOutlet.generated.h"
class UBoxComponent;
class USceneComponent;
/** Sump/drain outlet for crypts, courtyards and castle retaining walls. */
UCLASS(Blueprintable)
class HAUNTEDKINGDOM_API AHKCastleDrainageOutlet:public AActor
{
    GENERATED_BODY()
public:
    AHKCastleDrainageOutlet();
    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    UFUNCTION(BlueprintCallable,Category="Castle|Hydrology") void PumpStep();
protected:
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Castle") TObjectPtr<USceneComponent> SceneRoot;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Castle") TObjectPtr<UBoxComponent> CaptureBounds;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Castle|Hydrology",meta=(ClampMin="100")) float CaptureRadiusCm=650.0f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Castle|Hydrology",meta=(ClampMin="0")) float PumpRatePerStep=0.035f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Castle|Hydrology",meta=(ClampMin="0",ClampMax="1")) float RedirectFraction=0.92f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Castle|Hydrology") FVector OutletOffset=FVector(0,0,-260);
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Castle|Hydrology") FVector OutletDirection=FVector(1,0,0);
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Castle|Hydrology",meta=(ClampMin="0.1")) float PumpIntervalSeconds=1.0f;
private:
    FTimerHandle PumpTimer;
};
