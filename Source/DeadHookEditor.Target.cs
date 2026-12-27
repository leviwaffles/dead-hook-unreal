using UnrealBuildTool;
public class DeadHookEditorTarget : TargetRules
{
	public DeadHookEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new string[] { "DeadHook", "DeadHookShaders" });
	}
}
