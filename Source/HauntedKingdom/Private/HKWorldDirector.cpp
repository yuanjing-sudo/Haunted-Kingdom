#include "HKWorldDirector.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/LightComponent.h"
AHKWorldDirector::AHKWorldDirector(){PrimaryActorTick.bCanEverTick=true;}
void AHKWorldDirector::BeginPlay(){Super::BeginPlay();TimeOfDay=FMath::Clamp(InitialTime,0.0f,1.0f);SetWeather(EHKWeather::Clear);SetTimeOfDay(TimeOfDay);}
void AHKWorldDirector::Tick(float Dt){Super::Tick(Dt);TimeOfDay=FMath::Fmod(TimeOfDay+Dt/(FMath::Max(0.01f,DayLengthMinutes)*60.0f),1.0f);if(Sun){const float Pitch=TimeOfDay*360.0f-90.0f;Sun->SetActorRotation(FRotator(Pitch,-35.0f,0.0f));const float Day=FMath::Clamp(FMath::Sin(TimeOfDay*PI),0.0f,1.0f);Sun->GetLightComponent()->SetIntensity(FMath::Lerp(0.08f,8.0f,Day));}if(Fog){UExponentialHeightFogComponent* C=Fog->GetComponent();C->SetFogDensity(FMath::FInterpTo(C->FogDensity,TargetFogDensity,Dt,0.35f));}}
void AHKWorldDirector::SetTimeOfDay(float T){TimeOfDay=FMath::Fmod(FMath::Max(0.0f,T),1.0f);}
void AHKWorldDirector::SetWeather(EHKWeather W){Weather=W;switch(Weather){case EHKWeather::Mist:TargetFogDensity=MistFogDensity;break;case EHKWeather::HeavyFog:TargetFogDensity=HeavyFogDensity;break;case EHKWeather::Storm:TargetFogDensity=StormFogDensity;break;default:TargetFogDensity=ClearFogDensity;break;}}