using UnrealBuildTool;

public class RusLifeTarget : TargetRules
{
    public RusLifeTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("RusLife");
    }
}