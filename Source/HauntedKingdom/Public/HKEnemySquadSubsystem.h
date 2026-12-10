#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "HKEnemySquadSubsystem.generated.h"
class AHKEnemyCharacter;
USTRUCT(BlueprintType)
struct FHKSquadContact
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) TWeakObjectPtr<AActor> Suspect;
    UPROPERTY(BlueprintReadOnly) FVector LastKnownLocation=FVector::ZeroVector;
    UPROPERTY(BlueprintReadOnly) float Confidence=0.0f;
    UPROPERTY(BlueprintReadOnly) double LastUpdateTime=0.0;
    UPROPERTY(BlueprintReadOnly) int32 RespondingEnemies=0;
};
/** Shares confirmed threat evidence and allocates deterministic approach positions to nearby enemies. */
UCLASS()
class HAUNTEDKINGDOM_API UHKEnemySquadSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable,Category="AI|Squad") void ShareThreat(AHKEnemyCharacter* Source,AActor* Suspect,FVector Location,float Confidence,float Radius=1800.0f);
    UFUNCTION(BlueprintCallable,Category="AI|Squad") void ClearThreat(AActor* Suspect);
    UFUNCTION(BlueprintPure,Category="AI|Squad") bool GetSquadContact(AActor* Suspect,FHKSquadContact& OutContact) const;
    UFUNCTION(BlueprintCallable,Category="AI|Squad") bool GetTacticalPosition(AHKEnemyCharacter* Enemy,AActor* Suspect,FVector& OutLocation,float Radius=320.0f) const;
    UFUNCTION(BlueprintPure,Category="AI|Squad") int32 GetRespondingEnemyCount(AActor* Suspect) const;
    virtual void Deinitialize() override;
private:
    TMap<TWeakObjectPtr<AActor>,FHKSquadContact> Contacts;
    TMap<TWeakObjectPtr<AActor>,TArray<TWeakObjectPtr<AHKEnemyCharacter>>> Responders;
    void PruneInvalid();
};
