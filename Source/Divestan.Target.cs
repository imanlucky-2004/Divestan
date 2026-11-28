using UnrealBuildTool;
using System.Collections.Generic;

public class DivestanTarget : TargetRules
{
	public DivestanTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Divestan");
	}
}
