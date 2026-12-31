using UnrealBuildTool;

public class FuoriGiri : ModuleRules
{
	public FuoriGiri(ReadOnlyTargetRules Target) : base(Target)
	{
		// Ogni capitolo si compila da solo: hanno costanti con gli stessi nomi.
		bUseUnity = false;
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "AssetRegistry", "Core", "CoreUObject", "Engine", "InputCore", "RenderCore", "Slate", "SlateCore" });
	}
}
