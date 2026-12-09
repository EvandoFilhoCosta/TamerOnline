// Copyright TamerOnline. All Rights Reserved.

#include "Appearance/PTAppearanceTypes.h"
#include "Appearance/PTOutfitDefinition.h"

bool FPTAppearance::IsWearing(uint16 OutfitId) const
{
	if (OutfitId == 0)
	{
		return false;
	}
	for (const uint16 Id : Worn)
	{
		if (Id == OutfitId)
		{
			return true;
		}
	}
	return false;
}

int32 FPTAppearance::NumWorn() const
{
	int32 Count = 0;
	for (const uint16 Id : Worn)
	{
		Count += Id != 0 ? 1 : 0;
	}
	return Count;
}

bool FPTAppearance::operator==(const FPTAppearance& Other) const
{
	return BodyId == Other.BodyId && SkinTone == Other.SkinTone
		&& FMemory::Memcmp(Worn, Other.Worn, sizeof(Worn)) == 0
		&& FMemory::Memcmp(Dye, Other.Dye, sizeof(Dye)) == 0
		&& FMemory::Memcmp(Parts, Other.Parts, sizeof(Parts)) == 0 && HairColor == Other.HairColor && EyeColor == Other.EyeColor
		&& FMemory::Memcmp(Sliders, Other.Sliders, sizeof(Sliders)) == 0;
}

FString FPTAppearance::ToString() const
{
	return FString::Printf(TEXT("body %d skin %d worn [%d %d %d %d %d %d] dye [%d %d %d %d] parts [%d %d %d %d %d] hair %d eyes %d sliders [%d %d %d]"), BodyId, SkinTone,
		Worn[0], Worn[1], Worn[2], Worn[3], Worn[4], Worn[5], Dye[0], Dye[1], Dye[2], Dye[3],
		Parts[0], Parts[1], Parts[2], Parts[3], Parts[4], HairColor, EyeColor, Sliders[0], Sliders[1], Sliders[2]);
}

TSoftObjectPtr<USkeletalMesh> PTAppearance::FindBodyMesh(TConstArrayView<FPTBodyMesh> Meshes, uint8 BodyId, bool bAllowAnyBody)
{
	const FPTBodyMesh* Any = nullptr;
	for (const FPTBodyMesh& Entry : Meshes)
	{
		if (Entry.BodyId == BodyId && !Entry.Mesh.IsNull())
		{
			return Entry.Mesh;
		}
		if (bAllowAnyBody && Entry.BodyId == 0 && !Entry.Mesh.IsNull())
		{
			Any = &Entry;
		}
	}
	return Any ? Any->Mesh : TSoftObjectPtr<USkeletalMesh>();
}
