#include "HKPickupActor.h"
#include "HKCharacter.h"
#include "HKInventoryComponent.h"
#include "Components/StaticMeshComponent.h"
AHKPickupActor::AHKPickupActor(){Mesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PickupMesh"));Mesh->SetupAttachment(SceneRoot);Mesh->SetCollisionProfileName(TEXT("BlockAll"));InteractionPrompt=FText::FromString(TEXT("Collect"));}
void AHKPickupActor::Interact_Implementation(AActor* User){AHKCharacter* C=Cast<AHKCharacter>(User);UHKInventoryComponent* I=C?C->GetInventory():nullptr;if(!I||ItemId.IsNone()||Amount<=0)return;I->AddItem(ItemId,Amount);if(bDestroyOnPickup)Destroy();}