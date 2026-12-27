using UnrealBuildTool;
public class DeadHookTarget : TargetRules
{
	public DeadHookTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new string[] { "DeadHook", "DeadHookShaders" });
	}
}
