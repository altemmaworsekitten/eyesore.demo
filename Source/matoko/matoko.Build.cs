using UnrealBuildTool;

public class matoko : ModuleRules
{
	public matoko(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Sources are grouped by role; the bare class names in #include
		// keep resolving through these paths. UBT resolves relative
		// include paths against <project>/Source, not the module dir.
		PrivateIncludePaths.Add("matoko/Core");
		PrivateIncludePaths.Add("matoko/Actors");
		PrivateIncludePaths.Add("matoko/Components");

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
