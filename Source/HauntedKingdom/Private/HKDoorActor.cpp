#include "HKDoorActor.h"
#include "HKCharacter.h"
#include "HKInventoryComponent.h"
#include "Components/StaticMeshComponent.h"
AHKDoorActor::AHKDoorActor(){PrimaryActorTick.bCanEverTick=true;Hinge=CreateDefaultSubobject<USceneComponent>(TEXT("Hinge"));Hinge->SetupAttachment(SceneRoot);DoorMesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorMesh"));DoorMesh->SetupAttachment(Hinge);DoorMesh->SetCollisionProfileName(TEXT("BlockAll"));InteractionPrompt=FText::FromString(TEXT("Open / close"));}
void AHKDoorActor::BeginPlay(){Super::BeginPlay();ClosedYaw=Hinge->GetRelativeRotation().Yaw;TargetYaw=ClosedYaw;}
void AHKDoorActor::Tick(float Dt){Super::Tick(Dt);FRotator R=Hinge->GetRelativeRotation();R.Yaw=FMath::FInterpTo(R.Yaw,TargetYaw,Dt,MotionSpeed);Hinge->SetRelativeRotation(R);}
void AHKDoorActor::Interact_Implementation(AActor* User){if(bLocked){AHKCharacter* C=Cast<AHKCharacter>(User);UHKInventoryComponent* I=C?C->GetInventory():nullptr;if(!I||!I->HasItem(KeyItemId)){InteractionPrompt=FText::FromString(TEXT("Locked — a key is required"));return;}I->ConsumeItem(KeyItemId);bLocked=false;}bIsOpen=!bIsOpen;TargetYaw=ClosedYaw+(bIsOpen?OpenYaw:0.0f);InteractionPrompt=FText::FromString(bIsOpen?TEXT("Close"):TEXT("Open"));}