using UnrealBuildTool;

public class RusLife : ModuleRules
{
    public RusLife(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "InputCore", "UMG", "Slate", "SlateCore",
            "HTTP", "WebSockets", "Json", "AudioCaptureCore", "AudioMixer", "NavigationSystem", "ProceduralMeshComponent", "AnimationCore"
        });
    }
}
