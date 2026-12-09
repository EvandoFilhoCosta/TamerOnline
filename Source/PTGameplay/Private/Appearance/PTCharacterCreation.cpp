// Copyright TamerOnline. All Rights Reserved.

#include "Appearance/PTCharacterCreation.h"
#include "Appearance/PTAppearanceCatalog.h"
#include "Appearance/PTAppearanceRules.h"
#include "Appearance/PTBodyParts.h"
#include "Appearance/PTOutfitDefinition.h"

TArray<uint8> PTCharacterCreation::Bodies(const UPTAppearanceCatalog& Catalog)
{
	TArray<uint8> Result;
	for (const uint8 BodyId : Catalog.CreationBodies)
	{
		if (Catalog.FindBody(BodyId))
		{
			Result.AddUnique(BodyId);
		}
	}
	if (Result.IsEmpty())
	{
		for (const FPTBodyEntry& Body : Catalog.Bodies)
		{
			Result.AddUnique(Body.BodyId);
		}
	}
	return Result;
}

TArray<uint8> PTCharacterCreation::HairParts(const UPTBodyPartCatalog* Parts, uint8 BodyId)
{
	TArray<uint8> Result;
	if (Parts)
	{
		for (const FPTBodyPartEntry& Entry : Parts->Parts)
		{
			if (Entry.Type == EPTBodyPart::Hair && Entry.PartId != 0 && (Entry.BodyId == 0 || Entry.BodyId == BodyId))
			{
				Result.AddUnique(Entry.PartId);
			}
		}
	}
	Result.Add(0);
	return Result;
}

namespace PTCreationPrivate
{
	bool Fits(const UPTAppearanceCatalog& Catalog, uint8 BodyId, const FPTStarterPreset& Preset)
	{
		bool bFits = !Preset.Outfits.IsEmpty();
		for (const UPTOutfitDefinition* Outfit : Preset.Outfits)
		{
			bFits = bFits && Outfit && Outfit->bStarter && Catalog.FindOutfit(Outfit->OutfitId) == Outfit && Outfit->SupportsBody(BodyId);
		}
		return bFits;
	}
}

TArray<FPTCreationSlot> PTCharacterCreation::Slots(const UPTAppearanceCatalog& Catalog, uint8 BodyId)
{
	TArray<FPTCreationSlot> Result;
	for (int32 SlotIndex = 0; SlotIndex < static_cast<int32>(EPTOutfitSlot::Count); ++SlotIndex)
	{
		const EPTOutfitSlot Slot = static_cast<EPTOutfitSlot>(SlotIndex);
		bool bFilled = false;
		bool bEmpty = false;
		TSet<uint16> Offered;
		for (const FPTStarterPreset& Preset : Catalog.StarterPresets)
		{
			if (!PTCreationPrivate::Fits(Catalog, BodyId, Preset))
			{
				continue;
			}
			bool bPresetFills = false;
			for (const UPTOutfitDefinition* Outfit : Preset.Outfits)
			{
				if (Outfit->OccupiesSlot(Slot))
				{
					Offered.Add(Outfit->OutfitId);
					bPresetFills = true;
					bFilled = true;
				}
			}
			bEmpty = bEmpty || !bPresetFills;
		}
		if (Catalog.StarterPresets.IsEmpty())
		{
			if (const FPTBodyEntry* Body = Catalog.FindBody(BodyId))
			{
				for (const UPTOutfitDefinition* Outfit : Body->StarterOutfits)
				{
					if (Outfit && Outfit->bStarter && Catalog.FindOutfit(Outfit->OutfitId) == Outfit && Outfit->SupportsBody(BodyId) && Outfit->OccupiesSlot(Slot))
					{
						Offered.Add(Outfit->OutfitId);
						bFilled = true;
					}
				}
			}
		}
		if (!bFilled)
		{
			continue;
		}
		FPTCreationSlot& Row = Result.AddDefaulted_GetRef();
		Row.Slot = Slot;
		if (bEmpty)
		{
			Row.OutfitIds.Add(0);
		}
		for (const UPTOutfitDefinition* Outfit : Catalog.Outfits)
		{
			if (Outfit && Offered.Contains(Outfit->OutfitId))
			{
				Row.OutfitIds.Add(Outfit->OutfitId);
			}
		}
	}
	return Result;
}

