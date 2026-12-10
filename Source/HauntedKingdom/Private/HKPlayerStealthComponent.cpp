#include "HKPlayerStealthComponent.h"
#include "HKNoiseEmitterComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"

UHKPlayerStealthComponent::UHKPlayerStealthComponent()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.TickInterval=0.05f;
}
void UHKPlayerStealthComponent::BeginPlay()
{
    Super::BeginPlay();
    NoiseEmitter=GetOwner()?GetOwner()->FindComponentByClass<UHKNoiseEmitterComponent>():nullptr;
    RecalculateSignature();
}
void UHKPlayerStealthComponent::TickComponent(float DeltaTime,ELevelTick TickType,FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime,TickType,ThisTickFunction);
    UpdateAccumulator+=DeltaTime;
    if (UpdateAccumulator>=FMath::Max(0.02f,UpdateInterval))
    {
        UpdateAccumulator=0.0f;
        RecalculateSignature();
    }
}
void UHKPlayerStealthComponent::SetCoverFactor(float Value) { CoverFactor=FMath::Clamp(Value,0.0f,1.0f); RecalculateSignature(); }
void UHKPlayerStealthComponent::SetLightExposure(float Value) { LightExposure=FMath::Clamp(Value,0.0f,1.0f); RecalculateSignature(); }
void UHKPlayerStealthComponent::SetDisguiseModifier(float Value) { DisguiseModifier=FMath::Clamp(Value,0.1f,2.0f); RecalculateSignature(); }
void UHKPlayerStealthComponent::SetStealthEnabled(bool bValue) { bEnabled=bValue; RecalculateSignature(); }
void UHKPlayerStealthComponent::RecalculateSignature()
{
    FHKStealthSignature Next;
    ACharacter* Character=Cast<ACharacter>(GetOwner());
    const FVector Velocity=GetOwner()?GetOwner()->GetVelocity():FVector::ZeroVector;
    const float Speed=Velocity.Size2D();
    Next.bMoving=Speed>MovementSpeedThreshold;
    Next.bCrouched=Character&&Character->bIsCrouched;
    const bool bSprinting=Character&&Character->GetCharacterMovement()&&Speed>Character->GetCharacterMovement()->MaxWalkSpeed*0.78f;
    const float MovementVisual=Next.bCrouched?CrouchVisualMultiplier:(bSprinting?SprintVisualMultiplier:1.0f);
    const float MovementNoise=Next.bCrouched?CrouchNoiseMultiplier:(bSprinting?SprintNoiseMultiplier:(Next.bMoving?1.0f:0.35f));
    Next.CoverFactor=CoverFactor; Next.LightExposure=LightExposure;
    Next.VisualSignature=FMath::Clamp((1.0f-CoverFactor*0.72f)*(0.25f+0.75f*LightExposure)*MovementVisual*DisguiseModifier,0.04f,2.0f);
    Next.AcousticSignature=FMath::Clamp(MovementNoise*NoiseSignatureScale+0.1f,0.04f,2.0f);
    if (!bEnabled) { Next.VisualSignature=1.0f; Next.AcousticSignature=1.0f; }
    const bool bChanged=!FMath::IsNearlyEqual(Next.VisualSignature,Signature.VisualSignature,0.025f)
        ||!FMath::IsNearlyEqual(Next.AcousticSignature,Signature.AcousticSignature,0.025f)
        ||Next.bCrouched!=Signature.bCrouched||Next.bMoving!=Signature.bMoving;
    Signature=Next;
    if (bChanged) OnSignatureChanged.Broadcast(Signature);
}
