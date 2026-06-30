using UnrealBuildTool;

public class AutoMannyRig : ModuleRules
{
    public AutoMannyRig(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core",
                "CoreUObject",
                "Engine",
                "Slate",
                "SlateCore"
            });

        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "AssetRegistry",
                "AssetTools",
                "ContentBrowser",
                "EditorFramework",
                "InputCore",
                "Projects",
                "ToolMenus",
                "UnrealEd"
            });
    }
}