TArray<uint8> PTCharacterCreation::Colours(const UPTAppearanceCatalog& Catalog, EPTAppearanceRegion Region)
{
	TArray<uint8> Result;
	if (static_cast<int32>(Region) >= FPTAppearance::NumRegions)
	{
		return Result;
	}
	for (int32 Index = 0; Index < Catalog.DyePalette.Num() && Index <= MAX_uint8; ++Index)
	{
		Result.Add(static_cast<uint8>(Index));
	}
	return Result;
}

TArray<uint8> PTCharacterCreation::ShownColours(const UPTAppearanceCatalog& Catalog, EPTAppearanceRegion Region, int32 Max)
{
	const TArray<uint8> All = Colours(Catalog, Region);
	TArray<uint8> Shown;
	if (All.IsEmpty() || Max <= 0)
	{
		return Shown;
	}
	const uint8 Default = Catalog.DefaultDye[static_cast<int32>(Region)];
	if (All.Contains(Default))
	{
		Shown.Add(Default);
	}
	// The rest of the room goes to the palette, spread evenly from its first colour to its last.
	const int32 Room = FMath::Min(Max, All.Num());
	for (int32 Index = 0; Shown.Num() < Room && Index < Room; ++Index)
	{
		Shown.AddUnique(All[Room > 1 ? Index * (All.Num() - 1) / (Room - 1) : 0]);
	}
	return Shown;
}

EPTAppearanceRegion PTCharacterCreation::RegionForSlot(EPTOutfitSlot Slot)
{
	switch (Slot)
	{
	case EPTOutfitSlot::Hair:
	case EPTOutfitSlot::Hat:
	case EPTOutfitSlot::Accessory: // glasses ride the head (F31 of 18/10)
		return EPTAppearanceRegion::Head;
	case EPTOutfitSlot::Bottom:
		return EPTAppearanceRegion::Legs;
	case EPTOutfitSlot::Shoes:
		return EPTAppearanceRegion::Feet;
	default:
		return EPTAppearanceRegion::Body;
	}
}

FPTCreationChoice PTCharacterCreation::DefaultChoice(const UPTAppearanceCatalog& Catalog, const UPTBodyPartCatalog* Parts, uint8 BodyId)
{
	const FPTAppearance Starter = Catalog.MakeStarterAppearance(BodyId);
	FPTCreationChoice Choice;
	Choice.BodyId = BodyId;
	Choice.SkinTone = Starter.SkinTone;
	Choice.HairColor = Starter.HairColor;
	FMemory::Memcpy(Choice.Dye, Catalog.DefaultDye, sizeof(Choice.Dye));
	const TArray<uint8> Hairs = HairParts(Parts, BodyId);
	const uint8 DefaultHair = Starter.Parts[static_cast<int32>(EPTBodyPart::Hair)];
	// A body with no hair of its own starts on the first one offered (never bald by accident).
	Choice.HairPart = DefaultHair != 0 && Hairs.Contains(DefaultHair) ? DefaultHair : Hairs[0];
	for (const FPTCreationSlot& Slot : Slots(Catalog, BodyId))
	{
		if (!Slot.OutfitIds.IsEmpty())
		{
			Choice.Outfits[static_cast<int32>(Slot.Slot)] = Slot.OutfitIds[0];
		}
	}
	return Choice;
}

