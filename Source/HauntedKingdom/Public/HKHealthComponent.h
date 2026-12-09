#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HKHealthComponent.generated.h"
class UDamageType; class AController;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FHKHealthChanged,float,CurrentHealth,float,MaxHealth);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FHKDeathEvent);
UCLASS(ClassGroup=(HauntedKingdom),meta=(BlueprintSpawnableComponent))
class HAUNTEDKINGDOM_API UHKHealthComponent:public UActorComponent
{
 GENERATED_BODY()
public:
 UHKHealthComponent();
 UFUNCTION(BlueprintCallable,Category="Health") void ApplyHealing(float Amount);
 UFUNCTION(BlueprintCallable,Category="Health") void SetHealth(float NewHealth);
 UFUNCTION(BlueprintPure,Category="Health") float GetHealth()const{return CurrentHealth;}
 UFUNCTION(BlueprintPure,Category="Health") float GetMaxHealth()const{return MaxHealth;}
 UFUNCTION(BlueprintPure,Category="Health") bool IsAlive()const{return CurrentHealth>0.0f;}
 UPROPERTY(BlueprintAssignable,Category="Health") FHKHealthChanged OnHealthChanged;
 UPROPERTY(BlueprintAssignable,Category="Health") FHKDeathEvent OnDeath;
protected:
 virtual void BeginPlay()override;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Health",meta=(ClampMin="1")) float MaxHealth=100.0f;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Health") bool bDestroyOwnerOnDeath=false;
private:
 UFUNCTION() void HandleAnyDamage(AActor* DamagedActor,float Damage,const UDamageType* DamageType,AController* InstigatedBy,AActor* DamageCauser);
 float CurrentHealth=100.0f; bool bDeathBroadcast=false;
};