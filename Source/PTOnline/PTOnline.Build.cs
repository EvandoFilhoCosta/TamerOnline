// Copyright TamerOnline. All Rights Reserved.

using UnrealBuildTool;

public class PTOnline : ModuleRules
{
	public PTOnline(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "DeveloperSettings" });

		// Private until a public header needs them (then move to PublicDependencyModuleNames).
		PrivateDependencyModuleNames.AddRange(new string[] { "PTCore", "PTGameplay", "HTTP", "Json", "JsonUtilities" });

		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			PublicSystemLibraries.Add("crypt32.lib"); // DPAPI: the kept session (UPTOnlineSubsystem)
		}
	}
}
