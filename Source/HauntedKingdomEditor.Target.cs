using UnrealBuildTool;
using System.Collections.Generic;

public class HauntedKingdomEditorTarget : TargetRules
{
    public HauntedKingdomEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_5;
        ExtraModuleNames.Add("HauntedKingdom");
    }
}