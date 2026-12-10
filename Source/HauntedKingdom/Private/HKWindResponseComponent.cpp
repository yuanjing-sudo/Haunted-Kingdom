#include "HKWindResponseComponent.h"
#include "HKWindFieldSubsystem.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

UHKWindResponseComponent::UHKWindResponseComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickGroup = TG_DuringPhysics;
    PrimaryComponentTick.bStartWithTickEnabled = true;
}

void UHKWindResponseComponent::BeginPlay()
{
    Super::BeginPlay();
    if (!TargetComponent)
    {
        TargetComponent = Cast<UPrimitiveComponent>(GetOwner() ? GetOwner()->GetRootComponent() : nullptr);
    }
    RefreshMaterialBindings();
    ApplySample();
}

void UHKWindResponseComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    DynamicMaterials.Reset();
    Super::EndPlay(EndPlayReason);
}

void UHKWindResponseComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                              FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    AccumulatedTime += DeltaTime;
    if (AccumulatedTime < FMath::Max(0.01f, UpdateInterval)) return;
    AccumulatedTime = FMath::Fmod(AccumulatedTime, FMath::Max(0.01f, UpdateInterval));
    ApplySample();
}

void UHKWindResponseComponent::RefreshMaterialBindings()
{
    DynamicMaterials.Reset();
    if (!TargetComponent) return;
    const int32 Count = TargetComponent->GetNumMaterials();
    DynamicMaterials.Reserve(Count);
    for (int32 Index = 0; Index < Count; ++Index)
    {
        UMaterialInstanceDynamic* MID = TargetComponent->CreateAndSetMaterialInstanceDynamic(Index);
        DynamicMaterials.Add(MID);
    }
}

void UHKWindResponseComponent::SetResponseScale(float NewScale)
{
    ResponseScale = FMath::Clamp(NewScale, 0.0f, 5.0f);
    ApplySample();
}

void UHKWindResponseComponent::ApplySample()
{
    if (!GetWorld() || !TargetComponent) return;
    const UHKWindFieldSubsystem* Wind = GetWorld()->GetSubsystem<UHKWindFieldSubsystem>();
    if (!Wind) return;

    const FVector SamplePosition = bUseWorldPosition
        ? TargetComponent->Bounds.Origin : GetOwner()->GetActorLocation();
    const FHKWindSample Sample = Wind->SampleWindAt(SamplePosition);
    const FVector Direction = Sample.Direction.GetSafeNormal();
    const float Strength = Sample.SpeedCmPerSecond * ResponseScale;
    const FVector DirectionValue(Direction.X, Direction.Y, Direction.Z);

    for (UMaterialInstanceDynamic* Material : DynamicMaterials)
    {
        if (!IsValid(Material)) continue;
        Material->SetVectorParameterValue(DirectionParameter, FLinearColor(
            DirectionValue.X, DirectionValue.Y, DirectionValue.Z, 1.0f));
        Material->SetScalarParameterValue(StrengthParameter, Strength);
        Material->SetScalarParameterValue(GustParameter, Sample.Gust * ResponseScale);
        Material->SetScalarParameterValue(TurbulenceParameter, Sample.Turbulence);
        Material->SetScalarParameterValue(TimeParameter, Sample.TimeSeconds);
    }
}
