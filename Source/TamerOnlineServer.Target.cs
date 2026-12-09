// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

// The dedicated server (docs/pipeline/server-linux.md). It builds only with an engine compiled from source: the
// Launcher engine has no server binaries. The editor and the game targets never need it.
public class TamerOnlineServerTarget : TargetRules
{
	public TamerOnlineServerTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Server;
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
