// Copyright (c) 2026 HanYe0817. Licensed under the MIT License.

using UnrealBuildTool;

public class EnhancedProjectile : ModuleRules
{
	public EnhancedProjectile(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",
				"AIModule",
				"StateTreeModule",
				"GameplayStateTreeModule",
				"GameplayTags",
				"Niagara",
				"PhysicsCore"
			}
			);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"Slate",
				"SlateCore",
				"IrisCore",
				"NetCore"
			}
			);
	}
}
