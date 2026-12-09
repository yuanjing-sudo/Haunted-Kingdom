#include "HKInteractableActor.h"

AHKInteractableActor::AHKInteractableActor()
{
    PrimaryActorTick.bCanEverTick = false;
    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);
    InteractionPrompt = FText::FromString(TEXT("Interact"));
}

void AHKInteractableActor::Interact_Implementation(AActor* InteractingActor)
{
    UE_LOG(LogTemp, Log, TEXT("%s interacted with %s"),
        *GetNameSafe(InteractingActor), *GetName());
}

FText AHKInteractableActor::GetInteractionPrompt_Implementation() const
{
    return InteractionPrompt;
}