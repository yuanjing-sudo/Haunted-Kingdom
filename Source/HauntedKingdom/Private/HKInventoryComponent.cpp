#include "HKInventoryComponent.h"

UHKInventoryComponent::UHKInventoryComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UHKInventoryComponent::AddItem(FName ItemId, int32 Amount)
{
    if (ItemId.IsNone() || Amount <= 0) return;
    int32& Count = Items.FindOrAdd(ItemId);
    Count += Amount;
    OnInventoryChanged.Broadcast(ItemId, Count);
}

bool UHKInventoryComponent::ConsumeItem(FName ItemId, int32 Amount)
{
    if (Amount <= 0) return false;
    int32* Count = Items.Find(ItemId);
    if (!Count || *Count < Amount) return false;
    *Count -= Amount;
    const int32 Remaining = *Count;
    if (Remaining == 0) Items.Remove(ItemId);
    OnInventoryChanged.Broadcast(ItemId, Remaining);
    return true;
}

int32 UHKInventoryComponent::GetItemCount(FName ItemId) const
{
    const int32* Count = Items.Find(ItemId);
    return Count ? *Count : 0;
}

bool UHKInventoryComponent::HasItem(FName ItemId, int32 Amount) const
{
    return Amount > 0 && GetItemCount(ItemId) >= Amount;
}

void UHKInventoryComponent::ReplaceItems(const TMap<FName, int32>& NewItems)
{
    Items.Reset();
    for (const TPair<FName, int32>& Pair : NewItems)
    {
        if (!Pair.Key.IsNone() && Pair.Value > 0)
        {
            Items.Add(Pair.Key, Pair.Value);
        }
    }
    OnInventoryChanged.Broadcast(NAME_None, 0);
}
