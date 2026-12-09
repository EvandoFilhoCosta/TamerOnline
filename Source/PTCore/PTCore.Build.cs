// Copyright TamerOnline. All Rights Reserved.

using UnrealBuildTool;

public class PTCore : ModuleRules
{
	public PTCore(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// GameplayTags is public: Net/PTRateLimiter.h and Net/PTNetTags.h use FGameplayTag / FNativeGameplayTag.
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "DeveloperSettings", "GameplayTags", "InputCore" });

		// Private until a public header needs them (then move to PublicDependencyModuleNames).
		PrivateDependencyModuleNames.AddRange(new string[] { "NetCore" });
	}
}
