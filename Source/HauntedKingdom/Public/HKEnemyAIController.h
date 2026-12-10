#pragma once
#include "CoreMinimal.h"
#include "AIController.h"
#include "HKThreatMemoryComponent.h"
#include "HKEnemyAIController.generated.h"
class AHKEnemyCharacter;

UENUM(BlueprintType)
enum class EHKEnemyBrainState : uint8 { Dormant, Patrol, Curious, Investigate, Search, Pursue, Reposition, ReturnToPost };

USTRUCT(BlueprintType)
struct FHKSearchPattern
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 PointCount = 8;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float InitialRadius = 220.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float RadiusStep = 145.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float AngularOffset = 137.5f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float PointAcceptanceRadius = 90.0f;
};

UCLASS(Blueprintable)
class HAUNTEDKINGDOM_API AHKEnemyAIController : public AAIController
{
    GENERATED_BODY()
public:
    AHKEnemyAIController();
    virtual void OnPossess(APawn* InPawn) override;
    virtual void OnUnPossess() override;
    UFUNCTION(BlueprintPure, Category="Enemy|AI") EHKEnemyBrainState GetBrainState() const { return BrainState; }
    UFUNCTION(BlueprintCallable, Category="Enemy|AI") void SetPatrolRoute(const TArray<AActor*>& Route, bool bLoop = true);
    UFUNCTION(BlueprintCallable, Category="Enemy|AI") void StartPatrol();
    UFUNCTION(BlueprintCallable, Category="Enemy|AI") void StopBrain();
    UFUNCTION(BlueprintCallable, Category="Enemy|AI") void ForceInvestigate(FVector Location, float Duration = 12.0f);
    UFUNCTION(BlueprintCallable, Category="Enemy|AI") void ForceReturnToPost();
    UFUNCTION(BlueprintImplementableEvent, Category="Enemy|AI") void OnBrainStateChanged(EHKEnemyBrainState Previous, EHKEnemyBrainState Current);
protected:
    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="Enemy|Patrol") TArray<TObjectPtr<AActor>> PatrolRoute;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|Patrol") bool bLoopPatrol = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|Patrol", meta=(ClampMin="0")) float PatrolWaitSeconds = 2.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|AI", meta=(ClampMin="0.05")) float BrainUpdateInterval = 0.22f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|AI", meta=(ClampMin="0")) float SightRange = 1800.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|AI", meta=(ClampMin="0", ClampMax="180")) float SightHalfAngle = 58.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|AI", meta=(ClampMin="0")) float LoseSightGraceSeconds = 3.5f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|AI", meta=(ClampMin="0")) float SearchDuration = 14.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|AI", meta=(ClampMin="0")) float PursuitStopDistance = 145.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|AI") FHKSearchPattern SearchPattern;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|AI") TEnumAsByte<ECollisionChannel> SightTraceChannel = ECC_Visibility;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|AI") bool bUseSight = true;
private:
    EHKEnemyBrainState BrainState = EHKEnemyBrainState::Dormant;
    TWeakObjectPtr<AHKEnemyCharacter> Enemy;
    TWeakObjectPtr<AActor> CurrentTarget;
    FVector LastKnownTargetLocation = FVector::ZeroVector;
    FVector InvestigationOrigin = FVector::ZeroVector;
    FVector HomeLocation = FVector::ZeroVector;
    double LastSeenTime = -1000.0;
    double SearchEndsAt = 0.0;
    int32 PatrolIndex = INDEX_NONE;
    int32 SearchIndex = 0;
    bool bHasInvestigationPoint = false;
    bool bWaitingAtPatrolPoint = false;
    FTimerHandle BrainTimer;
    FTimerHandle WaitTimer;
    TArray<FVector> SearchPoints;
    void BrainUpdate();
    void SetBrainState(EHKEnemyBrainState NewState);
    bool CanSeeActor(AActor* Target, float& OutConfidence) const;
    AActor* FindVisiblePlayer(float& OutConfidence) const;
    void UpdatePerception();
    void UpdatePatrol();
    void UpdateInvestigation();
    void UpdateSearch();
    void UpdatePursuit();
    void BeginSearch(FVector Center, float Duration);
    void BuildSearchPoints(FVector Center);
    void MoveToSearchPoint();
    void AdvancePatrol();
    void HandlePatrolWaitFinished();
    UFUNCTION() void HandleThreatStateChanged(AActor* Suspect, EHKThreatState State, FVector Location);
    void BeginPursuit(AActor* Target);
    void LoseTarget();
};
