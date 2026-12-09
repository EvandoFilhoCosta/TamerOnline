// Copyright TamerOnline. All Rights Reserved.

using UnrealBuildTool;

public class PTEditor : ModuleRules
{
	public PTEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine" });

		// Private until a public header needs them (then move to PublicDependencyModuleNames).
		PrivateDependencyModuleNames.AddRange(new string[] { "PTCore", "PTGameplay", "UnrealEd", "AssetRegistry", "AssetTools", "DataValidation", "GameplayTags", "GameplayAbilities", "DeveloperToolSettings", "StateTreeModule", "StateTreeEditorModule", "GameplayStateTreeModule", "AIModule", "EditorScriptingUtilities", "PropertyBindingUtils", "NavigationSystem", "RHI", "Niagara", "NiagaraCore", "NiagaraEditor", "ImageCore", "Landscape", "MeshUtilities", "Foliage" });
	}
}
