#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HKBatRoostActor.generated.h"

class USceneComponent;
class UBoxComponent;

USTRUCT(BlueprintType)
struct FHKRoostSlot
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    FTransform LocalTransform = FTransform::Identity;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    bool bOccupied = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    int32 OccupantId = INDEX_NONE;
};

/**
 * Authored bat roost volume. Slots are deterministic and remain stable between
 * runs for a given seed, which keeps saved wildlife placement reproducible.
 */
UCLASS(Blueprintable)
class HAUNTEDKINGDOM_API AHKBatRoostActor : public AActor
{
    GENERATED_BODY()
public:
    AHKBatRoostActor();

    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void BeginPlay() override;

    UFUNCTION(BlueprintCallable, Category="Wildlife|Roost")
    void RebuildRoostSlots();

    UFUNCTION(BlueprintPure, Category="Wildlife|Roost")
    int32 GetAvailableSlotCount() const;

    UFUNCTION(BlueprintPure, Category="Wildlife|Roost")
    int32 GetSlotCount() const { return Slots.Num(); }

    UFUNCTION(BlueprintPure, Category="Wildlife|Roost")
    bool IsSlotAvailable(int32 Index) const;

    UFUNCTION(BlueprintPure, Category="Wildlife|Roost")
    bool GetWorldSlot(int32 Index, FTransform& OutTransform) const;

    UFUNCTION(BlueprintCallable, Category="Wildlife|Roost")
    bool ReserveSlot(int32 Index, int32 OccupantId);

    UFUNCTION(BlueprintCallable, Category="Wildlife|Roost")
    void ReleaseSlot(int32 Index, int32 OccupantId);

    UFUNCTION(BlueprintCallable, Category="Wildlife|Roost")
    void ReleaseAllSlots();

    UFUNCTION(BlueprintPure, Category="Wildlife|Roost")
    bool IsShelteredFromRain() const { return bShelteredFromRain; }

    UFUNCTION(BlueprintPure, Category="Wildlife|Roost")
    bool IsInsideCastle() const { return bInsideCastle; }

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Roost")
    TObjectPtr<USceneComponent> RoostRoot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Roost")
    TObjectPtr<UBoxComponent> RoostBounds;

protected:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Roost|Layout", meta=(ClampMin="1", ClampMax="64"))
    int32 SlotCount = 12;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Roost|Layout", meta=(ClampMin="10"))
    float SlotSpacing = 55.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Roost|Layout")
    FVector LocalSlotOrigin = FVector(0,0,80);

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Roost|Layout", meta=(ClampMin="0", ClampMax="1"))
    float VerticalJitter = 0.12f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Roost|Identity")
    int32 StableSeed = 1709;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Roost|Environment")
    bool bShelteredFromRain = true;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Roost|Environment")
    bool bInsideCastle = false;

private:
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Roost|Runtime", meta=(AllowPrivateAccess="true"))
    TArray<FHKRoostSlot> Slots;
};
