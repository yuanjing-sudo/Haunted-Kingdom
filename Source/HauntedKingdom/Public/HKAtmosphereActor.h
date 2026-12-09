#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HKAtmosphereActor.generated.h"
class UAudioComponent; class USoundBase;
UCLASS()
class HAUNTEDKINGDOM_API AHKAtmosphereActor:public AActor
{
 GENERATED_BODY()
public:
 AHKAtmosphereActor();
 UFUNCTION(BlueprintCallable,Category="Audio") void SetStormActive(bool bActive);
protected:
 virtual void BeginPlay()override;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Audio") TObjectPtr<UAudioComponent> AmbientAudio;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Audio") TObjectPtr<UAudioComponent> WindAudio;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Audio") TObjectPtr<USoundBase> ForestAmbience;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Audio") TObjectPtr<USoundBase> StormAmbience;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Audio") TObjectPtr<USoundBase> WindLoop;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Audio") float FadeSeconds=2.5f;
};