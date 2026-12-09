#include "HKHealthComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/DamageType.h"
UHKHealthComponent::UHKHealthComponent(){PrimaryComponentTick.bCanEverTick=false;}
void UHKHealthComponent::BeginPlay(){Super::BeginPlay();CurrentHealth=MaxHealth;if(AActor* Owner=GetOwner())Owner->OnTakeAnyDamage.AddDynamic(this,&UHKHealthComponent::HandleAnyDamage);OnHealthChanged.Broadcast(CurrentHealth,MaxHealth);}
void UHKHealthComponent::HandleAnyDamage(AActor*,float Damage,const UDamageType*,AController*,AActor*){if(Damage<=0.0f||!IsAlive())return;SetHealth(CurrentHealth-Damage);}
void UHKHealthComponent::ApplyHealing(float Amount){if(Amount<=0.0f||!IsAlive())return;SetHealth(CurrentHealth+Amount);}
void UHKHealthComponent::SetHealth(float NewHealth){CurrentHealth=FMath::Clamp(NewHealth,0.0f,MaxHealth);OnHealthChanged.Broadcast(CurrentHealth,MaxHealth);if(CurrentHealth<=0.0f&&!bDeathBroadcast){bDeathBroadcast=true;OnDeath.Broadcast();if(bDestroyOwnerOnDeath&&GetOwner())GetOwner()->SetLifeSpan(0.1f);}}