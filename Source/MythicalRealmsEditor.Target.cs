using UnrealBuildTool;

public class MythicalRealmsEditorTarget : TargetRules
{
    public MythicalRealmsEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        // Match the installed engine so shared UnrealEditor build settings agree.
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_5;
        ExtraModuleNames.Add("MythicalRealms");
    }
}
