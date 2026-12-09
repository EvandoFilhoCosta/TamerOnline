// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

// Thin primary game module: IMPLEMENT_PRIMARY_GAME_MODULE only. Game code lives in the PT* modules.
public class TamerOnline : ModuleRules
{
	public TamerOnline(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine" });
	}
}
