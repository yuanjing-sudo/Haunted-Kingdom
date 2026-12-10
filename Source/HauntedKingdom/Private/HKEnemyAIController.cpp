#include "HKEnemyAIController.h"
#include "HKEnemyCharacter.h"
#include "HKThreatMemoryComponent.h"
#include "HKEnemySquadSubsystem.h"
#include "HKPlayerStealthComponent.h"
#include "NavigationSystem.h"
#include "Navigation/PathFollowingComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"

AHKEnemyAIController::AHKEnemyAIController() { PrimaryActorTick.bCanEverTick = false; }
void AHKEnemyAIController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);
    Enemy = Cast<AHKEnemyCharacter>(InPawn);
    HomeLocation = InPawn ? InPawn->GetActorLocation() : FVector::ZeroVector;
    PatrolIndex = INDEX_NONE;
    if (Enemy.IsValid() && Enemy->GetThreatMemory())
        Enemy->GetThreatMemory()->OnThreatStateChanged.AddDynamic(this, &AHKEnemyAIController::HandleThreatStateChanged);
    if (UWorld* World = GetWorld())
        World->GetTimerManager().SetTimer(BrainTimer, this, &AHKEnemyAIController::BrainUpdate, FMath::Max(0.05f, BrainUpdateInterval), true);
    if (PatrolRoute.Num() == 0 && GetWorld() && Enemy.IsValid())
    {
        TArray<AActor*> TaggedPoints;
        for (TActorIterator<AActor> It(GetWorld()); It; ++It)
            if (IsValid(*It) && It->ActorHasTag(TEXT("HKPatrolPoint"))) TaggedPoints.Add(*It);
        TaggedPoints.Sort([this](const AActor* A, const AActor* B)
        {
            if (!IsValid(A)) return false;
            if (!IsValid(B)) return true;
            return FVector::DistSquared(Enemy->GetActorLocation(), A->GetActorLocation())
                < FVector::DistSquared(Enemy->GetActorLocation(), B->GetActorLocation());
        });
        if (TaggedPoints.Num() > 1) SetPatrolRoute(TaggedPoints, true);
    }
    StartPatrol();
}
void AHKEnemyAIController::OnUnPossess()
{
    if (Enemy.IsValid() && Enemy->GetThreatMemory())
        Enemy->GetThreatMemory()->OnThreatStateChanged.RemoveDynamic(this, &AHKEnemyAIController::HandleThreatStateChanged);
    if (UWorld* World = GetWorld()) { World->GetTimerManager().ClearTimer(BrainTimer); World->GetTimerManager().ClearTimer(WaitTimer); }
    Enemy.Reset(); CurrentTarget.Reset(); Super::OnUnPossess();
}
void AHKEnemyAIController::SetPatrolRoute(const TArray<AActor*>& Route, bool bLoop)
{
    PatrolRoute.Reset(); for (AActor* Point : Route) if (IsValid(Point)) PatrolRoute.Add(Point);
    bLoopPatrol = bLoop; PatrolIndex = INDEX_NONE;
}
void AHKEnemyAIController::StartPatrol()
{
    if (!Enemy.IsValid()) return;
    if (PatrolRoute.Num() == 0) { SetBrainState(EHKEnemyBrainState::Dormant); return; }
    if (PatrolIndex == INDEX_NONE) PatrolIndex = 0;
    SetBrainState(EHKEnemyBrainState::Patrol); UpdatePatrol();
}
void AHKEnemyAIController::StopBrain()
{
    if (UWorld* World = GetWorld()) { World->GetTimerManager().ClearTimer(BrainTimer); World->GetTimerManager().ClearTimer(WaitTimer); }
    StopMovement(); SetBrainState(EHKEnemyBrainState::Dormant);
}
void AHKEnemyAIController::ForceInvestigate(FVector Location, float Duration)
{
    if (!Enemy.IsValid()) return;
    CurrentTarget.Reset(); InvestigationOrigin = Location; LastKnownTargetLocation = Location; bHasInvestigationPoint = true;
    SetBrainState(EHKEnemyBrainState::Investigate);
    MoveToLocation(Location, 85.0f, true, true, true, false);
    SearchEndsAt = GetWorld() ? GetWorld()->GetTimeSeconds() + FMath::Max(1.0f, Duration) : 0.0;
}
void AHKEnemyAIController::ForceReturnToPost()
{
    if (!Enemy.IsValid()) return;
    CurrentTarget.Reset(); SetBrainState(EHKEnemyBrainState::ReturnToPost);
    MoveToLocation(HomeLocation, 100.0f, true, true, true, false);
}
void AHKEnemyAIController::BrainUpdate()
{
    if (!Enemy.IsValid() || !GetWorld()) return;
    UpdatePerception();
    switch (BrainState)
    {
        case EHKEnemyBrainState::Patrol: UpdatePatrol(); break;
        case EHKEnemyBrainState::Investigate: UpdateInvestigation(); break;
        case EHKEnemyBrainState::Search: UpdateSearch(); break;
        case EHKEnemyBrainState::Pursue: UpdatePursuit(); break;
        case EHKEnemyBrainState::ReturnToPost:
            if (FVector::DistSquared(Enemy->GetActorLocation(), HomeLocation) < FMath::Square(140.0f)) StartPatrol();
            break;
        default: break;
    }
}
void AHKEnemyAIController::SetBrainState(EHKEnemyBrainState NewState)
{
    if (BrainState == NewState) return;
    const EHKEnemyBrainState Previous = BrainState; BrainState = NewState; OnBrainStateChanged(Previous, NewState);
    if (Enemy.IsValid())
    {
        Enemy->SetAlertMovement(NewState == EHKEnemyBrainState::Pursue);
        Enemy->SetInvestigating(NewState == EHKEnemyBrainState::Investigate || NewState == EHKEnemyBrainState::Search);
    }
}
bool AHKEnemyAIController::CanSeeActor(AActor* Target, float& OutConfidence) const
{
    OutConfidence = 0.0f;
    if (!Enemy.IsValid() || !IsValid(Target) || !GetWorld()) return false;
    const FVector Eye = Enemy->GetPawnViewLocation();
    const FVector TargetPoint = Target->GetActorLocation() + FVector(0,0,55.0f);
    const FVector Delta = TargetPoint - Eye; const float Distance = Delta.Size();
    if (Distance > SightRange || Distance <= KINDA_SMALL_NUMBER) return false;
    const float Dot = FVector::DotProduct(Enemy->GetActorForwardVector(), Delta / Distance);
    if (Dot < FMath::Cos(FMath::DegreesToRadians(SightHalfAngle))) return false;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(HKEnemyVision), true, Enemy.Get()); Params.AddIgnoredActor(this);
    FHitResult Hit;
    if (GetWorld()->LineTraceSingleByChannel(Hit, Eye, TargetPoint, SightTraceChannel, Params) && Hit.GetActor() != Target) return false;
    const float RangeFactor = 1.0f - FMath::Clamp(Distance / SightRange, 0.0f, 1.0f);
    const float AngleFactor = FMath::GetMappedRangeValueClamped(FVector2D(0.5f,1.0f), FVector2D(0.3f,1.0f), Dot);
    OutConfidence = FMath::Clamp(RangeFactor * 0.58f + AngleFactor * 0.42f, 0.12f, 1.0f);
    if (const UHKPlayerStealthComponent* Stealth=Target->FindComponentByClass<UHKPlayerStealthComponent>())
        OutConfidence *= Stealth->GetVisualDetectability();
    return OutConfidence >= 0.04f;
}
AActor* AHKEnemyAIController::FindVisiblePlayer(float& OutConfidence) const
{
    OutConfidence = 0.0f; ACharacter* Player = UGameplayStatics::GetPlayerCharacter(this, 0);
    float Confidence = 0.0f;
    if (IsValid(Player) && CanSeeActor(Player, Confidence)) { OutConfidence = Confidence; return Player; }
    return nullptr;
}
void AHKEnemyAIController::UpdatePerception()
{
    if (!bUseSight || !Enemy.IsValid()) return;
    float Confidence = 0.0f; AActor* Visible = FindVisiblePlayer(Confidence);
    if (IsValid(Visible))
    {
        LastSeenTime = GetWorld()->GetTimeSeconds(); LastKnownTargetLocation = Visible->GetActorLocation(); CurrentTarget = Visible;
        if (Enemy->GetThreatMemory()) Enemy->GetThreatMemory()->AddVisualEvidence(Visible, LastKnownTargetLocation, Confidence);
        BeginPursuit(Visible);
    }
    else if (BrainState == EHKEnemyBrainState::Pursue && GetWorld()->GetTimeSeconds() - LastSeenTime > LoseSightGraceSeconds) LoseTarget();
}
void AHKEnemyAIController::UpdatePatrol()
{
    if (PatrolRoute.Num() == 0 || !PatrolRoute.IsValidIndex(PatrolIndex)) return;
    AActor* Point = PatrolRoute[PatrolIndex].Get();
    if (!IsValid(Point)) { AdvancePatrol(); return; }
    if (FVector::DistSquared(Enemy->GetActorLocation(), Point->GetActorLocation()) <= FMath::Square(110.0f))
    {
        if (!bWaitingAtPatrolPoint && PatrolWaitSeconds > 0.0f)
        {
            bWaitingAtPatrolPoint = true; StopMovement();
            GetWorld()->GetTimerManager().SetTimer(WaitTimer, this, &AHKEnemyAIController::HandlePatrolWaitFinished, PatrolWaitSeconds, false);
        }
        else if (PatrolWaitSeconds <= 0.0f) AdvancePatrol();
        return;
    }
    if (GetMoveStatus() == EPathFollowingStatus::Idle) MoveToActor(Point, 90.0f, true, true, true, nullptr, true);
}
void AHKEnemyAIController::HandlePatrolWaitFinished() { bWaitingAtPatrolPoint = false; AdvancePatrol(); }
void AHKEnemyAIController::AdvancePatrol()
{
    if (PatrolRoute.Num() == 0) return;
    int32 Next = PatrolIndex + 1;
    if (Next >= PatrolRoute.Num()) { if (!bLoopPatrol) { SetBrainState(EHKEnemyBrainState::Dormant); return; } Next = 0; }
    PatrolIndex = Next; bWaitingAtPatrolPoint = false;
    if (IsValid(PatrolRoute[PatrolIndex].Get())) MoveToActor(PatrolRoute[PatrolIndex].Get(), 90.0f, true, true, true, nullptr, true);
}
void AHKEnemyAIController::UpdateInvestigation()
{
    if (GetWorld()->GetTimeSeconds() >= SearchEndsAt && SearchEndsAt > 0.0) { ForceReturnToPost(); return; }
    if (GetMoveStatus() == EPathFollowingStatus::Idle && bHasInvestigationPoint) BeginSearch(InvestigationOrigin, SearchDuration);
}
void AHKEnemyAIController::BeginSearch(FVector Center, float Duration)
{
    InvestigationOrigin = Center; SearchEndsAt = GetWorld()->GetTimeSeconds() + FMath::Max(1.0f, Duration);
    BuildSearchPoints(Center); SearchIndex = 0; SetBrainState(EHKEnemyBrainState::Search); MoveToSearchPoint();
}
void AHKEnemyAIController::BuildSearchPoints(FVector Center)
{
    SearchPoints.Reset(); const int32 Count = FMath::Clamp(SearchPattern.PointCount, 3, 32);
    const float GoldenAngle = FMath::DegreesToRadians(SearchPattern.AngularOffset);
    UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
    for (int32 Index=0; Index<Count; ++Index)
    {
        const float Radius = SearchPattern.InitialRadius + SearchPattern.RadiusStep * FMath::Sqrt(static_cast<float>(Index));
        const float Angle = GoldenAngle * Index;
        const FVector Candidate = Center + FVector(FMath::Cos(Angle)*Radius, FMath::Sin(Angle)*Radius, 0.0f);
        FNavLocation Projected;
        if (Nav && Nav->ProjectPointToNavigation(Candidate, Projected, FVector(240,240,400))) SearchPoints.Add(Projected.Location);
    }
    if (SearchPoints.Num() == 0) SearchPoints.Add(Center);
}
void AHKEnemyAIController::MoveToSearchPoint()
{
    if (SearchPoints.IsValidIndex(SearchIndex)) MoveToLocation(SearchPoints[SearchIndex], SearchPattern.PointAcceptanceRadius, true, true, true, false);
}
void AHKEnemyAIController::UpdateSearch()
{
    if (GetWorld()->GetTimeSeconds() >= SearchEndsAt) { ForceReturnToPost(); return; }
    if (GetMoveStatus() == EPathFollowingStatus::Idle)
    {
        ++SearchIndex;
        if (SearchIndex >= SearchPoints.Num()) { SearchIndex = 0; SearchEndsAt = FMath::Min(SearchEndsAt, GetWorld()->GetTimeSeconds()+3.0); }
        MoveToSearchPoint();
    }
}
void AHKEnemyAIController::UpdatePursuit()
{
    AActor* Target = CurrentTarget.Get(); if (!IsValid(Target)) { LoseTarget(); return; }
    const float DistanceSq = FVector::DistSquared(Enemy->GetActorLocation(), Target->GetActorLocation());
    if (DistanceSq > FMath::Square(2400.0f)) { LoseTarget(); return; }
    if (DistanceSq > FMath::Square(PursuitStopDistance) && GetMoveStatus() == EPathFollowingStatus::Idle)
        MoveToActor(Target, PursuitStopDistance, true, true, true, nullptr, true);
    else if (DistanceSq <= FMath::Square(180.0f) && Enemy->IsAttackReady()) Enemy->OnEnemyAttackRequested(Target);
}
void AHKEnemyAIController::BeginPursuit(AActor* Target)
{
    if (!IsValid(Target) || !Enemy.IsValid()) return;
    const bool bNewTarget=CurrentTarget.Get()!=Target;
    const bool bWasPursuing=BrainState==EHKEnemyBrainState::Pursue;
    CurrentTarget = Target; LastKnownTargetLocation = Target->GetActorLocation();
    SetBrainState(EHKEnemyBrainState::Pursue);
    if (bNewTarget || !bWasPursuing || GetMoveStatus()==EPathFollowingStatus::Idle)
    {
        if (FVector::DistSquared(Enemy->GetActorLocation(), Target->GetActorLocation()) > FMath::Square(PursuitStopDistance))
        {
            FVector TacticalPoint;
            UHKEnemySquadSubsystem* Squad=GetWorld()?GetWorld()->GetSubsystem<UHKEnemySquadSubsystem>():nullptr;
            if (bNewTarget && Squad && Squad->GetTacticalPosition(Enemy.Get(),Target,TacticalPoint,320.0f))
                MoveToLocation(TacticalPoint,95.0f,true,true,true,false);
            else
                MoveToActor(Target,PursuitStopDistance,true,true,true,nullptr,true);
        }
    }
}
void AHKEnemyAIController::LoseTarget()
{
    CurrentTarget.Reset();
    if (Enemy.IsValid() && Enemy->GetThreatMemory())
    {
        FHKThreatRecord Record;
        if (Enemy->GetThreatMemory()->GetHighestThreat(Record)) LastKnownTargetLocation = Record.LastKnownLocation;
    }
    BeginSearch(LastKnownTargetLocation, SearchDuration);
}
void AHKEnemyAIController::HandleThreatStateChanged(AActor* Suspect, EHKThreatState State, FVector Location)
{
    if (!Enemy.IsValid() || !IsValid(Suspect)) return;
    if (State == EHKThreatState::Alerted) { CurrentTarget = Suspect; LastKnownTargetLocation = Location; BeginPursuit(Suspect); }
    else if ((State == EHKThreatState::Investigating || State == EHKThreatState::Curious) && BrainState != EHKEnemyBrainState::Pursue)
        ForceInvestigate(Location, SearchDuration);
    else if (State == EHKThreatState::Lost && BrainState == EHKEnemyBrainState::Pursue) LoseTarget();
}
