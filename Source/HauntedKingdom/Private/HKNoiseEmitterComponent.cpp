#include "HKNoiseEmitterComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

UHKNoiseEmitterComponent::UHKNoiseEmitterComponent()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.TickGroup=TG_PostPhysics;
}

void UHKNoiseEmitterComponent::BeginPlay()
{
    Super::BeginPlay();
    if (UWorld* World=GetWorld()) NoiseSubsystem=World->GetSubsystem<UHKNoiseSubsystem>();
}

void UHKNoiseEmitterComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    NoiseSubsystem.Reset();
    Super::EndPlay(EndPlayReason);
}

void UHKNoiseEmitterComponent::TickComponent(float DeltaTime,ELevelTick TickType,FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime,TickType,ThisTickFunction);
    if (!bMovementNoiseEnabled||!GetOwner()) return;
    const ACharacter* Character=Cast<ACharacter>(GetOwner());
    if (!Character||!Character->GetCharacterMovement()) return;
    const UCharacterMovementComponent* Movement=Character->GetCharacterMovement();
    if (Movement->IsFalling()||Movement->IsSwimming()||Movement->IsFlying()) return;
    const float Speed=Movement->Velocity.Size2D();
    if (Speed<MinimumMovementSpeed) { StepAccumulator=0.0f; return; }
    StepAccumulator+=DeltaTime;
    const float Interval=FootstepInterval*FMath::Clamp(360.0f/FMath::Max(1.0f,Speed),0.55f,1.3f);
    if (StepAccumulator>=Interval)
    {
        StepAccumulator=FMath::Fmod(StepAccumulator,Interval);
        EmitMovementStep(Speed);
    }
}

void UHKNoiseEmitterComponent::EmitMovementStep(float Speed)
{
    const bool bSprinting=Speed>470.0f;
    EmitNoise(bSprinting?SprintLoudness:WalkingLoudness,
        bSprinting?SprintRadius:WalkingRadius,
        bSprinting?EHKNoiseKind::Sprint:EHKNoiseKind::Footstep);
}

void UHKNoiseEmitterComponent::EmitNoise(float Loudness,float Radius,EHKNoiseKind Kind,FName Tag)
{
    if (NoiseSubsystem.IsValid()&&GetOwner())
        NoiseSubsystem->ReportActorNoise(GetOwner(),Loudness,Radius,Kind,Tag);
}
