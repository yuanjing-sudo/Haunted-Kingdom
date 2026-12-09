#include "HKDamageTrap.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
AHKDamageTrap::AHKDamageTrap(){PrimaryActorTick.bCanEverTick=false;SceneRoot=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));SetRootComponent(SceneRoot);Trigger=CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));Trigger->SetupAttachment(SceneRoot);Trigger->SetBoxExtent(FVector(100,100,45));Trigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));VisualMesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TrapVisual"));VisualMesh->SetupAttachment(SceneRoot);VisualMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);Trigger->OnComponentBeginOverlap.AddDynamic(this,&AHKDamageTrap::OnTrapOverlap);}
void AHKDamageTrap::OnTrapOverlap(UPrimitiveComponent*,AActor* Other,UPrimitiveComponent*,int32,bool,const FHitResult&){if(!bArmed||!Other||Other==this)return;bArmed=false;UGameplayStatics::ApplyDamage(Other,Damage,nullptr,this,UDamageType::StaticClass());if(bOneShot)return;GetWorldTimerManager().SetTimer(ResetTimer,this,&AHKDamageTrap::Rearm,FMath::Max(0.1f,ResetSeconds),false);}
void AHKDamageTrap::Rearm(){bArmed=true;}