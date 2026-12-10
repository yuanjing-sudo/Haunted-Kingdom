#include "HKCheckpointActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "HKSaveSubsystem.h"
AHKCheckpointActor::AHKCheckpointActor()
{
    CheckpointMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CheckpointMesh"));
    CheckpointMesh->SetupAttachment(SceneRoot);
    CheckpointMesh->SetCollisionProfileName(TEXT("BlockAll"));
    InteractionPrompt = FText::FromString(TEXT("Activate checkpoint"));
}
void AHKCheckpointActor::Interact_Implementation(AActor* InteractingActor)
{
    if (bSaveOnlyOnce && bHasSaved) return;
    UGameInstance* Instance = GetGameInstance();
    UHKSaveSubsystem* Saves = Instance ? Instance->GetSubsystem<UHKSaveSubsystem>() : nullptr;
    if (!Saves) return;
    bHasSaved = Saves->SaveCheckpoint(SaveSlot, 0);
    InteractionPrompt = bHasSaved
        ? FText::FromString(TEXT("Checkpoint saved"))
        : FText::FromString(TEXT("Checkpoint unavailable"));
}
FText AHKCheckpointActor::GetInteractionPrompt_Implementation() const
{
    if (bSaveOnlyOnce && bHasSaved) return FText::FromString(TEXT("Checkpoint saved"));
    return InteractionPrompt;
}