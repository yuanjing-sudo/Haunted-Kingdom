#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HKWindResponseComponent.generated.h"

class UPrimitiveComponent;
class UMaterialInstanceDynamic;

/**
 * Pushes sampled wind into dynamic material parameters on a foliage/prop mesh.
 * Materials may consume HK_WindDirection, HK_WindStrength, HK_WindGust,
 * HK_WindTurbulence and HK_WindTime in World Position Offset.
 */
UCLASS(ClassGroup=(HauntedKingdom), meta=(BlueprintSpawnableComponent))
class HAUNTEDKINGDOM_API UHKWindResponseComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UHKWindResponseComponent();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType,
                               FActorComponentTickFunction* ThisTickFunction) override;

    UFUNCTION(BlueprintCallable, Category="Haunted Kingdom|Environment|Wind")
    void RefreshMaterialBindings();

    UFUNCTION(BlueprintCallable, Category="Haunted Kingdom|Environment|Wind")
    void SetResponseScale(float NewScale);

    UFUNCTION(BlueprintPure, Category="Haunted Kingdom|Environment|Wind")
    float GetResponseScale() const { return ResponseScale; }

protected:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Wind Response")
    TObjectPtr<UPrimitiveComponent> TargetComponent;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Wind Response",
              meta=(ClampMin="0.0", ClampMax="5.0"))
    float ResponseScale = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Wind Response",
              meta=(ClampMin="0.01", ClampMax="2.0"))
    float UpdateInterval = 0.12f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Wind Response")
    bool bUseWorldPosition = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Wind Response")
    FName DirectionParameter = TEXT("HK_WindDirection");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Wind Response")
    FName StrengthParameter = TEXT("HK_WindStrength");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Wind Response")
    FName GustParameter = TEXT("HK_WindGust");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Wind Response")
    FName TurbulenceParameter = TEXT("HK_WindTurbulence");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Wind Response")
    FName TimeParameter = TEXT("HK_WindTime");

private:
    UPROPERTY(Transient)
    TArray<TObjectPtr<UMaterialInstanceDynamic>> DynamicMaterials;

    float AccumulatedTime = 0.0f;
    void ApplySample();
};
