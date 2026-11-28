using UnrealBuildTool;
using System.Collections.Generic;

public class DivestanEditorTarget : TargetRules
{
	public DivestanEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Divestan");
	}
}
