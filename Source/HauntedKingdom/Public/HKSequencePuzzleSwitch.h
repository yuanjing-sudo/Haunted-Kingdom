#pragma once
#include "CoreMinimal.h"
#include "HKInteractableActor.h"
#include "HKSequencePuzzleSwitch.generated.h"
class AHKSequencePuzzleActor;
class UStaticMeshComponent;

/** Physical E-key-operated rune/lever that submits one symbol to a shared sequence puzzle. */
UCLASS(Blueprintable)
class HAUNTEDKINGDOM_API AHKSequencePuzzleSwitch : public AHKInteractableActor
{
    GENERATED_BODY()
public:
    AHKSequencePuzzleSwitch();
    virtual void Interact_Implementation(AActor* InteractingActor) override;
    virtual FText GetInteractionPrompt_Implementation() const override;
protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Puzzle")
    TObjectPtr<UStaticMeshComponent> SwitchMesh;
    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="Puzzle")
    TObjectPtr<AHKSequencePuzzleActor> Puzzle;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Puzzle")
    FName Symbol = NAME_None;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Puzzle")
    FText Prompt = FText::FromString(TEXT("Activate rune"));
};