#include "HKChaosBreakableActor.h"
#include "Components/BoxComponent.h"
#include "Components/PrimitiveComponent.h"
AHKChaosBreakableActor::AHKChaosBreakableActor()
{
 PrimaryActorTick.bCanEverTick=false;
 SceneRoot=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
 SetRootComponent(SceneRoot);
 Trigger=CreateDefaultSubobject<UBoxComponent>(TEXT("BreakTrigger"));
 Trigger->SetupAttachment(SceneRoot);
 Trigger->SetBoxExtent(FVector(100.0f));
 Trigger->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
 Trigger->OnComponentBeginOverlap.AddDynamic(this,&AHKChaosBreakableActor::HandleTriggerOverlap);
}
void AHKChaosBreakableActor::BreakApart(FVector Origin,float Radius,float Strength)
{
 if(!FractureComponent)
 {
  UE_LOG(LogTemp,Warning,TEXT("HK Chaos: assign a Chaos Geometry Collection component to FractureComponent on %s."),*GetName());
  return;
 }
 FractureComponent->SetSimulatePhysics(true);
 FractureComponent->WakeAllRigidBodies();
 FractureComponent->AddRadialImpulse(Origin,FMath::Max(1.0f,Radius),FMath::Max(0.0f,Strength),ERadialImpulseFalloff::RIF_Linear,true);
}
void AHKChaosBreakableActor::ResetBreakable()
{
 if(FractureComponent)
 {
  FractureComponent->SetSimulatePhysics(false);
  FractureComponent->SetWorldTransform(GetActorTransform());
 }
}
void AHKChaosBreakableActor::HandleTriggerOverlap(UPrimitiveComponent*,AActor* Other,UPrimitiveComponent*,int32,bool,const FHitResult&)
{
 if(bBreakOnOverlap&&Other&&Other!=this) BreakApart(Other->GetActorLocation(),DefaultRadius,DefaultStrength);
}