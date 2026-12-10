#include "HKCastleDrainageOutlet.h"
#include "HKHydrologySubsystem.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
AHKCastleDrainageOutlet::AHKCastleDrainageOutlet()
{
    PrimaryActorTick.bCanEverTick=false;
    SceneRoot=CreateDefaultSubobject<USceneComponent>(TEXT("DrainRoot"));SetRootComponent(SceneRoot);
    CaptureBounds=CreateDefaultSubobject<UBoxComponent>(TEXT("SumpCaptureBounds"));CaptureBounds->SetupAttachment(SceneRoot);
    CaptureBounds->SetBoxExtent(FVector(500,500,180));CaptureBounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    CaptureBounds->SetHiddenInGame(true);
}
void AHKCastleDrainageOutlet::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    if(CaptureBounds)CaptureBounds->SetBoxExtent(FVector(CaptureRadiusCm,CaptureRadiusCm,180.0f));
}
void AHKCastleDrainageOutlet::BeginPlay()
{
    Super::BeginPlay();
    if(GetWorld())GetWorldTimerManager().SetTimer(PumpTimer,this,&AHKCastleDrainageOutlet::PumpStep,
        FMath::Max(0.1f,PumpIntervalSeconds),true);
}
void AHKCastleDrainageOutlet::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    GetWorldTimerManager().ClearTimer(PumpTimer);Super::EndPlay(EndPlayReason);
}
void AHKCastleDrainageOutlet::PumpStep()
{
    UWorld* World=GetWorld();if(!World)return;
    UHKHydrologySubsystem* Hydrology=World->GetSubsystem<UHKHydrologySubsystem>();if(!Hydrology)return;
    const float Removed=Hydrology->DrainSurfaceWater(GetActorLocation(),CaptureRadiusCm,PumpRatePerStep);
    if(Removed<=KINDA_SMALL_NUMBER)return;
    const FVector Destination=GetActorLocation()+GetActorRotation().RotateVector(OutletOffset);
    Hydrology->AddRunoff(Destination,GetActorRotation().RotateVector(OutletDirection),Removed*RedirectFraction);
}
