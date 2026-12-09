// Copyright TamerOnline. All Rights Reserved.

using UnrealBuildTool;

/// Dev/test only: the acceptance battery's Gauntlet controllers (docs/pipeline/acceptance-battery.md, ADR-009).
/// Never part of a Shipping build: the targets skip it and TamerOnline.uproject denies it for Shipping.
public class PTTest : ModuleRules
{
	public PTTest(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "DeveloperSettings" });

		// Private until a public header needs them (then move to PublicDependencyModuleNames).
		PrivateDependencyModuleNames.AddRange(new string[] { "PTCore", "PTGameplay", "Gauntlet", "GameplayAbilities", "GameplayTags", "EnhancedInput", "Json", "NetCore", "ApplicationCore", "AssetRegistry", "PTUI", "UMG", "CommonInput", "InputCore" });
	}
}
