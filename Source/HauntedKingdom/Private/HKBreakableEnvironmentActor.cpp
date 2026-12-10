#include "HKBreakableEnvironmentActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "PhysicsEngine/BodyInstance.h"
#include "TimerManager.h"
#include "Sound/SoundBase.h"
#include "Particles/ParticleSystem.h"

AHKBreakableEnvironmentActor::AHKBreakableEnvironmentActor()
{
    PrimaryActorTick.bCanEverTick=false;
    SceneRoot=CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot")); SetRootComponent(SceneRoot);
    MainMesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MainMesh")); MainMesh->SetupAttachment(SceneRoot);
    MainMesh->SetCollisionProfileName(TEXT("BlockAll")); MainMesh->SetCanEverAffectNavigation(true);
}
float AHKBreakableEnvironmentActor::TakeDamage(float DamageAmount,FDamageEvent const& DamageEvent,AController* EventInstigator,AActor* DamageCauser)
{
    if (bBroken||DamageAmount<=0.0f) return 0.0f;
    const float Applied=FMath::Min(CurrentIntegrity,DamageAmount);
    CurrentIntegrity=FMath::Max(0.0f,CurrentIntegrity-Applied);
    if (CurrentIntegrity<=KINDA_SMALL_NUMBER) BreakApart(GetActorForwardVector());
    return Applied;
}
void AHKBreakableEnvironmentActor::ApplyImpact(FVector Impulse,FVector HitLocation,AActor* InstigatorActor)
{
    if (bBroken) return;
    const float Magnitude=Impulse.Size();
    if (Magnitude<MinimumBreakImpulse) return;
    const float Damage=FMath::Max(1.0f,(Magnitude-MinimumBreakImpulse)*ImpactDamageScale);
    CurrentIntegrity=FMath::Max(0.0f,CurrentIntegrity-Damage);
    if (CurrentIntegrity<=KINDA_SMALL_NUMBER) BreakApart((HitLocation-GetActorLocation()).GetSafeNormal()+Impulse.GetSafeNormal()*0.35f);
}
void AHKBreakableEnvironmentActor::BreakApart(FVector ImpulseDirection)
{
    if (bBroken) return;
    bBroken=true; CurrentIntegrity=0.0f;
    const FVector Direction=ImpulseDirection.IsNearlyZero()?GetActorForwardVector():ImpulseDirection.GetSafeNormal();
    if (MainMesh) { MainMesh->SetVisibility(false,true); MainMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); MainMesh->SetCanEverAffectNavigation(false); }
    if (bSpawnDebris) SpawnDebris(Direction);
    if (BreakEffect) UGameplayStatics::SpawnEmitterAtLocation(this,BreakEffect,GetActorTransform());
    if (BreakSound) UGameplayStatics::PlaySoundAtLocation(this,BreakSound,GetActorLocation());
    OnBreakPresentation(Direction); OnBroken.Broadcast(this);
}
void AHKBreakableEnvironmentActor::SpawnDebris(FVector Direction)
{
    if (!GetWorld()||DebrisMeshes.Num()==0) return;
    const FBoxSphereBounds Bounds=MainMesh?MainMesh->Bounds:FBoxSphereBounds(GetActorLocation(),FVector(40),50.0f);
    const int32 Count=FMath::Clamp(MaximumDebrisPieces,0,32);
    for (int32 Index=0;Index<Count;++Index)
    {
        UStaticMesh* Mesh=DebrisMeshes[Index%DebrisMeshes.Num()]; if (!Mesh) continue;
        const FVector Offset=FVector(FMath::FRandRange(-Bounds.BoxExtent.X,Bounds.BoxExtent.X),FMath::FRandRange(-Bounds.BoxExtent.Y,Bounds.BoxExtent.Y),FMath::FRandRange(-Bounds.BoxExtent.Z,Bounds.BoxExtent.Z));
        FTransform Transform(FRotator(FMath::FRandRange(-25,25),FMath::FRandRange(0,360),FMath::FRandRange(-25,25)),Bounds.Origin+Offset);
        AActor* Piece=GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),Transform);
        if (!Piece) continue;
        UStaticMeshComponent* Component=NewObject<UStaticMeshComponent>(Piece,TEXT("DebrisMesh"));
        Piece->SetRootComponent(Component); Component->SetStaticMesh(Mesh); Component->SetCollisionProfileName(TEXT("PhysicsActor"));
        Component->SetMobility(EComponentMobility::Movable); Component->RegisterComponent(); Component->SetSimulatePhysics(true);
        const FVector RandomKick=FVector(FMath::FRandRange(-0.5f,0.5f),FMath::FRandRange(-0.5f,0.5f),FMath::FRandRange(0.15f,1.0f));
        Component->AddImpulse((Direction+RandomKick).GetSafeNormal()*FMath::FRandRange(900.0f,2600.0f));
        Component->AddAngularImpulseInDegrees(FVector(FMath::FRandRange(-90000,90000),FMath::FRandRange(-90000,90000),FMath::FRandRange(-90000,90000)));
        Piece->SetLifeSpan(FMath::Max(1.0f,DebrisLifetime));
    }
}
void AHKBreakableEnvironmentActor::Repair()
{
    if (!bAllowRepair||!MainMesh) return;
    bBroken=false; CurrentIntegrity=FMath::Max(1.0f,MaximumIntegrity);
    MainMesh->SetVisibility(true,true); MainMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); MainMesh->SetCanEverAffectNavigation(true);
}
float AHKBreakableEnvironmentActor::GetIntegrityRatio() const { return MaximumIntegrity>0.0f?FMath::Clamp(CurrentIntegrity/MaximumIntegrity,0.0f,1.0f):0.0f; }
