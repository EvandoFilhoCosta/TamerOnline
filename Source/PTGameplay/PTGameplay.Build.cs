// Copyright TamerOnline. All Rights Reserved.

using UnrealBuildTool;

public class PTGameplay : ModuleRules
{
	public PTGameplay(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// PTCore is public: PTFadeableComponent.h implements IPTFadeable.
		// GAS is public: the attribute sets, UPTGameplayEffect and the ASC owners derive from or expose its types.
		// DeveloperSettings is public: Progression/PTProgressionSettings.h derives from UDeveloperSettings.
		// AIModule and StateTreeModule are public: Creatures/PTPartnerAIController.h derives from AAIController and
		// FStateTreeTaskCommonBase (M2 S5).
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "PTCore", "GameplayAbilities", "GameplayTags", "GameplayTasks", "DeveloperSettings", "AIModule", "StateTreeModule" });

		// Private until a public header needs them (then move to PublicDependencyModuleNames).
		PrivateDependencyModuleNames.AddRange(new string[] { "EnhancedInput", "NavigationSystem", "GameplayStateTreeModule", "Niagara", "NetCore", "CommonInput", "UMG", "CoreOnline", "AssetRegistry", "Json", "JsonUtilities", "Slate", "SlateCore", "InputCore" });
	}
}
