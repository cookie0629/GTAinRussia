using UnrealBuildTool;

public class RusLifeEditorTarget : TargetRules
{
    public RusLifeEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("RusLife");
    }
}