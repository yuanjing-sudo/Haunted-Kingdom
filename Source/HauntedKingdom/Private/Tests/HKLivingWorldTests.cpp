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

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHKWildlifeHabitatInputRobustness,
    "HauntedKingdom.Wildlife.HabitatInputRobustness",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

bool FHKWildlifeHabitatInputRobustness::RunTest(const FString& Parameters)
{
    UHKWildlifeHabitatProfile* Profile=NewObject<UHKWildlifeHabitatProfile>();
    if(!Profile)return false;
    const float Day=Profile->Evaluate(0.58f,0.62f,12.0f,0.0f,0.0f,0.0f,1.0f,0.0f,0.1f);
    const float Night=Profile->Evaluate(0.58f,0.62f,12.0f,0.0f,0.0f,0.0f,1.0f,1.0f,0.1f);
    const float Extreme=Profile->Evaluate(-1000.0f,1000.0f,10000.0f,-20.0f,80.0f,40.0f,-3.0f,4.0f,100.0f);
    TestTrue(TEXT("Nocturnal species score improves at night"),Night>Day);
    TestTrue(TEXT("Extreme environment input remains finite"),FMath::IsFinite(Extreme));
    TestTrue(TEXT("Extreme environment input remains normalized"),Extreme>=0.0f&&Extreme<=1.0f);
    return true;
}
#endif
