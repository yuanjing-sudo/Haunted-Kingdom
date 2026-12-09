#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "HKWorldSaveGame.generated.h"

/** Versioned player/world checkpoint payload. Add migrations when changing its serialized layout. */
UCLASS()
class HAUNTEDKINGDOM_API UHKWorldSaveGame : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY(VisibleAnywhere, SaveGame, Category="Save")
    int32 SaveVersion = 1;

    UPROPERTY(VisibleAnywhere, SaveGame, Category="Player")
    FTransform PlayerTransform = FTransform::Identity;

    UPROPERTY(VisibleAnywhere, SaveGame, Category="Player")
    float PlayerHealth = 100.0f;

    UPROPERTY(VisibleAnywhere, SaveGame, Category="Player")
    TMap<FName, int32> InventoryItems;

    UPROPERTY(VisibleAnywhere, SaveGame, Category="World")
    float WorldTimeOfDay = 0.72f;

    UPROPERTY(VisibleAnywhere, SaveGame, Category="World")
    uint8 WeatherState = 0;
};
