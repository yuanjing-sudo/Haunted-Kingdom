#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HKBatColonyDirector.generated.h"
class AHKBatCreature;
class USkeletalMesh;
class UAnimationAsset;
class USceneComponent;
/** Level-placed configuration bridge for the world-scoped bat colony subsystem. */
UCLASS(Blueprintable)
class HAUNTEDKINGDOM_API AHKBatColonyDirector:public AActor
{
    GENERATED_BODY()
public:
    AHKBatColonyDirector();
    virtual void BeginPlay() override;
    UFUNCTION(BlueprintCallable,Category="Wildlife|Bats") void ConfigureColonyNow();
protected:
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Wildlife") TObjectPtr<USceneComponent> SceneRoot;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Wildlife|Bats") TSubclassOf<AHKBatCreature> CreatureClass;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Wildlife|Bats|Appearance") TObjectPtr<USkeletalMesh> BatSkeletalMesh;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Wildlife|Bats|Appearance") TObjectPtr<UAnimationAsset> HangingAnimation;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Wildlife|Bats|Appearance") TObjectPtr<UAnimationAsset> PerchedAnimation;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Wildlife|Bats|Appearance") TObjectPtr<UAnimationAsset> TakeoffAnimation;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Wildlife|Bats|Appearance") TObjectPtr<UAnimationAsset> FlightAnimation;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Wildlife|Bats|Appearance") TObjectPtr<UAnimationAsset> LandingAnimation;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Wildlife|Bats|Appearance") TObjectPtr<UAnimationAsset> GroomingAnimation;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Wildlife|Bats",meta=(ClampMin="0",ClampMax="256")) int32 DesiredPopulation=24;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Wildlife|Bats") int32 RandomSeed=1709;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Wildlife|Habitat") FName HabitatSpeciesId=TEXT("Bat");
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Wildlife|Habitat") FName HabitatBiomeId=TEXT("TemperateForest");
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Wildlife|Bats") bool bConfigureAtBeginPlay=true;
};
