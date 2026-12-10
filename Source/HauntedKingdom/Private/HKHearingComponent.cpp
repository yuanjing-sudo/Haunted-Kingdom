#include "HKHearingComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

UHKHearingComponent::UHKHearingComponent()
{
    PrimaryComponentTick.bCanEverTick=false;
}

void UHKHearingComponent::BeginPlay()
{
    Super::BeginPlay();
    if (UWorld* World=GetWorld())
    {
        NoiseSubsystem=World->GetSubsystem<UHKNoiseSubsystem>();
        if (NoiseSubsystem.IsValid())
            NoiseSubsystem->OnNoise.AddUObject(this,&UHKHearingComponent::HandleNoise);
    }
}

void UHKHearingComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (NoiseSubsystem.IsValid())
        NoiseSubsystem->OnNoise.RemoveAll(this);
    NoiseSubsystem.Reset();
    Super::EndPlay(EndPlayReason);
}

void UHKHearingComponent::SetHearingEnabled(bool bEnabled)
{
    bHearingEnabled=bEnabled;
}

float UHKHearingComponent::CalculatePerceivedStrength(const FHKNoiseStimulus& Stimulus) const
{
    const AActor* Owner=GetOwner();
    if (!Owner) return 0.0f;
    const FVector Origin=Owner->GetActorLocation();
    const FVector Delta=Stimulus.Location-Origin;
    const float Distance=Delta.Size();
    const float EffectiveRange=FMath::Min(HearingRange,Stimulus.Radius);
    if (Distance>=EffectiveRange||EffectiveRange<=KINDA_SMALL_NUMBER) return 0.0f;
    const float Normalized=1.0f-Distance/EffectiveRange;
    float Strength=Stimulus.Loudness*FMath::Square(Normalized);
    const FVector Forward=Owner->GetActorForwardVector();
    if (FVector::DotProduct(Forward,Delta.GetSafeNormal())<0.0f)
        Strength*=RearArcMultiplier;
    if (bUseOcclusionTrace&&GetWorld())
    {
        FCollisionQueryParams Params(SCENE_QUERY_STAT(HearingOcclusion),true,Owner);
        if (Stimulus.Instigator) Params.AddIgnoredActor(Stimulus.Instigator);
        FHitResult Hit;
        if (GetWorld()->LineTraceSingleByChannel(Hit,Origin,Stimulus.Location,ECC_Visibility,Params))
            Strength*=0.28f;
    }
    return Strength;
}

void UHKHearingComponent::HandleNoise(const FHKNoiseStimulus& Stimulus)
{
    if (!bHearingEnabled||!GetOwner()) return;
    if (bIgnoreInstigatorOwner&&Stimulus.Instigator==GetOwner()) return;
    const float Strength=CalculatePerceivedStrength(Stimulus);
    if (Strength>=MinimumPerceivedStrength)
        OnHeardNoise.Broadcast(Stimulus,Strength);
}
