#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HKWorldDirector.generated.h"

class ADirectionalLight;
class ASkyLight;
class AExponentialHeightFog;
class UNiagaraComponent;
class UNiagaraSystem;

UENUM(BlueprintType)
enum class EHKWeather : uint8
{
    Clear,
    Mist,
    HeavyFog,
    Storm
};

UCLASS()
class HAUNTEDKINGDOM_API AHKWorldDirector : public AActor
{
    GENERATED_BODY()
public:
    AHKWorldDirector();
    virtual void Tick(float DeltaSeconds) override;

    UFUNCTION(BlueprintCallable, Category="World|Time")
    void SetTimeOfDay(float NormalizedTime);

    UFUNCTION(BlueprintCallable, Category="World|Weather")
    void SetWeather(EHKWeather NewWeather);

    UFUNCTION(BlueprintPure, Category="World|Time")
    float GetTimeOfDay() const { return TimeOfDay; }

    UFUNCTION(BlueprintPure, Category="World|Weather")
    EHKWeather GetWeather() const { return Weather; }

protected:
    virtual void BeginPlay() override;

    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="World|Lighting")
    TObjectPtr<ADirectionalLight> Sun;

    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="World|Lighting")
    TObjectPtr<ASkyLight> Sky;

    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="World|Lighting")
    TObjectPtr<AExponentialHeightFog> Fog;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="World|Weather")
    TObjectPtr<UNiagaraComponent> WeatherFX;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Weather")
    TObjectPtr<UNiagaraSystem> StormRainSystem;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Time", meta=(ClampMin="0.01"))
    float DayLengthMinutes = 24.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Time", meta=(ClampMin="0", ClampMax="1"))
    float InitialTime = 0.72f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Lighting")
    float NightSunIntensity = 0.02f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Lighting")
    float DaySunIntensity = 100000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Weather")
    float ClearFogDensity = 0.008f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Weather")
    float MistFogDensity = 0.025f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Weather")
    float HeavyFogDensity = 0.065f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="World|Weather")
    float StormFogDensity = 0.045f;

private:
    float TimeOfDay = 0.72f;
    float TargetFogDensity = 0.008f;
    EHKWeather Weather = EHKWeather::Clear;
};
