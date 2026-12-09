#include "HKProceduralForest.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/World.h"

AHKProceduralForest::AHKProceduralForest()
{
 PrimaryActorTick.bCanEverTick=false;
 SceneRoot=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
 SetRootComponent(SceneRoot);
 Trees=CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("TreeInstances"));
 Trees->SetupAttachment(SceneRoot);
 Rocks=CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("RockInstances"));
 Rocks->SetupAttachment(SceneRoot);
 Pumpkins=CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("PumpkinInstances"));
 Pumpkins->SetupAttachment(SceneRoot);
 Trees->SetMobility(EComponentMobility::Static);
 Rocks->SetMobility(EComponentMobility::Static);
 Pumpkins->SetMobility(EComponentMobility::Static);
}
void AHKProceduralForest::ClearForest()
{
 Trees->ClearInstances();
 Rocks->ClearInstances();
 Pumpkins->ClearInstances();
}
void AHKProceduralForest::GenerateForest()
{
 ClearForest();
 Trees->SetStaticMesh(TreeMesh);
 Rocks->SetStaticMesh(RockMesh);
 Pumpkins->SetStaticMesh(PumpkinMesh);
 if(!TreeMesh) UE_LOG(LogTemp,Warning,TEXT("HK Forest: assign a tree mesh before generating."));
 FRandomStream Random(Seed);
 const FVector Origin=GetActorLocation();
 FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(HKForestGround),true,this);
 const float MinimumNormalZ=FMath::Cos(FMath::DegreesToRadians(MaxSlopeDegrees));
 int32 TreeCount=0,RockCount=0,PumpkinCount=0;
 for(int32 Index=0;Index<InstanceCount;++Index)
 {
  const float Angle=Random.FRandRange(0.0f,2.0f*PI);
  const float Distance=FMath::Sqrt(Random.FRand())*Radius;
  const FVector2D Offset(FMath::Cos(Angle)*Distance,FMath::Sin(Angle)*Distance);
  if(Offset.Size()<ClearRadius) continue;
  FVector Position=Origin+FVector(Offset.X,Offset.Y,0.0f);
  FVector GroundNormal=FVector::UpVector;
  if(bProjectToGround)
  {
   FHitResult GroundHit;
   const FVector TraceStart=Position+FVector(0,0,TraceStartHeight);
   const FVector TraceEnd=TraceStart-FVector(0,0,TraceDistance);
   if(!GetWorld()||!GetWorld()->LineTraceSingleByChannel(GroundHit,TraceStart,TraceEnd,ECC_Visibility,QueryParams)) continue;
   if(GroundHit.ImpactNormal.Z<MinimumNormalZ) continue;
   Position=GroundHit.ImpactPoint;
   GroundNormal=GroundHit.ImpactNormal;
  }
  const float Scale=Random.FRandRange(MinScale,MaxScale);
  const float Yaw=FMath::DegreesToRadians(Random.FRandRange(0.0f,360.0f));
  const FQuat AlignToGround=FQuat::FindBetweenNormals(FVector::UpVector,GroundNormal);
  const FQuat RandomYaw(FVector::UpVector,Yaw);
  const FQuat TreeRotation=AlignToGround*RandomYaw;
  if(TreeMesh)
  {
   Trees->AddInstanceWorldSpace(FTransform(TreeRotation,Position,FVector(Scale)));
   ++TreeCount;
  }
  if(RockMesh&&Random.FRand()<RockChance)
  {
   const FVector RockPosition=Position+FVector(Random.FRandRange(-180,180),Random.FRandRange(-180,180),0);
   const float RockScale=Random.FRandRange(0.5f,1.8f);
   const FRotator RockRotation(0,Random.FRandRange(0,360),0);
   Rocks->AddInstanceWorldSpace(FTransform(RockRotation,RockPosition,FVector(RockScale)));
   ++RockCount;
  }
  if(PumpkinMesh&&Random.FRand()<PumpkinChance)
  {
   const FVector PumpkinPosition=Position+FVector(Random.FRandRange(-120,120),Random.FRandRange(-120,120),8);
   const float PumpkinScale=Random.FRandRange(0.7f,1.25f);
   const FRotator PumpkinRotation(0,Random.FRandRange(0,360),0);
   Pumpkins->AddInstanceWorldSpace(FTransform(PumpkinRotation,PumpkinPosition,FVector(PumpkinScale)));
   ++PumpkinCount;
  }
 }
 UE_LOG(LogTemp,Log,TEXT("HK Forest: seed %d generated %d trees, %d rocks and %d pumpkins from %d candidates."),Seed,TreeCount,RockCount,PumpkinCount,InstanceCount);
}