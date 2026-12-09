// Copyright TamerOnline. All Rights Reserved.

using UnrealBuildTool;

public class PTUI : ModuleRules
{
	// Native screen widgets are discovered by UHT from this module.
	public PTUI(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// UMG and CommonUI are public: the widget base classes in Public/ derive from their types.
		// PTGameplay and GameplayAbilities are public: Vitals/PTVitalBarWidget.h implements IPTAbilitySystemView and
		// holds FGameplayAttribute bindings.
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "UMG", "CommonUI", "PTCore", "PTGameplay", "GameplayAbilities", "DeveloperSettings", "SlateCore" });

		// Private until a public header needs them (then move to PublicDependencyModuleNames).
		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore", "CommonInput", "EnhancedInput", "InputCore", "GameplayTags", "PTOnline" });
	}
}
