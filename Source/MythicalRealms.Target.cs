using UnrealBuildTool;

public class MythicalRealmsTarget : TargetRules
{
    public MythicalRealmsTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_5;
        ExtraModuleNames.Add("MythicalRealms");
    }
}
