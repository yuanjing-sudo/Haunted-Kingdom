#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "HKForestSpeciesProfile.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHKForestClimateSuitabilityTest,
    "HauntedKingdom.Ecology.Species.ClimateSuitability",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHKForestClimateSuitabilityTest::RunTest(const FString& Parameters)
{
    UHKForestSpeciesProfile* Profile=NewObject<UHKForestSpeciesProfile>();
    Profile->IdealMoisture=0.6f;
    Profile->MoistureTolerance=0.2f;
    Profile->IdealNutrients=0.5f;
    Profile->NutrientTolerance=0.3f;
    const float Ideal=Profile->EvaluateClimateSuitability(0.6f,0.5f,0.2f,0.0f);
    const float Dry=Profile->EvaluateClimateSuitability(0.02f,0.5f,0.2f,0.0f);
    TestTrue(TEXT("Ideal climate should score highly"),Ideal>0.75f);
    TestTrue(TEXT("Severe moisture mismatch should score lower"),Dry<Ideal);
    TestTrue(TEXT("Suitability must stay bounded"),Ideal>=0.0f&&Ideal<=1.0f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHKForestWindStabilityTest,
    "HauntedKingdom.Ecology.Species.WindStability",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHKForestWindStabilityTest::RunTest(const FString& Parameters)
{
    UHKForestSpeciesProfile* Profile=NewObject<UHKForestSpeciesProfile>();
    const float Calm=Profile->EvaluateWindStability(0.0f,1800.0f);
    const float Gale=Profile->EvaluateWindStability(1800.0f,1800.0f);
    TestTrue(TEXT("Calm conditions should be stable"),Calm>0.95f);
    TestTrue(TEXT("High wind should reduce stability"),Gale<Calm);
    TestTrue(TEXT("Stability should never reach zero"),Gale>0.0f);
    return true;
}
#endif
