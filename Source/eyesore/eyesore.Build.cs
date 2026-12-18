using UnrealBuildTool;

public class eyesore : ModuleRules
{
	public eyesore(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PrivateIncludePaths.Add("eyesore/Core");

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",   // mapping contexts, input actions
			"Paper2D",        // sprites, flipbooks
			"Slate",
			"SlateCore"       // the title menu is plain Slate
		});
	}
}
