#include "HKInventoryComponent.h"
UHKInventoryComponent::UHKInventoryComponent(){PrimaryComponentTick.bCanEverTick=false;}
void UHKInventoryComponent::AddItem(FName Id,int32 Amount){if(Id.IsNone()||Amount<=0)return;int32& Count=Items.FindOrAdd(Id);Count+=Amount;OnInventoryChanged.Broadcast(Id,Count);}
bool UHKInventoryComponent::ConsumeItem(FName Id,int32 Amount){if(Amount<=0)return false;int32* Count=Items.Find(Id);if(!Count||*Count<Amount)return false;*Count-=Amount;const int32 Left=*Count;if(Left==0)Items.Remove(Id);OnInventoryChanged.Broadcast(Id,Left);return true;}
int32 UHKInventoryComponent::GetItemCount(FName Id)const{const int32* Count=Items.Find(Id);return Count?*Count:0;}
bool UHKInventoryComponent::HasItem(FName Id,int32 Amount)const{return Amount>0&&GetItemCount(Id)>=Amount;}