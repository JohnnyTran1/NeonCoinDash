using UnrealBuildTool;

public class NeonCoinDashEditorTarget : TargetRules
{
	public NeonCoinDashEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("NeonCoinDash");
	}
}
