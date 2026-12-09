// Copyright TamerOnline. All Rights Reserved.

#include "Appearance/PTAppearanceCatalog.h"
#include "Appearance/PTAppearanceRules.h"
#include "Appearance/PTAppearanceSettings.h"
#include "Appearance/PTLookDefinition.h"
#include "Appearance/PTOutfitDefinition.h"
#if WITH_EDITOR
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstance.h"
#include "Misc/DataValidation.h"
#endif

#define LOCTEXT_NAMESPACE "PTAppearanceCatalog"

const FPTBodyEntry* UPTAppearanceCatalog::FindBody(uint8 BodyId) const
{
	if (BodyId == 0)
	{
		return nullptr;
	}
	return Bodies.FindByPredicate([BodyId](const FPTBodyEntry& Body) { return Body.BodyId == BodyId; });
}

const UPTOutfitDefinition* UPTAppearanceCatalog::FindOutfit(uint16 OutfitId) const
{
	if (OutfitId == 0)
	{
		return nullptr;
	}
	// A linear search: requests are rare (a change, not a frame) and the list is small. A map comes if it ever shows up.
	const TObjectPtr<UPTOutfitDefinition>* Found = Outfits.FindByPredicate([OutfitId](const UPTOutfitDefinition* Outfit)
	{
		return Outfit && Outfit->OutfitId == OutfitId;
	});
	return Found ? Found->Get() : nullptr;
}

const UPTLookDefinition* UPTAppearanceCatalog::FindLook(uint16 LookId) const
{
	if (LookId == 0)
	{
		return nullptr;
	}
	const TObjectPtr<UPTLookDefinition>* Found = Looks.FindByPredicate([LookId](const UPTLookDefinition* Look)
	{
		return Look && Look->LookId == LookId;
	});
	return Found ? Found->Get() : nullptr;
}

const FPTNpcLook* UPTAppearanceCatalog::FindNpcLook(FName Key) const
{
	return Key.IsNone() ? nullptr : NpcLooks.FindByPredicate([Key](const FPTNpcLook& Look) { return Look.Key == Key; });
}

FPTAppearance UPTAppearanceCatalog::MakeStarterAppearance(uint8 BodyId) const
{
	FPTAppearance Result;
	const FPTBodyEntry* Body = FindBody(BodyId);
	if (!Body)
	{
		return Result;
	}
	Result.BodyId = BodyId;
	for (int32 Index = 0; Index < FMath::Min(Body->DefaultParts.Num(), static_cast<int32>(EPTBodyPart::Count)); ++Index)
	{
		Result.Parts[Index] = Body->DefaultParts[Index];
	}
	Result.SkinTone = DefaultSkinTone;
	FMemory::Memcpy(Result.Dye, DefaultDye, sizeof(Result.Dye));

	int32 Next = 0;
	for (const UPTOutfitDefinition* Outfit : Body->StarterOutfits)
	{
		if (Outfit && Next < FPTAppearance::MaxWorn)
		{
			Result.Worn[Next++] = Outfit->OutfitId;
		}
	}
	return Result;
}

FPTAppearanceColors UPTAppearanceCatalog::ResolveColors(const FPTAppearance& Appearance) const
{
	FPTAppearanceColors Colors;
	for (int32 Region = 0; Region < FPTAppearance::NumRegions; ++Region)
	{
		const uint8 Index = Appearance.Dye[Region];
		Colors.Dye[Region] = DyePalette.IsValidIndex(Index) ? DyePalette[Index] : FLinearColor::White;
	}
	Colors.Skin = SkinPalette.IsValidIndex(Appearance.SkinTone) ? SkinPalette[Appearance.SkinTone] : FLinearColor::White;
	return Colors;
}

