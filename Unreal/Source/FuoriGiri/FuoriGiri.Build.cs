using UnrealBuildTool;

public class FuoriGiri : ModuleRules
{
	public FuoriGiri(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "AssetRegistry", "Core", "CoreUObject", "Engine", "InputCore", "Slate", "SlateCore" });
	}
}
