#include "HKInteractableInterface.h"
bool IHKInteractableInterface::CanInteract_Implementation(AActor*) const { return true; }
FText IHKInteractableInterface::GetInteractionPrompt_Implementation(AActor*) const { return FText::GetEmpty(); }
void IHKInteractableInterface::Interact_Implementation(AActor*) {}
