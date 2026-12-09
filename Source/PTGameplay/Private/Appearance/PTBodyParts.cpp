// Copyright TamerOnline. All Rights Reserved.

#include "Appearance/PTBodyParts.h"

const FPTBodyPartEntry* UPTBodyPartCatalog::FindPart(EPTBodyPart Type, uint8 PartId) const
{
	return PartId == 0 ? nullptr : Parts.FindByPredicate([Type, PartId](const FPTBodyPartEntry& Entry) { return Entry.Type == Type && Entry.PartId == PartId; });
}

TArray<FString> UPTBodyPartCatalog::ValidateData() const
{
	TArray<FString> Problems;
	TSet<int32> Seen;
	for (const FPTBodyPartEntry& Entry : Parts)
	{
		const FString Name = FString::Printf(TEXT("%s %d"), *UEnum::GetValueAsString(Entry.Type), Entry.PartId);
		if (Entry.PartId == 0)
		{
			Problems.Add(FString::Printf(TEXT("%s: id 0 means \"the body's own\" and can't be an entry"), *Name));
		}
		if (Entry.Type >= EPTBodyPart::Count)
		{
			Problems.Add(FString::Printf(TEXT("%s: not a part type"), *Name));
		}
		const int32 Key = static_cast<int32>(Entry.Type) * 256 + Entry.PartId;
		if (Seen.Contains(Key))
		{
			Problems.Add(FString::Printf(TEXT("%s: the id is used twice in its type"), *Name));
		}
		Seen.Add(Key);
		if (Entry.NameKey.IsNone())
		{
			Problems.Add(FString::Printf(TEXT("%s: no name"), *Name));
		}
		if (Entry.Mesh.IsNull() == Entry.RigidMesh.IsNull())
		{
			Problems.Add(FString::Printf(TEXT("%s: needs exactly one mesh, skinned or rigid"), *Name));
		}
		const FVector Scale = Entry.Offset.GetScale3D();
		if (Entry.Offset.ContainsNaN() || Scale.GetMin() <= 0.f)
		{
			Problems.Add(FString::Printf(TEXT("%s: the offset is not a valid transform (its scale must be positive)"), *Name));
		}
		if (!Entry.RigidMesh.IsNull() && Entry.Bone.IsNone())
		{
			Problems.Add(FString::Printf(TEXT("%s: a rigid part needs the bone it rides"), *Name));
		}
	}
	if (HairPalette.IsEmpty() || EyePalette.IsEmpty())
	{
		Problems.Add(TEXT("the hair and eye palettes need at least one colour each"));
	}
	for (const TArray<FLinearColor>* Palette : { &HairPalette, &EyePalette })
	{
		if (Palette->Num() > 256)
		{
			Problems.Add(TEXT("a palette index must fit in a byte (256 colours at most)"));
		}
		for (const FLinearColor& Color : *Palette)
		{
			if (FVector3f(Color.R, Color.G, Color.B).ContainsNaN() || FMath::Min3(Color.R, Color.G, Color.B) < 0.f || FMath::Max3(Color.R, Color.G, Color.B) > 1.f)
			{
				Problems.Add(TEXT("a palette colour must be between 0 and 1"));
			}
		}
	}
	return Problems;
}

bool PTBodyParts::Validate(const FPTAppearance& Appearance, const UPTBodyPartCatalog* Catalog, FString& OutReason)
{
	// Reserved controls have no visual effect and cannot be accepted as implemented sliders.
	if (Appearance.Sliders[1] != NeutralSlider || Appearance.Sliders[2] != NeutralSlider)
	{
		OutReason = TEXT("reserved sliders must remain neutral");
		return false;
	}
	for (int32 Type = 0; Type < static_cast<int32>(EPTBodyPart::Count); ++Type)
	{
		const uint8 PartId = Appearance.Parts[Type];
		if (PartId == 0)
		{
			continue;
		}
		const FPTBodyPartEntry* Entry = Catalog ? Catalog->FindPart(static_cast<EPTBodyPart>(Type), PartId) : nullptr;
		if (!Entry)
		{
			OutReason = FString::Printf(TEXT("part %d of type %d does not exist"), PartId, Type);
			return false;
		}
		if (Entry->BodyId != 0 && Entry->BodyId != Appearance.BodyId)
		{
			OutReason = FString::Printf(TEXT("part %d of type %d is not made for body %d"), PartId, Type, Appearance.BodyId);
			return false;
		}
	}
	// Colour 0 is always there (the first of each palette, or "none" with no catalog).
	if (Appearance.HairColor != 0 && (!Catalog || !Catalog->HairPalette.IsValidIndex(Appearance.HairColor)))
	{
		OutReason = FString::Printf(TEXT("hair colour %d is outside the palette"), Appearance.HairColor);
		return false;
	}
	if (Appearance.EyeColor != 0 && (!Catalog || !Catalog->EyePalette.IsValidIndex(Appearance.EyeColor)))
	{
		OutReason = FString::Printf(TEXT("eye colour %d is outside the palette"), Appearance.EyeColor);
		return false;
	}
	return true;
}

float PTBodyParts::HeightScale(uint8 Slider)
{
	return Slider <= NeutralSlider ? FMath::Lerp(0.92f, 1.f, static_cast<float>(Slider) / NeutralSlider)
		: FMath::Lerp(1.f, 1.08f, static_cast<float>(Slider - NeutralSlider) / (255 - NeutralSlider));
}

FLinearColor PTBodyParts::TintOf(EPTBodyPart Type, const FPTAppearance& Appearance, const UPTBodyPartCatalog* Catalog)
{
	if (!Catalog)
	{
		return FLinearColor::White;
	}
	if (Type == EPTBodyPart::Hair)
	{
		return Catalog->HairPalette.IsValidIndex(Appearance.HairColor) ? Catalog->HairPalette[Appearance.HairColor] : FLinearColor::White;
	}
	if (Type == EPTBodyPart::Eyes || Type == EPTBodyPart::Brows)
	{
		// Brows take the hair's colour, eyes their own.
		const TArray<FLinearColor>& Palette = Type == EPTBodyPart::Eyes ? Catalog->EyePalette : Catalog->HairPalette;
		const uint8 Index = Type == EPTBodyPart::Eyes ? Appearance.EyeColor : Appearance.HairColor;
		return Palette.IsValidIndex(Index) ? Palette[Index] : FLinearColor::White;
	}
	return FLinearColor::White;
}

bool PTBodyParts::ParseType(const FString& Name, EPTBodyPart& OutType)
{
	static const TCHAR* Names[] = { TEXT("Head"), TEXT("Hair"), TEXT("Eyes"), TEXT("Brows"), TEXT("Underwear") };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Names); ++Index)
	{
		if (Name.Equals(Names[Index], ESearchCase::IgnoreCase))
		{
			OutType = static_cast<EPTBodyPart>(Index);
			return true;
		}
	}
	return false;
}
