#include "HKWorldDirector.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/LightComponent.h"
#include "Components/SkyLightComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"

AHKWorldDirector::AHKWorldDirector()
{
 PrimaryActorTick.bCanEverTick=true;
 WeatherFX=CreateDefaultSubobject<UNiagaraComponent>(TEXT("WeatherNiagara"));
 SetRootComponent(WeatherFX);
 WeatherFX->SetAutoActivate(false);
}
void AHKWorldDirector::BeginPlay()
{
 Super::BeginPlay();
 TimeOfDay=FMath::Clamp(InitialTime,0.0f,1.0f);
 SetWeather(EHKWeather::Clear);
}
void AHKWorldDirector::Tick(float Dt)
{
 Super::Tick(Dt);
 TimeOfDay=FMath::Fmod(TimeOfDay+Dt/(FMath::Max(0.01f,DayLengthMinutes)*60.0f),1.0f);
 const float Daylight=FMath::Clamp(FMath::Sin(TimeOfDay*PI),0.0f,1.0f);
 if(Sun)
 {
  const float Pitch=TimeOfDay*360.0f-90.0f;
  Sun->SetActorRotation(FRotator(Pitch,-35.0f,0.0f));
  Sun->GetLightComponent()->SetIntensity(FMath::Lerp(NightSunIntensity,DaySunIntensity,Daylight));
 }
 if(Sky)
 {
  Sky->GetLightComponent()->SetIntensity(FMath::Lerp(0.15f,1.0f,Daylight));
 }
 if(Fog)
 {
  UExponentialHeightFogComponent* FogComponent=Fog->GetComponent();
  FogComponent->SetFogDensity(FMath::FInterpTo(FogComponent->FogDensity,TargetFogDensity,Dt,0.35f));
 }
}
void AHKWorldDirector::SetTimeOfDay(float T)
{
 TimeOfDay=FMath::Fmod(FMath::Max(0.0f,T),1.0f);
}
void AHKWorldDirector::SetWeather(EHKWeather NewWeather)
{
 Weather=NewWeather;
 switch(Weather)
 {
  case EHKWeather::Mist: TargetFogDensity=MistFogDensity; break;
  case EHKWeather::HeavyFog: TargetFogDensity=HeavyFogDensity; break;
  case EHKWeather::Storm: TargetFogDensity=StormFogDensity; break;
  default: TargetFogDensity=ClearFogDensity; break;
 }
 if(WeatherFX)
 {
  if(Weather==EHKWeather::Storm&&StormRainSystem)
  {
   WeatherFX->SetAsset(StormRainSystem);
   WeatherFX->Activate(true);
  }
  else
  {
   WeatherFX->Deactivate();
  }
 }
}