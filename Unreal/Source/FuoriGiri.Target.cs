using UnrealBuildTool;

public class FuoriGiriTarget : TargetRules
{
	public FuoriGiriTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("FuoriGiri");
	}
}
