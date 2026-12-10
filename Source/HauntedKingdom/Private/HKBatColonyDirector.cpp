#include "HKBatColonyDirector.h"
#include "HKBatColonySubsystem.h"
#include "Engine/World.h"
#include "HKBatCreature.h"
AHKBatColonyDirector::AHKBatColonyDirector(){PrimaryActorTick.bCanEverTick=false;}
void AHKBatColonyDirector::BeginPlay()
{
    Super::BeginPlay();
    if(bConfigureAtBeginPlay)ConfigureColonyNow();
}
void AHKBatColonyDirector::ConfigureColonyNow()
{
    UWorld* World=GetWorld();if(!World)return;
    UHKBatColonySubsystem* Colony=World->GetSubsystem<UHKBatColonySubsystem>();if(!Colony)return;
    Colony->SetHabitatContext(HabitatSpeciesId,HabitatBiomeId);
    if(!CreatureClass)
    {
        UE_LOG(LogTemp,Warning,TEXT("HK Bat Colony Director %s has no CreatureClass. Assign a Blueprint subclass with a skeletal mesh and animation assets."),*GetName());
        return;
    }
    Colony->ConfigureColony(CreatureClass,DesiredPopulation,RandomSeed);
}
