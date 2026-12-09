// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class TamerOnlineTarget : TargetRules
{
	public TamerOnlineTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.AddRange(new string[] { "TamerOnline", "PTCore", "PTGameplay", "PTUI", "PTOnline" });

		// The acceptance battery (dev/test only, ADR-009): never in Shipping.
		if (Target.Configuration != UnrealTargetConfiguration.Shipping)
		{
			ExtraModuleNames.Add("PTTest");
		}
	}
}
