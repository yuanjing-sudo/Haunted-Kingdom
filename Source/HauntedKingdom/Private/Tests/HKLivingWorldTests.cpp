#include "Misc/AutomationTest.h"
#include "HKWildlifeHabitatProfile.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHKWildlifeHabitatScoreBounds,
    "HauntedKingdom.Wildlife.HabitatScoreBounds",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FHKWildlifeHabitatScoreBounds::RunTest(const FString& Parameters)
{
    UHKWildlifeHabitatProfile* Profile=NewObject<UHKWildlifeHabitatProfile>();
    TestNotNull(TEXT("Habitat profile can be instantiated"),Profile);
    if(!Profile)return false;
    const float Healthy=Profile->Evaluate(0.58f,0.62f,12.0f,0.0f,0.0f,0.0f,1.0f,1.0f,0.1f);
    const float Degraded=Profile->Evaluate(0.58f,0.12f,12.0f,0.95f,0.95f,0.9f,0.15f,1.0f,1.0f);
    TestTrue(TEXT("Habitat suitability remains normalized"),Healthy>=0.0f&&Healthy<=1.0f);
    TestTrue(TEXT("Suitable habitat outranks severely degraded habitat"),Healthy>Degraded);
    return true;
}
#endif
