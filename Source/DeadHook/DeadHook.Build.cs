using UnrealBuildTool;
public class DeadHook : ModuleRules
{
	public DeadHook(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "AnimGraphRuntime", "AnimationCore", "PhysicsCore", "UMG", "Slate", "SlateCore", "Json", "RenderCore", "Sockets", "Networking", "AudioMixer" });
	}
}