#if WITH_EDITOR
EDataValidationResult UPTAppearanceCatalog::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);
	auto Fail = [&Context, &Result](const FText& Message)
	{
		Context.AddError(Message);
		Result = EDataValidationResult::Invalid;
	};

	const UPTAppearanceSettings* Settings = GetDefault<UPTAppearanceSettings>();
	UMaterialInterface* Master = Settings->OutfitMasterMaterial.LoadSynchronous();

	// Palettes: indices are uint8.
	if (DyePalette.IsEmpty() || DyePalette.Num() > 255)
	{
		Fail(FText::Format(LOCTEXT("DyePalette", "DyePalette has {0} colors; it needs 1 to 255."), FText::AsNumber(DyePalette.Num())));
	}
	if (SkinPalette.IsEmpty() || SkinPalette.Num() > 255)
	{
		Fail(FText::Format(LOCTEXT("SkinPalette", "SkinPalette has {0} colors; it needs 1 to 255."), FText::AsNumber(SkinPalette.Num())));
	}
	for (int32 Region = 0; Region < FPTAppearance::NumRegions; ++Region)
	{
		if (!IsValidDye(DefaultDye[Region]))
		{
			Fail(FText::Format(LOCTEXT("DefaultDye", "DefaultDye[{0}] = {1} is outside DyePalette."), FText::AsNumber(Region), FText::AsNumber(DefaultDye[Region])));
		}
	}
	if (!IsValidSkinTone(DefaultSkinTone))
	{
		Fail(LOCTEXT("DefaultSkin", "DefaultSkinTone is outside SkinPalette."));
	}

	// Bodies: unique ids, a mesh with one material slot per region, and a starter look that passes the rules.
	TSet<uint8> BodyIds;
	for (const FPTBodyEntry& Body : Bodies)
	{
		bool bDuplicate = false;
		BodyIds.Add(Body.BodyId, &bDuplicate);
		if (Body.BodyId == 0 || bDuplicate)
		{
			Fail(FText::Format(LOCTEXT("BodyId", "Body id {0} is 0 or used twice."), FText::AsNumber(Body.BodyId)));
		}
		const USkeletalMesh* Mesh = Body.Mesh.LoadSynchronous();
		if (!Mesh)
		{
			Fail(FText::Format(LOCTEXT("BodyMesh", "Body {0} has no mesh."), FText::AsNumber(Body.BodyId)));
			continue;
		}
		// A split body has one material slot per region. An unsplit body (none of them: the whole-body graybox) is
		// allowed and is only hidden whole, when the worn outfits cover every region. A body with some region slots
		// but not all is a mistake: the missing regions would show through outfits.
		TArray<FName> MissingSlots;
		for (int32 Region = 0; Region < FPTAppearance::NumRegions; ++Region)
		{
			const FName Slot = Settings->GetRegionMaterialSlot(static_cast<EPTAppearanceRegion>(Region));
			const bool bHasSlot = Mesh->GetMaterials().ContainsByPredicate([Slot](const FSkeletalMaterial& Material)
			{
				return Material.MaterialSlotName == Slot;
			});
			if (!bHasSlot)
			{
				MissingSlots.Add(Slot);
			}
		}
		if (!MissingSlots.IsEmpty() && MissingSlots.Num() < FPTAppearance::NumRegions)
		{
			Context.AddWarning(FText::Format(LOCTEXT("BodySlot", "Body {0} mesh {1} has only some region material slots (missing {2}): those regions can't be hidden under outfits."),
				FText::AsNumber(Body.BodyId), FText::FromString(Mesh->GetName()),
				FText::FromString(FString::JoinBy(MissingSlots, TEXT(", "), [](const FName& Name) { return Name.ToString(); }))));
		}
	}
	if (!FindBody(DefaultBodyId))
	{
		Fail(FText::Format(LOCTEXT("DefaultBody", "DefaultBodyId {0} is not a body."), FText::AsNumber(DefaultBodyId)));
	}

	// Outfits: unique ids, some slot, a mesh on the body's skeleton for every body it names, a master-material instance.
	TSet<uint16> OutfitIds;
	for (const UPTOutfitDefinition* Outfit : Outfits)
	{
		if (!Outfit)
		{
			Fail(LOCTEXT("NullOutfit", "Outfits has an empty entry."));
			continue;
		}
		const FText Name = FText::FromString(Outfit->GetName());
		bool bDuplicate = false;
		OutfitIds.Add(Outfit->OutfitId, &bDuplicate);
		if (Outfit->OutfitId == 0 || bDuplicate)
		{
			Fail(FText::Format(LOCTEXT("OutfitId", "Outfit {0}: id {1} is 0 or used twice."), Name, FText::AsNumber(Outfit->OutfitId)));
		}
		if (Outfit->Slots == 0)
		{
			Fail(FText::Format(LOCTEXT("OutfitSlots", "Outfit {0} occupies no slot."), Name));
		}
		for (const FPTBodyMesh& Entry : Outfit->Meshes)
		{
			const FPTBodyEntry* Body = FindBody(Entry.BodyId);
			const USkeletalMesh* Mesh = Entry.Mesh.LoadSynchronous();
			const USkeletalMesh* BodyMesh = Body ? Body->Mesh.LoadSynchronous() : nullptr;
			if (!Body || !Mesh)
			{
				Fail(FText::Format(LOCTEXT("OutfitMesh", "Outfit {0}: body {1} doesn't exist or has no mesh."), Name, FText::AsNumber(Entry.BodyId)));
			}
			else if (BodyMesh && Mesh->GetSkeleton() != BodyMesh->GetSkeleton())
			{
				Fail(FText::Format(LOCTEXT("OutfitSkeleton", "Outfit {0}: the mesh for body {1} is not on the body's skeleton (leader pose needs it)."), Name, FText::AsNumber(Entry.BodyId)));
			}
		}
		UMaterialInterface* Material = Outfit->Material.LoadSynchronous();
		UMaterialInstance* Instance = Cast<UMaterialInstance>(Material);
		if (!Material)
		{
			Fail(FText::Format(LOCTEXT("OutfitMaterial", "Outfit {0} has no material."), Name));
		}
		else if (Master && !(Instance && Instance->GetBaseMaterial() == Master->GetBaseMaterial()))
		{
			Fail(FText::Format(LOCTEXT("OutfitMaster", "Outfit {0}: material {1} is not an instance of {2} (the dye colors would be ignored)."),
				Name, FText::FromString(Material->GetName()), FText::FromString(Master->GetName())));
		}
	}

	// Looks: unique ids, Transform or Zone.
	TSet<uint16> LookIds;
	for (const UPTLookDefinition* Look : Looks)
	{
		if (!Look)
		{
			Fail(LOCTEXT("NullLook", "Looks has an empty entry."));
			continue;
		}
		bool bDuplicate = false;
		LookIds.Add(Look->LookId, &bDuplicate);
		if (Look->LookId == 0 || bDuplicate)
		{
			Fail(FText::Format(LOCTEXT("LookId", "Look {0}: id {1} is 0 or used twice."), FText::FromString(Look->GetName()), FText::AsNumber(Look->LookId)));
		}
		if (Look->AllowedLayer != EPTAppearanceLayer::Transform && Look->AllowedLayer != EPTAppearanceLayer::Zone)
		{
			Fail(FText::Format(LOCTEXT("LookLayer", "Look {0}: AllowedLayer must be Transform or Zone."), FText::FromString(Look->GetName())));
		}
	}

	// Starter looks must pass the same rules the server applies.
	for (const FPTBodyEntry& Body : Bodies)
	{
		for (const UPTOutfitDefinition* Outfit : Body.StarterOutfits)
		{
			if (!Outfit || FindOutfit(Outfit->OutfitId) != Outfit)
			{
				Fail(FText::Format(LOCTEXT("StarterUnregistered", "Body {0}: a starter outfit is empty or not in Outfits."), FText::AsNumber(Body.BodyId)));
			}
		}
		FString Reason;
		if (Body.BodyId != 0 && !PTAppearance::Validate(MakeStarterAppearance(Body.BodyId), *this, Reason))
		{
			Fail(FText::Format(LOCTEXT("StarterInvalid", "Body {0}: the starter look is invalid: {1}"), FText::AsNumber(Body.BodyId), FText::FromString(Reason)));
		}
	}
	return Result;
}
#endif

#undef LOCTEXT_NAMESPACE
