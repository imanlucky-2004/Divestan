// Divestan — build rules for the gameplay module.

using UnrealBuildTool;

public class Divestan : ModuleRules
{
	public Divestan(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"NavigationSystem",
			"GameplayTasks",
			"UMG",
			"Slate",
			"SlateCore",
			"AudioMixer"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"RenderCore",
			"PhysicsCore"
		});

		PublicIncludePaths.Add(ModuleDirectory);
		PublicIncludePaths.Add(System.IO.Path.Combine(ModuleDirectory, "Characters"));
		PublicIncludePaths.Add(System.IO.Path.Combine(ModuleDirectory, "Components"));
		PublicIncludePaths.Add(System.IO.Path.Combine(ModuleDirectory, "AI"));
		PublicIncludePaths.Add(System.IO.Path.Combine(ModuleDirectory, "Interaction"));
		PublicIncludePaths.Add(System.IO.Path.Combine(ModuleDirectory, "Inventory"));
		PublicIncludePaths.Add(System.IO.Path.Combine(ModuleDirectory, "Save"));
		PublicIncludePaths.Add(System.IO.Path.Combine(ModuleDirectory, "Game"));
		PublicIncludePaths.Add(System.IO.Path.Combine(ModuleDirectory, "UI"));
	}
}
