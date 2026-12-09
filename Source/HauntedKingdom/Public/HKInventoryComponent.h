#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HKInventoryComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FHKInventoryChanged, FName, ItemId, int32, NewCount);

UCLASS(ClassGroup=(HauntedKingdom), meta=(BlueprintSpawnableComponent))
class HAUNTEDKINGDOM_API UHKInventoryComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UHKInventoryComponent();

    UFUNCTION(BlueprintCallable, Category="Inventory")
    void AddItem(FName ItemId, int32 Amount = 1);

    UFUNCTION(BlueprintCallable, Category="Inventory")
    bool ConsumeItem(FName ItemId, int32 Amount = 1);

    UFUNCTION(BlueprintPure, Category="Inventory")
    int32 GetItemCount(FName ItemId) const;

    UFUNCTION(BlueprintPure, Category="Inventory")
    bool HasItem(FName ItemId, int32 Amount = 1) const;

    const TMap<FName, int32>& GetItemsSnapshot() const { return Items; }
    void ReplaceItems(const TMap<FName, int32>& NewItems);

    UPROPERTY(BlueprintAssignable, Category="Inventory")
    FHKInventoryChanged OnInventoryChanged;

private:
    UPROPERTY(VisibleAnywhere, SaveGame, Category="Inventory")
    TMap<FName, int32> Items;
};
