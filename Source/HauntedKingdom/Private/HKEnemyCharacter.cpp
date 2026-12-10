#include "HKEnemyCharacter.h"
#include "HKHearingComponent.h"
#include "HKThreatMemoryComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "GameFramework/CharacterMovementComponent.h"

AHKEnemyCharacter::AHKEnemyCharacter()
{
    PrimaryActorTick.bCanEverTick = false;
    HearingSensor = CreateDefaultSubobject<UHKHearingComponent>(TEXT("HearingSensor"));
    ThreatMemory = CreateDefaultSubobject<UHKThreatMemoryComponent>(TEXT("ThreatMemory"));
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
    GetCharacterMovement()->MaxWalkSpeed = PatrolSpeed;
    GetCharacterMovement()->bUseControllerDesiredRotation = true;
    GetCharacterMovement()->RotationRate = FRotator(0.0f, 420.0f, 0.0f);
}
void AHKEnemyCharacter::BeginPlay()
{
    Super::BeginPlay();
    if (ThreatMemory) ThreatMemory->OnThreatStateChanged.AddDynamic(this, &AHKEnemyCharacter::HandleThreatStateChanged);
}
void AHKEnemyCharacter::SetInvestigating(bool bValue)
{
    bInvestigating = bValue;
    if (!bInvestigating && bAlert) SetAlertMovement(true);
}
void AHKEnemyCharacter::SetMovementProfile(float Walk, float Pursuit, float Search)
{
    PatrolSpeed = FMath::Max(0.0f, Walk);
    PursuitSpeed = FMath::Max(PatrolSpeed, Pursuit);
    SearchSpeed = FMath::Clamp(Search, PatrolSpeed, PursuitSpeed);
    SetAlertMovement(bAlert);
}
void AHKEnemyCharacter::SetAlertMovement(bool bAlertValue)
{
    bAlert = bAlertValue;
    float Speed = PatrolSpeed;
    if (bAlert) Speed = PursuitSpeed;
    else if (bInvestigating) Speed = SearchSpeed;
    GetCharacterMovement()->MaxWalkSpeed = Speed;
    OnEnemyAlertChanged(bAlert);
}
void AHKEnemyCharacter::SetAttackReady(bool bReady) { bAttackReady = bReady; }
void AHKEnemyCharacter::NotifyAttackStarted()
{
    bAttackReady = false;
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(AttackCooldownTimer);
        World->GetTimerManager().SetTimer(AttackCooldownTimer, this,
            &AHKEnemyCharacter::NotifyAttackFinished, FMath::Max(0.1f, AttackCooldown), false);
    }
}
void AHKEnemyCharacter::NotifyAttackFinished() { bAttackReady = true; }
void AHKEnemyCharacter::HandleThreatStateChanged(AActor* Suspect, EHKThreatState NewState, FVector)
{
    const bool bShouldAlert = NewState == EHKThreatState::Alerted;
    SetAlertMovement(bShouldAlert);
    if (NewState == EHKThreatState::Investigating || NewState == EHKThreatState::Curious) SetInvestigating(true);
    if (NewState == EHKThreatState::Lost || NewState == EHKThreatState::Unaware) SetInvestigating(false);
    if (bShouldAlert && bCanCallForHelp && IsValid(Suspect)) BroadcastAlertToNearbyEnemies(Suspect);
}
void AHKEnemyCharacter::BroadcastAlertToNearbyEnemies(AActor* Suspect)
{
    if (!GetWorld() || !IsValid(Suspect)) return;
    TArray<FOverlapResult> Results;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(HKEnemyAlert), false, this);
    const FCollisionShape Shape = FCollisionShape::MakeSphere(CallForHelpRadius);
    if (!GetWorld()->OverlapMultiByChannel(Results, GetActorLocation(), FQuat::Identity, ECC_Pawn, Shape, Params)) return;
    TSet<AHKEnemyCharacter*> Notified;
    for (const FOverlapResult& Result : Results)
    {
        AHKEnemyCharacter* Other = Cast<AHKEnemyCharacter>(Result.GetActor());
        if (!IsValid(Other) || Other == this || Notified.Contains(Other)) continue;
        Notified.Add(Other);
        if (Other->ThreatMemory) Other->ThreatMemory->AddVisualEvidence(Suspect, Suspect->GetActorLocation(), 0.32f);
    }
}
