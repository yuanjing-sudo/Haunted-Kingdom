#include "HKGameMode.h"
#include "HKCharacter.h"

AHKGameMode::AHKGameMode()
{
    DefaultPawnClass = AHKCharacter::StaticClass();
}