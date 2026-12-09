// Copyright TamerOnline. All Rights Reserved.

#include "PTPlaceholderImportLibrary.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInterface.h"
#include "Rendering/SkeletalMeshModel.h"

FString UPTPlaceholderImportLibrary::DescribeSkeletalMesh(USkeletalMesh* Mesh)
{
	if (!Mesh)
	{
		return FString();
	}
	const FReferenceSkeleton& RefSkeleton = Mesh->GetRefSkeleton();
	const FBox Bounds = Mesh->GetImportedBounds().GetBox();

	int32 Triangles = 0;
	int32 Sections = 0;
	const FSkeletalMeshModel* Model = Mesh->GetImportedModel();
	if (Model && Model->LODModels.Num() > 0)
	{
		for (const FSkelMeshSection& Section : Model->LODModels[0].Sections)
		{
			Triangles += Section.NumTriangles;
		}
		Sections = Model->LODModels[0].Sections.Num();
	}

	TArray<FString> Slots;
	for (const FSkeletalMaterial& Material : Mesh->GetMaterials())
	{
		Slots.Add(Material.MaterialSlotName.ToString());
	}

	TArray<FString> Lines;
	Lines.Add(FString::Printf(TEXT("bones=%d"), RefSkeleton.GetNum()));
	Lines.Add(FString::Printf(TEXT("root=%s"), RefSkeleton.GetNum() > 0 ? *RefSkeleton.GetBoneName(0).ToString() : TEXT("")));
	Lines.Add(FString::Printf(TEXT("height_cm=%.1f"), Bounds.IsValid ? Bounds.Max.Z - Bounds.Min.Z : 0.));
	Lines.Add(FString::Printf(TEXT("lods=%d"), Mesh->GetLODNum()));
	Lines.Add(FString::Printf(TEXT("tris_lod0=%d"), Triangles));
	Lines.Add(FString::Printf(TEXT("sections_lod0=%d"), Sections));
	Lines.Add(FString::Printf(TEXT("material_slots=%s"), *FString::Join(Slots, TEXT("|"))));
	Lines.Add(FString::Printf(TEXT("morph_targets=%d"), Mesh->GetMorphTargets().Num()));
	return FString::Join(Lines, TEXT("\n"));
}

int32 UPTPlaceholderImportLibrary::SetSkeletalMeshMaterials(USkeletalMesh* Mesh, const TArray<UMaterialInterface*>& Materials)
{
	if (!Mesh)
	{
		return 0;
	}
	Mesh->Modify();
	TArray<FSkeletalMaterial>& Slots = Mesh->GetMaterials();
	const int32 Count = FMath::Min(Slots.Num(), Materials.Num());
	for (int32 Index = 0; Index < Count; ++Index)
	{
		Slots[Index].MaterialInterface = Materials[Index];
	}
	Mesh->PostEditChange();
	Mesh->MarkPackageDirty();
	return Count;
}

int32 UPTPlaceholderImportLibrary::RecomputeNormalsAndTangents(USkeletalMesh* Mesh)
{
	if (!Mesh)
	{
		return 0;
	}
	int32 Lods = 0;
	for (int32 Index = 0; Index < Mesh->GetLODNum(); ++Index)
	{
		if (FSkeletalMeshLODInfo* Info = Mesh->GetLODInfo(Index))
		{
			Info->BuildSettings.bRecomputeNormals = true;
			Info->BuildSettings.bRecomputeTangents = true;
			Info->BuildSettings.bUseMikkTSpace = true;
			Info->BuildSettings.bComputeWeightedNormals = true;
			++Lods;
		}
	}
	if (Lods > 0)
	{
		Mesh->Build(); // regenerates the render data from the imported source with the new settings
		Mesh->MarkPackageDirty();
	}
	return Lods;
}
