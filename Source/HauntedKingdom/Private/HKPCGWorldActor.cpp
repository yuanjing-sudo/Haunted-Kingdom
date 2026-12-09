#include "HKPCGWorldActor.h"
#include "PCGComponent.h"
#include "PCGGraph.h"
AHKPCGWorldActor::AHKPCGWorldActor()
{
 PrimaryActorTick.bCanEverTick=false;
 PCGComponent=CreateDefaultSubobject<UPCGComponent>(TEXT("NativePCGComponent"));
 SetRootComponent(PCGComponent);
}
void AHKPCGWorldActor::BeginPlay()
{
 Super::BeginPlay();
 if(bGenerateAtBeginPlay) GenerateWorld();
}
void AHKPCGWorldActor::GenerateWorld()
{
 if(!GenerationGraph)
 {
  UE_LOG(LogTemp,Warning,TEXT("HK PCG: assign a PCG Graph asset to %s before generating."),*GetName());
  return;
 }
 if(!PCGComponent) return;
 PCGComponent->SetGraph(GenerationGraph);
 PCGComponent->Generate(bRegenerateOnGraphChange);
}
void AHKPCGWorldActor::CleanupGeneratedWorld()
{
 if(PCGComponent) PCGComponent->CleanupLocal(true);
}