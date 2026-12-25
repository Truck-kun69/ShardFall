using UnrealBuildTool;

public class Shardfall : ModuleRules
{
	public Shardfall(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new[]
		{
			"Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput",
			"AIModule", "NetCore", "DeveloperSettings", "Slate", "SlateCore"
		});
	}
}
