#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HKWorldDirector.generated.h"
class ADirectionalLight; class ASkyLight; class AExponentialHeightFog;
UENUM(BlueprintType) enum class EHKWeather:uint8{Clear,Mist,HeavyFog,Storm};
UCLASS()
class HAUNTEDKINGDOM_API AHKWorldDirector:public AActor
{
 GENERATED_BODY()
public:
 AHKWorldDirector(); virtual void Tick(float DeltaSeconds)override;
 UFUNCTION(BlueprintCallable,Category="World|Time") void SetTimeOfDay(float NormalizedTime);
 UFUNCTION(BlueprintCallable,Category="World|Weather") void SetWeather(EHKWeather NewWeather);
 UFUNCTION(BlueprintPure,Category="World|Time") float GetTimeOfDay()const{return TimeOfDay;}
protected:
 virtual void BeginPlay()override;
 UPROPERTY(EditInstanceOnly,BlueprintReadWrite,Category="World|Lighting") TObjectPtr<ADirectionalLight> Sun;
 UPROPERTY(EditInstanceOnly,BlueprintReadWrite,Category="World|Lighting") TObjectPtr<ASkyLight> Sky;
 UPROPERTY(EditInstanceOnly,BlueprintReadWrite,Category="World|Lighting") TObjectPtr<AExponentialHeightFog> Fog;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="World|Time",meta=(ClampMin="0.01")) float DayLengthMinutes=18.0f;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="World|Time",meta=(ClampMin="0",ClampMax="1")) float InitialTime=0.72f;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="World|Weather") float ClearFogDensity=0.012f;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="World|Weather") float MistFogDensity=0.035f;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="World|Weather") float HeavyFogDensity=0.075f;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="World|Weather") float StormFogDensity=0.055f;
private:
 float TimeOfDay=0.72f,TargetFogDensity=0.012f; EHKWeather Weather=EHKWeather::Clear;
};