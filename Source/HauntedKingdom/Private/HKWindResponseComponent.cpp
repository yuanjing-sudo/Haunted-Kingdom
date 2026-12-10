#include "HKWindResponseComponent.h"
#include "HKWindFieldSubsystem.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
UHKWindResponseComponent::UHKWindResponseComponent()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.TickGroup=TG_DuringPhysics;
    PrimaryComponentTick.bStartWithTickEnabled=true;
}
void UHKWindResponseComponent::BeginPlay()
{
    Super::BeginPlay();
    if (!TargetComponent) TargetComponent=Cast<UPrimitiveComponent>(GetOwner()?GetOwner()->GetRootComponent():nullptr);
    RefreshMaterialBindings();ApplySample();
}
void UHKWindResponseComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    DynamicMaterials.Reset();Super::EndPlay(EndPlayReason);
}
void UHKWindResponseComponent::TickComponent(float DeltaTime,ELevelTick TickType,FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime,TickType,ThisTickFunction);
    AccumulatedTime+=DeltaTime;
    const float Interval=FMath::Max(0.01f,UpdateInterval);
    if (AccumulatedTime<Interval) return;
    AccumulatedTime=FMath::Fmod(AccumulatedTime,Interval);ApplySample();
}
void UHKWindResponseComponent::SetTargetComponent(UPrimitiveComponent* NewTarget)
{
    if (TargetComponent==NewTarget) return;
    TargetComponent=NewTarget;
    if (HasBegunPlay()) RefreshMaterialBindings();
}
void UHKWindResponseComponent::RefreshMaterialBindings()
{
    DynamicMaterials.Reset();
    if (!TargetComponent) return;
    const int32 Count=TargetComponent->GetNumMaterials();
    DynamicMaterials.Reserve(Count);
    for (int32 Index=0;Index<Count;++Index)
        DynamicMaterials.Add(TargetComponent->CreateAndSetMaterialInstanceDynamic(Index));
}
void UHKWindResponseComponent::SetResponseScale(float NewScale)
{
    ResponseScale=FMath::Clamp(NewScale,0.0f,5.0f);ApplySample();
}
void UHKWindResponseComponent::ApplySample()
{
    if (!GetWorld()||!TargetComponent) return;
    const UHKWindFieldSubsystem* Wind=GetWorld()->GetSubsystem<UHKWindFieldSubsystem>();
    if (!Wind) return;
    const FVector Position=bUseWorldPosition?TargetComponent->Bounds.Origin:GetOwner()->GetActorLocation();
    const FHKWindSample Sample=Wind->SampleWindAt(Position);
    const FVector Direction=Sample.Direction.GetSafeNormal();
    for (UMaterialInstanceDynamic* Material:DynamicMaterials)
    {
        if (!IsValid(Material)) continue;
        Material->SetVectorParameterValue(DirectionParameter,FLinearColor(Direction.X,Direction.Y,Direction.Z,1.0f));
        Material->SetScalarParameterValue(StrengthParameter,Sample.SpeedCmPerSecond*ResponseScale);
        Material->SetScalarParameterValue(GustParameter,Sample.Gust*ResponseScale);
        Material->SetScalarParameterValue(TurbulenceParameter,Sample.Turbulence);
        Material->SetScalarParameterValue(TimeParameter,Sample.TimeSeconds);
    }
}
