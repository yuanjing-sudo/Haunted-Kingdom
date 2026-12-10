#include "HKInteractionComponent.h"
#include "HKInteractableInterface.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Controller.h"
#include "Engine/World.h"
UHKInteractionComponent::UHKInteractionComponent()
{
    PrimaryComponentTick.bCanEverTick=true; PrimaryComponentTick.TickInterval=0.06f;
}
void UHKInteractionComponent::TickComponent(float DeltaTime,ELevelTick TickType,FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime,TickType,ThisTickFunction); UpdateFocus();
}
bool UHKInteractionComponent::IsInteractable(AActor* Candidate) const
{
    return IsValid(Candidate)&&Candidate->GetClass()->ImplementsInterface(UHKInteractableInterface::StaticClass())
        &&IHKInteractableInterface::Execute_CanInteract(Candidate,GetOwner());
}
void UHKInteractionComponent::UpdateFocus()
{
    AActor* Owner=GetOwner(); UWorld* World=GetWorld(); if (!IsValid(Owner)||!World) { ClearFocus(); return; }
    FVector Start=Owner->GetActorLocation()+TraceOffset; FRotator Rotation=Owner->GetActorRotation();
    if (bTraceFromView)
    {
        if (APawn* Pawn=Cast<APawn>(Owner)) if (AController* Controller=Pawn->GetController()) Controller->GetPlayerViewPoint(Start,Rotation);
    }
    const FVector End=Start+Rotation.Vector()*InteractionDistance;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(HKInteractionTrace),true,Owner); FHitResult Hit;
    AActor* Candidate=World->LineTraceSingleByChannel(Hit,Start,End,TraceChannel,Params)?Hit.GetActor():nullptr;
    if (!IsInteractable(Candidate)) Candidate=nullptr;
    if (FocusedActor.Get()==Candidate) return;
    FocusedActor=Candidate; FocusedPrompt=Candidate?IHKInteractableInterface::Execute_GetInteractionPrompt(Candidate,Owner):FText::GetEmpty();
    OnFocusChanged.Broadcast(Candidate,FocusedPrompt);
}
bool UHKInteractionComponent::TryInteract()
{
    AActor* Target=FocusedActor.Get();
    if (!IsInteractable(Target)) { ClearFocus(); return false; }
    IHKInteractableInterface::Execute_Interact(Target,GetOwner());
    OnInteractionExecuted.Broadcast(Target); return true;
}
void UHKInteractionComponent::ClearFocus()
{
    if (!FocusedActor.IsValid()&&FocusedPrompt.IsEmpty()) return;
    FocusedActor.Reset(); FocusedPrompt=FText::GetEmpty(); OnFocusChanged.Broadcast(nullptr,FocusedPrompt);
}
