#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HKWindZoneActor.generated.h"

class UBoxComponent;

/** Local wind override for exposed ridges, forest corridors, courtyards and tunnels. */
UCLASS(Blueprintable)
class HAUNTEDKINGDOM_API AHKWindZoneActor : public AActor
{
    GENERATED_BODY()

public:
    AHKWindZoneActor();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    UFUNCTION(BlueprintPure, Category="Haunted Kingdom|Environment|Wind")
    bool ContainsPoint(const FVector& WorldPosition) const;

    UFUNCTION(BlueprintPure, Category="Haunted Kingdom|Environment|Wind")
    float GetDistanceWeight(const FVector& WorldPosition) const;

    UFUNCTION(BlueprintPure, Category="Haunted Kingdom|Environment|Wind")
    FVector GetWorldWindDirection() const;

    UFUNCTION(BlueprintPure, Category="Haunted Kingdom|Environment|Wind")
    int32 GetPriority() const { return Priority; }

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
    TObjectPtr<UBoxComponent> ZoneBounds;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Wind Zone")
    FVector LocalDirection = FVector(1.0, 0.0, 0.0);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Wind Zone",
              meta=(ClampMin="0.0", ClampMax="5000.0"))
    float SpeedCmPerSecond = 420.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Wind Zone",
              meta=(ClampMin="0.0", ClampMax="1.0"))
    float GustAmplitude = 0.35f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Wind Zone",
              meta=(ClampMin="0.0", ClampMax="1.0"))
    float Turbulence = 0.3f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Wind Zone")
    int32 Priority = 10;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Wind Zone")
    bool bBlendAtBounds = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Wind Zone",
              meta=(ClampMin="0.0"))
    float BlendDistance = 1200.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Wind Zone")
    float PhaseOffset = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Wind Zone")
    bool bAffectAudio = true;

protected:
    virtual void OnConstruction(const FTransform& Transform) override;

private:
    friend class UHKWindFieldSubsystem;
};
