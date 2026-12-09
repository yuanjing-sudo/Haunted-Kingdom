#include "HKQuestTriggerActor.h"

#include "AHKCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/GameInstance.h"
#include "HKQuestSubsystem.h"

AHKQuestTriggerActor::AHKQuestTriggerActor()
{
    PrimaryActorTick.bCanEverTick = false;

    TriggerVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("QuestTriggerVolume"));
    SetRootComponent(TriggerVolume);
    TriggerVolume->SetBoxExtent(FVector(180.0f, 180.0f, 140.0f));
    TriggerVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    TriggerVolume->SetCollisionObjectType(ECC_WorldDynamic);
    TriggerVolume->SetCollisionResponseToAllChannels(ECR_Ignore);
    TriggerVolume->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    TriggerVolume->SetGenerateOverlapEvents(true);
    TriggerVolume->SetCanEverAffectNavigation(false);
}

void AHKQuestTriggerActor::BeginPlay()
{
    Super::BeginPlay();
    if (TriggerVolume)
    {
        TriggerVolume->OnComponentBeginOverlap.AddDynamic(this, &AHKQuestTriggerActor::HandleOverlap);
    }
}

void AHKQuestTriggerActor::HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
    UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
    const FHitResult& SweepResult)
{
    if ((bOneShot && bHasTriggered) || !Cast<AHKCharacter>(OtherActor))
    {
        return;
    }

    UGameInstance* GameInstance = GetGameInstance();
    UHKQuestSubsystem* Quests = GameInstance ? GameInstance->GetSubsystem<UHKQuestSubsystem>() : nullptr;
    if (!Quests)
    {
        UE_LOG(LogTemp, Warning, TEXT("HK Quest Trigger: no quest subsystem is available."));
        return;
    }

    if (Quests->AddObjectiveProgress(QuestId, ObjectiveId, FMath::Max(1, ProgressAmount)))
    {
        bHasTriggered = true;
        if (bOneShot && bDestroyAfterTrigger)
        {
            SetLifeSpan(0.1f);
        }
    }
}
