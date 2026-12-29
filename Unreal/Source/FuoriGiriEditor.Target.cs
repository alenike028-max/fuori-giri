using UnrealBuildTool;

public class FuoriGiriEditorTarget : TargetRules
{
	public FuoriGiriEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("FuoriGiri");
	}
}
