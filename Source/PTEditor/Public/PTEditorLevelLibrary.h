// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PTEditorLevelLibrary.generated.h"

/**
 * Editor helpers for the level scripts (Tools/unreal/*.py) that Unreal Python can't do on its own.
 */
UCLASS()
class PTEDITOR_API UPTEditorLevelLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Builds the world's navigation now and waits for it (UNavigationSystemV1::Build, what Build > Build Paths runs).
	 * The RebuildNavigation console command is asynchronous: in a headless session nothing ticks, so the level would
	 * be saved before the tiles exist (the user's block 8 found this). Returns false without a navigation system.
	 */
	UFUNCTION(BlueprintCallable, Category = "TamerOnline|Level", meta = (WorldContext = "WorldContextObject"))
	static bool BuildNavigationNow(UObject* WorldContextObject);

	/**
	 * Waits for every pending shader and asset compilation (materials compile asynchronously: a script reading a
	 * material's statistics right after recompiling it reads zeros). Run with a real RHI, not -nullrhi.
	 */
	UFUNCTION(BlueprintCallable, Category = "TamerOnline|Level")
	static void FinishCompilation();

	/**
	 * Places one actor in the editor world that draws Mesh at every transform as hierarchical instances (culled and
	 * LOD'd per instance): the copies of one model of an imported map (Tools/unreal/world01_build.py). With
	 * bCollision false the copies are walked through (flowers, ferns). bFoliage: grass tufts, thinned by the graphics
	 * quality (foliage.DensityScale), no shadow, gone past 60 m. Returns the actor, or null.
	 */
	UFUNCTION(BlueprintCallable, Category = "TamerOnline|Level", meta = (WorldContext = "WorldContextObject"))
	static AActor* SpawnInstances(UObject* WorldContextObject, class UStaticMesh* Mesh, const TArray<FTransform>& Transforms, const FString& Label, bool bCollision, bool bFoliage = false);

	/** The material of the ground's triangle under (X, Y), traced down from Top: its name, or empty (map scripts: grass where the ground is grass). */
	UFUNCTION(BlueprintCallable, Category = "TamerOnline|Editor", meta = (WorldContext = "WorldContextObject"))
	static FString SurfaceAt(UObject* WorldContextObject, float X, float Y, float Top);

	/**
	 * The colour of the ground's own picture under (X, Y): the material's diffuse texture read at the hit's UV (a baked
	 * ground tells grass, dirt and stone apart by colour). Alpha is -1 when there is none. Needs bSupportUVFromHitResults.
	 */
	UFUNCTION(BlueprintCallable, Category = "TamerOnline|Editor", meta = (WorldContext = "WorldContextObject"))
	static FLinearColor GroundColorAt(UObject* WorldContextObject, float X, float Y, float Top);

	/**
	 * Creates (or refreshes) a Font Face asset from a .ttf, with the file's bytes inside the asset (so it cooks).
	 * AssetPath is "/Game/.../FF_Name". For Tools/unreal/ui_import_fonts.py: the engine's own font import asks questions
	 * in a dialog. Returns false when the file can't be read or the package can't be saved.
	 */
	UFUNCTION(BlueprintCallable, Category = "TamerOnline|UI")
	static bool ImportFontFace(const FString& TtfPath, const FString& AssetPath);

	/**
	 * A material's compile errors on this machine's shader platform, after waiting for the compilation; empty when it
	 * compiled. A script's gate for materials it builds (statistics read zeros in a commandlet).
	 */
	UFUNCTION(BlueprintCallable, Category = "TamerOnline|Level")
	static FString GetMaterialCompileErrors(class UMaterial* Material);

	/**
	 * Gives the landscapes of the world's current level one new identity (LandscapeGuid). A copied map keeps its
	 * source's identity, and two landscapes of one identity in a world are taken for one landscape: the copied islands
	 * of L_Pirate (Tools/unreal/pirate_islands.py) get their own. Save the level afterwards. Returns how many changed.
	 */
	UFUNCTION(BlueprintCallable, Category = "TamerOnline|Level", meta = (WorldContext = "WorldContextObject"))
	static int32 RenewLandscapeGuids(UObject* WorldContextObject);

	/**
	 * A static mesh (PackageName "/Game/.../SM_Name", replacing an older one) of Mesh in its reference pose, turned by
	 * Rotation and scaled by Scale: a creature drawn by a Niagara mesh renderer, which takes only static meshes (the
	 * pirate island's Creature129). Returns it, or null.
	 */
	UFUNCTION(BlueprintCallable, Category = "TamerOnline|Level", meta = (WorldContext = "WorldContextObject"))
	static class UStaticMesh* MakeStaticMeshFromSkeletal(UObject* WorldContextObject, class USkeletalMesh* Mesh, FRotator Rotation, float Scale, const FString& PackageName);

	/**
	 * Removes the painted foliage of the world's current level whose instances stand within Radius (cm, across the
	 * ground) of Center: the room a script needs for buildings (the starting island's town, pirate_islands.py).
	 * Returns how many instances went. Save the level afterwards.
	 */
	UFUNCTION(BlueprintCallable, Category = "TamerOnline|Level", meta = (WorldContext = "WorldContextObject"))
	static int32 RemoveFoliageNear(UObject* WorldContextObject, FVector Center, float Radius);
};
