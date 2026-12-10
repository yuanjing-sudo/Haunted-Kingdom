#include "HKBatCreature.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Animation/AnimationAsset.h"
#include "Engine/World.h"
#include "TimerManager.h"

AHKBatCreature::AHKBatCreature()
{
    PrimaryActorTick.bCanEverTick = true;
    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("BatRoot"));
    SetRootComponent(SceneRoot);
    FlightCollision = CreateDefaultSubobject<USphereComponent>(TEXT("FlightCollision"));
    FlightCollision->SetupAttachment(SceneRoot);
    FlightCollision->InitSphereRadius(18.0f);
    FlightCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    FlightCollision->SetCollisionObjectType(ECC_Pawn);
    FlightCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
    FlightCollision->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
    BatMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("BatSkeletalMesh"));
    BatMesh->SetupAttachment(SceneRoot);
    BatMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    BatMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
    BatMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
}
void AHKBatCreature::BeginPlay()
{
    Super::BeginPlay();
    FlightCollision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SetState(EHKBatState::Perched);
    Play(PerchIdle, true);
    ScheduleGroom();
}
void AHKBatCreature::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    StateTime += DeltaSeconds;
    if (State == EHKBatState::TakingOff || State == EHKBatState::Flying || State == EHKBatState::Landing)
        UpdateFlight(DeltaSeconds);
}
void AHKBatCreature::SetState(EHKBatState NewState)
{
    State = NewState;
    StateTime = 0.0f;
}
void AHKBatCreature::Play(UAnimationAsset* Asset, bool bLoop)
{
    if (BatMesh && Asset) BatMesh->PlayAnimation(Asset, bLoop);
}
void AHKBatCreature::HangFrom(USceneComponent* Support, FVector WorldLocation, FRotator WorldRotation)
{
    if (!Support) return;
    GetWorldTimerManager().ClearTimer(GroomTimer);
    Velocity = FVector::ZeroVector;
    FlightCollision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    AttachToComponent(Support, FAttachmentTransformRules::KeepWorldTransform);
    SetActorLocation(WorldLocation);
    SetActorRotation(WorldRotation + HangingRotationOffset);
    RoostSupport = Support;
    SetState(EHKBatState::Hanging);
    Play(HangIdle ? HangIdle.Get() : PerchIdle.Get(), true);
    ScheduleGroom();
}
void AHKBatCreature::PerchAt(USceneComponent* Support, FVector WorldLocation, FRotator WorldRotation)
{
    if (!Support) return;
    GetWorldTimerManager().ClearTimer(GroomTimer);
    Velocity = FVector::ZeroVector;
    FlightCollision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    AttachToComponent(Support, FAttachmentTransformRules::KeepWorldTransform);
    SetActorLocation(WorldLocation);
    SetActorRotation(WorldRotation);
    RoostSupport = Support;
    SetState(EHKBatState::Perched);
    Play(PerchIdle, true);
    ScheduleGroom();
}
void AHKBatCreature::TakeOffTo(FVector Target)
{
    if (State == EHKBatState::Flying || State == EHKBatState::TakingOff || State == EHKBatState::Landing)
    {
        Destination = Target;
        if (State == EHKBatState::Landing)
        {
            SetState(EHKBatState::Flying);
            Play(FlyLoop, true);
        }
        return;
    }
    GetWorldTimerManager().ClearTimer(GroomTimer);
    DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
    RoostSupport.Reset();
    Destination = Target;
    Velocity = GetActorForwardVector() * 100.0f + FVector::UpVector * 80.0f;
    FlightCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    SetState(EHKBatState::TakingOff);
    Play(TakeOff ? TakeOff.Get() : FlyLoop.Get(), true);
}
void AHKBatCreature::UpdateFlight(float DeltaSeconds)
{
    if (DeltaSeconds <= SMALL_NUMBER) return;
    const FVector ToTarget = Destination - GetActorLocation();
    const float Distance = ToTarget.Size();
    if (Distance < 32.0f && State == EHKBatState::Landing)
    {
        Velocity = FVector::ZeroVector;
        FlightCollision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        SetState(EHKBatState::Perched);
        Play(PerchIdle, true);
        ScheduleGroom();
        return;
    }
    const FVector DesiredVelocity = ToTarget.GetSafeNormal() * CruiseSpeed;
    Velocity = FMath::VInterpTo(Velocity, DesiredVelocity, DeltaSeconds,
        Acceleration / FMath::Max(1.0f, CruiseSpeed));
    FHitResult Hit;
    AddActorWorldOffset(Velocity * DeltaSeconds, true, &Hit);
    if (Hit.IsValidBlockingHit())
        Velocity = FVector::VectorPlaneProject(Velocity, Hit.ImpactNormal) * 0.55f;
    if (!Velocity.IsNearlyZero())
        SetActorRotation(FMath::RInterpTo(GetActorRotation(), Velocity.ToOrientationRotator(), DeltaSeconds, TurnRate));
    if (Distance < 95.0f && State != EHKBatState::Landing)
    {
        SetState(EHKBatState::Landing);
        Play(Land ? Land.Get() : FlyLoop.Get(), true);
    }
    else if (State == EHKBatState::TakingOff && StateTime > 0.3f)
    {
        SetState(EHKBatState::Flying);
        Play(FlyLoop, true);
    }
}
void AHKBatCreature::ScheduleGroom()
{
    if (!GetWorld() || !Groom || (State != EHKBatState::Hanging && State != EHKBatState::Perched)) return;
    GetWorldTimerManager().SetTimer(GroomTimer, this, &AHKBatCreature::GroomOnce,
        FMath::FRandRange(5.0f, 13.0f), false);
}
void AHKBatCreature::GroomOnce()
{
    if (State != EHKBatState::Hanging && State != EHKBatState::Perched) return;
    Play(Groom, false);
    ScheduleGroom();
}
