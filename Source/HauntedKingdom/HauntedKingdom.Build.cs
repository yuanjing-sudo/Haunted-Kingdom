using UnrealBuildTool;
public class HauntedKingdom : ModuleRules
{
    public HauntedKingdom(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core", "CoreUObject", "Engine", "InputCore",
            "PCG", "Niagara", "AIModule", "NavigationSystem", "GameplayTasks"
        });
    }
}
