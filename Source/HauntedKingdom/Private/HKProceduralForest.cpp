#include "HKProceduralForest.h"
#include "HKForestEcologySubsystem.h"
#include "HKWindResponseComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "Components/SplineComponent.h"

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
 NavigationTrail=CreateDefaultSubobject<USplineComponent>(TEXT("NavigationTrail"));
 NavigationTrail->SetupAttachment(SceneRoot);
 WindResponse=CreateDefaultSubobject<UHKWindResponseComponent>(TEXT("ForestWindResponse"));
 WindResponse->SetTargetComponent(Trees);
 NavigationTrail->SetMobility(EComponentMobility::Static);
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
 Trees->SetCollisionEnabled(bEnableTreeCollision?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
 Trees->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
 Trees->SetCanEverAffectNavigation(bTreesBlockNavigation);
 Rocks->SetCollisionEnabled(bEnableTreeCollision?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
 Pumpkins->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Rocks->SetStaticMesh(RockMesh);
 Pumpkins->SetStaticMesh(PumpkinMesh);
 if(!TreeMesh) UE_LOG(LogTemp,Warning,TEXT("HK Forest: assign a tree mesh before generating."));
 UHKForestEcologySubsystem* Ecology = bUseEcologySimulation && GetWorld() ? GetWorld()->GetSubsystem<UHKForestEcologySubsystem>() : nullptr;
 FRandomStream Random(Seed);
 const FVector Origin=GetActorLocation();
 FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(HKForestGround),true,this);
 const float MinimumNormalZ=FMath::Cos(FMath::DegreesToRadians(MaxSlopeDegrees));
 int32 TreeCount=0,RockCount=0,PumpkinCount=0,EcologyRejected=0;
 const float CellSize=FMath::Max(100.0f,MinimumTreeSpacing);
 TMap<FIntPoint,TArray<FVector>> OccupiedCells;
 for(int32 Index=0;Index<InstanceCount;++Index)
 {
  const float Angle=Random.FRandRange(0.0f,2.0f*PI);
  const float Distance=FMath::Sqrt(Random.FRand())*Radius;
  const FVector2D Offset(FMath::Cos(Angle)*Distance,FMath::Sin(Angle)*Distance);
  if(Offset.Size()<ClearRadius) continue;
  FVector Position=Origin+FVector(Offset.X,Offset.Y,0.0f);
  if(bRespectNavigationTrail&&NavigationTrail&&NavigationTrail->GetNumberOfSplinePoints()>1)
  {
   const float Key=NavigationTrail->FindInputKeyClosestToWorldLocation(Position);
   const FVector TrailPoint=NavigationTrail->GetLocationAtSplineInputKey(Key,ESplineCoordinateSpace::World);
   if(FVector::Dist2D(Position,TrailPoint)<NavigationClearanceRadius) continue;
  }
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
  float EcologyScale=1.0f;
  float GroundVegetationDensity=1.0f;
  if(Ecology)
  {
   const FHKForestSiteSample Site=Ecology->EvaluateSite(Position);
   if(Site.bHasEcologyData)
   {
    if(Site.Suitability<MinimumEcologySuitability){++EcologyRejected;continue;}
    EcologyScale=Site.VegetationScale*Site.VegetationDensityScale;
    GroundVegetationDensity=Site.VegetationDensityScale;
   }
  }
  const FIntPoint Cell(FMath::FloorToInt(Position.X/CellSize),FMath::FloorToInt(Position.Y/CellSize));
  bool bTooClose=false;
  if(MinimumTreeSpacing>0.0f)
  {
   for(int32 Y=-1;Y<=1&&!bTooClose;++Y) for(int32 X=-1;X<=1&&!bTooClose;++X)
   {
    const TArray<FVector>* Neighbours=OccupiedCells.Find(Cell+FIntPoint(X,Y));
    if(Neighbours) for(const FVector& Existing:*Neighbours) if(FVector::DistSquared2D(Position,Existing)<FMath::Square(MinimumTreeSpacing)){bTooClose=true;break;}
   }
  }
  if(bTooClose) continue;
  OccupiedCells.FindOrAdd(Cell).Add(Position);
  const float Scale=Random.FRandRange(MinScale,MaxScale)*EcologyScale;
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
  if(PumpkinMesh&&Random.FRand()<PumpkinChance*GroundVegetationDensity)
  {
   const FVector PumpkinPosition=Position+FVector(Random.FRandRange(-120,120),Random.FRandRange(-120,120),8);
   const float PumpkinScale=Random.FRandRange(0.7f,1.25f);
   const FRotator PumpkinRotation(0,Random.FRandRange(0,360),0);
   Pumpkins->AddInstanceWorldSpace(FTransform(PumpkinRotation,PumpkinPosition,FVector(PumpkinScale)));
   ++PumpkinCount;
  }
 }
 UE_LOG(LogTemp,Log,TEXT("HK Forest: seed %d generated %d trees, %d rocks and %d pumpkins; %d sites rejected by ecology from %d candidates."),Seed,TreeCount,RockCount,PumpkinCount,EcologyRejected,InstanceCount);
}