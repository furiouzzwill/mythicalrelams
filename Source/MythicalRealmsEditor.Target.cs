using UnrealBuildTool;

public class MythicalRealmsEditorTarget : TargetRules
{
    public MythicalRealmsEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_5;
        ExtraModuleNames.Add("MythicalRealms");
    }
}
