#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "HKEncounterDirectorSubsystem.generated.h"
class AHKEnemyCharacter;
UENUM(BlueprintType)
enum class EHKEncounterIntensity : uint8 { Quiet, Uneasy, Threatened, Dangerous, Critical };
USTRUCT(BlueprintType)
struct FHKEncounterProfile
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FName ProfileId=NAME_None;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) TArray<TSubclassOf<AHKEnemyCharacter>> AllowedEnemies;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 MinimumGroupSize=1;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 MaximumGroupSize=3;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float MinimumPlayerDistance=900.0f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float MaximumPlayerDistance=2400.0f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float MinimumSpawnSpacing=350.0f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float CooldownSeconds=90.0f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) bool bNightOnly=false;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) bool bAvoidPlayerView=true;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) bool bRequireNavigation=true;
};
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FHKEncounterIntensityChanged,EHKEncounterIntensity,Previous,EHKEncounterIntensity,Current);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FHKEncounterSpawned,FName,ProfileId,int32,SpawnedCount);
UCLASS()
class HAUNTEDKINGDOM_API UHKEncounterDirectorSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    UPROPERTY(BlueprintAssignable,Category="World|Encounters") FHKEncounterIntensityChanged OnIntensityChanged;
    UPROPERTY(BlueprintAssignable,Category="World|Encounters") FHKEncounterSpawned OnEncounterSpawned;
    UFUNCTION(BlueprintCallable,Category="World|Encounters") void RegisterProfile(const FHKEncounterProfile& Profile);
    UFUNCTION(BlueprintCallable,Category="World|Encounters") void SetThreatPressure(float Pressure);
    UFUNCTION(BlueprintCallable,Category="World|Encounters") void SetEncounterEnabled(bool bEnabled);
    UFUNCTION(BlueprintCallable,Category="World|Encounters") bool TrySpawnEncounter(FName ProfileId);
    UFUNCTION(BlueprintPure,Category="World|Encounters") EHKEncounterIntensity GetIntensity() const { return Intensity; }
    UFUNCTION(BlueprintPure,Category="World|Encounters") int32 GetActiveEncounterCount() const { return ActiveEnemies.Num(); }
protected:
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="World|Encounters") float EvaluationInterval=12.0f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="World|Encounters") float AmbientSpawnChance=0.12f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="World|Encounters") int32 MaximumActiveEnemies=8;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="World|Encounters") bool bEnabled=true;
private:
    UPROPERTY() TArray<FHKEncounterProfile> Profiles;
    UPROPERTY() TArray<TObjectPtr<AHKEnemyCharacter>> ActiveEnemies;
    UPROPERTY() TMap<FName,double> LastSpawnTimes;
    FTimerHandle EvaluationTimer;
    FRandomStream RandomStream;
    float ThreatPressure=0.0f;
    EHKEncounterIntensity Intensity=EHKEncounterIntensity::Quiet;
    void EvaluateEncounterPressure();
    void PruneActiveEnemies();
    void UpdateIntensity();
    bool FindSpawnTransform(const FHKEncounterProfile& Profile,FTransform& OutTransform) const;
    bool IsSpawnPointHidden(FVector Point,AActor* Player) const;
    const FHKEncounterProfile* FindProfile(FName ProfileId) const;
};
