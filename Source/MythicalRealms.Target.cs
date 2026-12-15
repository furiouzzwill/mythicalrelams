using UnrealBuildTool;

public class MythicalRealmsTarget : TargetRules
{
    public MythicalRealmsTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        // Match the installed engine so shared UnrealEditor build settings agree.
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_5;
        ExtraModuleNames.Add("MythicalRealms");
    }
}
