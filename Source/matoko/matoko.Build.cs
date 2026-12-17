using UnrealBuildTool;

public class matoko : ModuleRules
{
	public matoko(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",   // mapping contexts, input actions
			"Paper2D"         // sprites, flipbooks
		});
	}
}
