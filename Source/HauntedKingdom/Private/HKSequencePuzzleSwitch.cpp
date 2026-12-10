#include "HKSequencePuzzleSwitch.h"
#include "Components/StaticMeshComponent.h"
#include "HKSequencePuzzleActor.h"
AHKSequencePuzzleSwitch::AHKSequencePuzzleSwitch()
{
    SwitchMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SwitchMesh"));
    SwitchMesh->SetupAttachment(SceneRoot);
    SwitchMesh->SetCollisionProfileName(TEXT("BlockAll"));
    Prompt = FText::FromString(TEXT("Activate rune"));
}
void AHKSequencePuzzleSwitch::Interact_Implementation(AActor* InteractingActor)
{
    if (!IsValid(Puzzle) || Symbol.IsNone() || !IsValid(InteractingActor)) return;
    Puzzle->SubmitInput(Symbol, InteractingActor);
}
FText AHKSequencePuzzleSwitch::GetInteractionPrompt_Implementation() const
{
    if (!IsValid(Puzzle)) return FText::FromString(TEXT("Rune mechanism unavailable"));
    if (Puzzle->IsSolved()) return FText::FromString(TEXT("Rune mechanism solved"));
    return Prompt.IsEmpty()
        ? FText::Format(FText::FromString(TEXT("Activate {0}")), FText::FromName(Symbol))
        : Prompt;
}