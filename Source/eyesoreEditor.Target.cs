using UnrealBuildTool;
using System.Collections.Generic;

public class eyesoreEditorTarget : TargetRules
{
	public eyesoreEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;

		ExtraModuleNames.Add("eyesore");
	}
}
