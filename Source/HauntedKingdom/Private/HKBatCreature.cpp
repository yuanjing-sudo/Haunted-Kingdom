#include "HKBatCreature.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Animation/AnimationAsset.h"
#include "Engine/SkeletalMesh.h"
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
    AnimationRandom.Initialize(static_cast<int32>(GetUniqueID()) ^ 0xBA71);
    IndividualSpeedScale = 1.0f + AnimationRandom.FRandRange(-IndividualSpeedVariation,IndividualSpeedVariation);
    FlightPhaseOffset = AnimationRandom.FRandRange(0.0f,2.0f*PI);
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
    const bool bNeedsFlightTick = NewState == EHKBatState::TakingOff ||
        NewState == EHKBatState::Flying || NewState == EHKBatState::Landing;
    SetActorTickEnabled(bNeedsFlightTick);
    if (!bNeedsFlightTick) PreviousBobOffset = 0.0f;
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
void AHKBatCreature::ConfigureAppearance(USkeletalMesh* Mesh,UAnimationAsset* Hanging,UAnimationAsset* Perched,
    UAnimationAsset* Takeoff,UAnimationAsset* Flying,UAnimationAsset* Landing,UAnimationAsset* Grooming)
{
    if(Mesh&&BatMesh)BatMesh->SetSkeletalMesh(Mesh);
    if(Hanging)HangIdle=Hanging;
    if(Perched)PerchIdle=Perched;
    if(Takeoff)TakeOff=Takeoff;
    if(Flying)FlyLoop=Flying;
    if(Landing)Land=Landing;
    if(Grooming)Groom=Grooming;
    switch(State)
    {
        case EHKBatState::Hanging:Play(HangIdle?HangIdle.Get():PerchIdle.Get(),true);break;
        case EHKBatState::Perched:Play(PerchIdle,true);break;
        case EHKBatState::TakingOff:Play(TakeOff?TakeOff.Get():FlyLoop.Get(),true);break;
        case EHKBatState::Flying:Play(FlyLoop,true);break;
        case EHKBatState::Landing:Play(Land?Land.Get():FlyLoop.Get(),true);break;
    }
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
    PreviousBobOffset = 0.0f;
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
    const FVector DesiredVelocity = ToTarget.GetSafeNormal() * (CruiseSpeed * IndividualSpeedScale);
    Velocity = FMath::VInterpTo(Velocity, DesiredVelocity, DeltaSeconds,
        Acceleration / FMath::Max(1.0f, CruiseSpeed));
    FHitResult Hit;
    const float BobOffset = FMath::Sin((StateTime + FlightPhaseOffset) * 2.0f * PI * FlightBobFrequencyHz) * FlightBobAmplitudeCm;
    const float BobDelta = BobOffset - PreviousBobOffset;
    PreviousBobOffset = BobOffset;
    AddActorWorldOffset(Velocity * DeltaSeconds + FVector(0,0,BobDelta), true, &Hit);
    if (Hit.IsValidBlockingHit())
        Velocity = FVector::VectorPlaneProject(Velocity, Hit.ImpactNormal) * 0.55f;
    if (!Velocity.IsNearlyZero())
    {
        const FRotator DesiredRotation = Velocity.ToOrientationRotator();
        const float HeadingError = FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw,DesiredRotation.Yaw);
        const float Bank = FMath::Clamp(-HeadingError * 0.32f,-MaximumBankAngle,MaximumBankAngle);
        FRotator BankedRotation = DesiredRotation;
        BankedRotation.Roll = Bank;
        SetActorRotation(FMath::RInterpTo(GetActorRotation(),BankedRotation,DeltaSeconds,TurnRate));
    }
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
        AnimationRandom.FRandRange(5.0f, 13.0f), false);
}
void AHKBatCreature::GroomOnce()
{
    if (State != EHKBatState::Hanging && State != EHKBatState::Perched) return;
    Play(Groom, false);
    ScheduleGroom();
}
