using UnrealBuildTool;

public class RusLife : ModuleRules
{
    public RusLife(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        if (target.bBuildEditor)
            PrivateDependencyModuleNames.AddRange(new[] { "SkeletalMeshUtilitiesCommon", "AssetRegistry" });
        PublicDependencyModuleNames.AddRange(new[] {
            "EnhancedInput", "ChaosVehicles", "PhysicsCore",
            "Core", "CoreUObject", "Engine", "InputCore", "UMG", "Slate", "SlateCore",
            "ProceduralMeshComponent", "AnimationCore"
        });
    }
}
