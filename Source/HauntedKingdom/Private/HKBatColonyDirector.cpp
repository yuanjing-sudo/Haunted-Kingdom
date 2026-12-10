#include "HKBatColonyDirector.h"
#include "HKBatColonySubsystem.h"
#include "Engine/World.h"
#include "HKBatCreature.h"
#include "Components/SceneComponent.h"
AHKBatColonyDirector::AHKBatColonyDirector()
{
    PrimaryActorTick.bCanEverTick=false;
    SceneRoot=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(SceneRoot);
}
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
    Colony->SetAppearanceAssets(BatSkeletalMesh,HangingAnimation,PerchedAnimation,
        TakeoffAnimation,FlightAnimation,LandingAnimation,GroomingAnimation);
    if(!CreatureClass)
    {
        UE_LOG(LogTemp,Warning,TEXT("HK Bat Colony Director %s has no CreatureClass; using native AHKBatCreature. Assign a Blueprint subclass only if custom behavior is required."),*GetName());
        CreatureClass=AHKBatCreature::StaticClass();
    }
    Colony->ConfigureColony(CreatureClass,DesiredPopulation,RandomSeed);
}
