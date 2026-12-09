// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class TamerOnlineEditorTarget : TargetRules
{
	public TamerOnlineEditorTarget( TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.AddRange(new string[] { "TamerOnline", "PTCore", "PTGameplay", "PTUI", "PTOnline", "PTEditor", "PTTest" });
	}
}