FPTAppearance PTCharacterCreation::MakeNpcAppearance(const UPTAppearanceCatalog& Catalog, const UPTBodyPartCatalog* Parts, const FPTNpcLook& Look)
{
	FPTAppearance Result = Catalog.MakeStarterAppearance(Look.BodyId);
	if (Result.BodyId == 0)
	{
		return Result;
	}
	Result.SkinTone = Look.SkinTone;
	Result.HairColor = Look.HairColor;
	Result.EyeColor = Look.EyeColor;
	if (Look.HairPart != 0)
	{
		Result.Parts[static_cast<int32>(EPTBodyPart::Hair)] = Look.HairPart;
	}
	if (!Look.Outfits.IsEmpty())
	{
		FMemory::Memzero(Result.Worn, sizeof(Result.Worn));
		for (const UPTOutfitDefinition* Outfit : Look.Outfits)
		{
			if (!Outfit || !PTAppearance::Wear(Result, *Outfit, Catalog))
			{
				return FPTAppearance();
			}
		}
	}
	FMemory::Memcpy(Result.Dye, Look.Dye, sizeof(Result.Dye));
	FString Reason;
	return PTAppearance::Validate(Result, Catalog, Reason) && PTBodyParts::Validate(Result, Parts, Reason) ? Result : FPTAppearance();
}

FPTAppearance PTCharacterCreation::MakeAppearance(const UPTAppearanceCatalog& Catalog, const UPTBodyPartCatalog* Parts, const FPTCreationChoice& Choice)
{
	FPTAppearance Result = Catalog.MakeStarterAppearance(Choice.BodyId);
	if (Result.BodyId == 0)
	{
		return Result;
	}
	if (Catalog.IsValidSkinTone(Choice.SkinTone))
	{
		Result.SkinTone = Choice.SkinTone;
	}
	if (Parts && Parts->HairPalette.IsValidIndex(Choice.HairColor))
	{
		Result.HairColor = Choice.HairColor;
	}
	if (HairParts(Parts, Choice.BodyId).Contains(Choice.HairPart))
	{
		Result.Parts[static_cast<int32>(EPTBodyPart::Hair)] = Choice.HairPart;
	}

	FPTAppearance Dressed = Result;
	FMemory::Memzero(Dressed.Worn, sizeof(Dressed.Worn));
	bool bWorn = true;
	TSet<uint16> Selected;
	for (const FPTCreationSlot& Slot : Slots(Catalog, Choice.BodyId))
	{
		const uint16 Chosen = Choice.Outfits[static_cast<int32>(Slot.Slot)];
		const uint16 OutfitId = Slot.OutfitIds.Contains(Chosen) ? Chosen : Slot.OutfitIds[0];
		if (OutfitId != 0)
		{
			Selected.Add(OutfitId);
		}
	}
	for (const UPTOutfitDefinition* Outfit : Catalog.Outfits)
	{
		if (Outfit && Selected.Contains(Outfit->OutfitId))
		{
			bWorn = bWorn && PTAppearance::Wear(Dressed, *Outfit, Catalog);
		}
	}
	for (int32 Region = 0; Region < FPTAppearance::NumRegions; ++Region)
	{
		if (Colours(Catalog, static_cast<EPTAppearanceRegion>(Region)).Contains(Choice.Dye[Region]))
		{
			Dressed.Dye[Region] = Choice.Dye[Region];
		}
	}
	// A combination that cannot be worn whole leaves the body's own starter clothes.
	if (bWorn)
	{
		Result = Dressed;
	}
	return Result;
}

bool PTCharacterCreation::IsCreationLook(const UPTAppearanceCatalog& Catalog, const UPTBodyPartCatalog* Parts, const FPTAppearance& Appearance)
{
	FString Reason;
	if (!Bodies(Catalog).Contains(Appearance.BodyId) || !PTAppearance::Validate(Appearance, Catalog, Reason) || !PTBodyParts::Validate(Appearance, Parts, Reason))
	{
		return false;
	}
	const TArray<FPTCreationSlot> Offered = Slots(Catalog, Appearance.BodyId);
	for (const uint16 OutfitId : Appearance.Worn)
	{
		if (OutfitId == 0)
		{
			continue;
		}
		bool bOffered = false;
		for (const FPTCreationSlot& Slot : Offered)
		{
			bOffered = bOffered || Slot.OutfitIds.Contains(OutfitId);
		}
		if (!bOffered)
		{
			return false;
		}
	}
	for (int32 Region = 0; Region < FPTAppearance::NumRegions; ++Region)
	{
		if (!Colours(Catalog, static_cast<EPTAppearanceRegion>(Region)).Contains(Appearance.Dye[Region]))
		{
			return false;
		}
	}
	return true;
}
