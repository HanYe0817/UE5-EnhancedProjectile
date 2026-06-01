// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

using UnrealBuildTool;

public class EnhancedProjectileEditor : ModuleRules
{
	public EnhancedProjectileEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",
				"EnhancedProjectile"
			}
		);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"Slate",
				"SlateCore",
				"InputCore",
				"EditorFramework",
				"UnrealEd",
				"ToolMenus",
				"Projects",
				"PropertyEditor",
				"EditorSubsystem",
				"AdvancedPreviewScene",
				"AssetRegistry",
				"AssetTools",
				"ContentBrowser",
				"Kismet",
				"KismetCompiler",
				"StateTreeModule",
				"StateTreeEditorModule",
				"GameplayTags",
				"PropertyBindingUtils",
				"ApplicationCore"
			}
		);
	}
}
