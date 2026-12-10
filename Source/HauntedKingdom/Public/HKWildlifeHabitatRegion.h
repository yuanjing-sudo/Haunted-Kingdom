#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "HKWildlifeHabitatRegion.generated.h"
class UBoxComponent;
class UHKWildlifeHabitatProfile;

/** Authored habitat volume. Highest-priority containing region controls local species scoring. */
UCLASS(Blueprintable)
class HAUNTEDKINGDOM_API AHKWildlifeHabitatRegion:public AActor
{
    GENERATED_BODY()
public:
    AHKWildlifeHabitatRegion();
    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    bool ContainsPoint(const FVector& WorldPosition) const;
    int32 GetPriority() const{return Priority;}
    void AddHumanDisturbance(float Amount);
    UFUNCTION(BlueprintPure,Category="Habitat|Quality") float GetHumanDisturbance() const{return HumanDisturbance;}
    void RestoreHumanDisturbance(float Value);
    UFUNCTION(BlueprintPure, Category="Habitat|Identity") FGuid GetPersistentRegionId() const { return PersistentRegionId; }
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, SaveGame, Category="Habitat|Identity") FGuid PersistentRegionId;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Habitat|Identity") FName BiomeId=TEXT("CastleForest");
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Habitat|Identity") int32 Priority=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Habitat|Profiles") TArray<TObjectPtr<UHKWildlifeHabitatProfile>> Profiles;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Habitat|Quality",meta=(ClampMin="0",ClampMax="1")) float HabitatQuality=1.0f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Habitat|Quality",meta=(ClampMin="0",ClampMax="1")) float HumanDisturbance=0.0f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Habitat|Quality",meta=(ClampMin="0",ClampMax="1")) float ShelterFromWeather=0.4f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Habitat|Quality",meta=(ClampMin="0")) float DisturbanceRecoveryPerSecond=0.002f;
    FTimerHandle DisturbanceDecayTimer;
    void DecayDisturbance();
protected:
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Habitat") TObjectPtr<UBoxComponent> HabitatBounds;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Habitat|Bounds",meta=(ClampMin="100")) FVector BoundsExtent=FVector(3500,3500,1200);
};
