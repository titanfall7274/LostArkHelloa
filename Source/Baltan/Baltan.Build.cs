using UnrealBuildTool;
public class Baltan : ModuleRules
{
    public Baltan(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "Slate", "SlateCore", "ApplicationCore", "ProceduralMeshComponent" });
    }
}
