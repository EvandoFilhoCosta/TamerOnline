// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PTPlaceholderImportLibrary.generated.h"

class UMaterialInterface;
class USkeletalMesh;

/**
 * Editor helpers for the local placeholder import (M2 S3, Tools/unreal/m2s3_import_placeholders.py): numbers Unreal
 * Python cannot read on its own.
 */
UCLASS()
class PTEDITOR_API UPTPlaceholderImportLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * A skeletal mesh's budget numbers, one "key=value" per line: bones, root, height_cm (reference pose bounds),
	 * lods, tris_lod0, sections_lod0, material_slots (names joined by "|"), morph_targets. Empty for null.
	 */
	UFUNCTION(BlueprintCallable, Category = "TamerOnline|Placeholder")
	static FString DescribeSkeletalMesh(USkeletalMesh* Mesh);

	/**
	 * Puts Materials[i] on material slot i of Mesh and marks it dirty (the caller saves it). Python can't do this:
	 * USkeletalMesh::Materials is a transient property behind a setter, and edits to its struct copies are lost.
	 * Returns how many slots were set.
	 */
	UFUNCTION(BlueprintCallable, Category = "TamerOnline|Placeholder")
	static int32 SetSkeletalMeshMaterials(USkeletalMesh* Mesh, const TArray<UMaterialInterface*>& Materials);

	/**
	 * Turns on the rebuild of normals (weighted) and MikkTSpace tangents on every LOD's build settings, then rebuilds
	 * the mesh (the caller saves it). The placeholder FBX has no smoothing groups and its split vertices along UV seams
	 * disagree, so the seams showed (the user's night block 6). Python can't edit LODInfo: struct copies are lost.
	 * Returns how many LODs were set.
	 */
	UFUNCTION(BlueprintCallable, Category = "TamerOnline|Placeholder")
	static int32 RecomputeNormalsAndTangents(USkeletalMesh* Mesh);
};
