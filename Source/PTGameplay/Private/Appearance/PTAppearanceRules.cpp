// Copyright TamerOnline. All Rights Reserved.

#include "Appearance/PTAppearanceRules.h"
#include "Appearance/PTAppearanceCatalog.h"
#include "Appearance/PTBodyParts.h"
#include "Appearance/PTOutfitDefinition.h"
#include "Components/PrimitiveComponent.h"

namespace PTAppearance
{
	FPTResolvedAppearance Resolve(const FPTAppearance& Appearance, const FPTAppearanceOverrides& Overrides)
	{
		FPTResolvedAppearance Result;
		if (Overrides.ZoneLookId != 0)
		{
			Result.Layer = EPTAppearanceLayer::Zone;
			Result.LookId = Overrides.ZoneLookId;
		}
		else if (Overrides.TransformLookId != 0)
		{
			Result.Layer = EPTAppearanceLayer::Transform;
			Result.LookId = Overrides.TransformLookId;
		}
		else
		{
			Result.Layer = Appearance.NumWorn() > 0 ? EPTAppearanceLayer::Outfits : EPTAppearanceLayer::Base;
		}
		return Result;
	}

	bool Validate(const FPTAppearance& Appearance, const UPTAppearanceCatalog& Catalog, FString& OutReason)
	{
		if (!Catalog.FindBody(Appearance.BodyId))
		{
			OutReason = FString::Printf(TEXT("body %d does not exist"), Appearance.BodyId);
			return false;
		}
		if (!Catalog.IsValidSkinTone(Appearance.SkinTone))
		{
			OutReason = FString::Printf(TEXT("skin tone %d is outside the palette"), Appearance.SkinTone);
			return false;
		}
		for (int32 Region = 0; Region < FPTAppearance::NumRegions; ++Region)
		{
			if (!Catalog.IsValidDye(Appearance.Dye[Region]))
			{
				OutReason = FString::Printf(TEXT("dye %d of region %d is outside the palette"), Appearance.Dye[Region], Region);
				return false;
			}
		}

		int32 UsedSlots = 0;
		for (int32 Index = 0; Index < FPTAppearance::MaxWorn; ++Index)
		{
			const uint16 Id = Appearance.Worn[Index];
			if (Id == 0)
			{
				continue;
			}
			const UPTOutfitDefinition* Outfit = Catalog.FindOutfit(Id);
			if (!Outfit)
			{
				OutReason = FString::Printf(TEXT("outfit %d does not exist"), Id);
				return false;
			}
			for (int32 Other = 0; Other < Index; ++Other)
			{
				if (Appearance.Worn[Other] == Id)
				{
					OutReason = FString::Printf(TEXT("outfit %d is worn twice"), Id);
					return false;
				}
			}
			if (!Outfit->SupportsBody(Appearance.BodyId))
			{
				OutReason = FString::Printf(TEXT("outfit %d has no mesh for body %d"), Id, Appearance.BodyId);
				return false;
			}
			if (Outfit->Slots == 0 || (UsedSlots & Outfit->Slots) != 0)
			{
				OutReason = FString::Printf(TEXT("outfit %d has no slot or shares a slot with another worn outfit"), Id);
				return false;
			}
			UsedSlots |= Outfit->Slots;
		}
		return true;
	}

	bool OwnsOutfit(const APTPlayerState* /*Player*/, const UPTOutfitDefinition& Outfit)
	{
		// F16: entitlements (M5). A wardrobe/shop request will check the player's owned outfits here.
		return Outfit.bStarter;
	}

	EPTAppearanceResult CheckRequest(const FPTAppearance& Requested, const UPTAppearanceCatalog& Catalog,
		EPTAppearanceChangeSource Source, const APTPlayerState* Player, FString& OutReason)
	{
		if (!Validate(Requested, Catalog, OutReason))
		{
			return EPTAppearanceResult::Invalid;
		}
		if (Source == EPTAppearanceChangeSource::Player)
		{
			for (const uint16 Id : Requested.Worn)
			{
				const UPTOutfitDefinition* Outfit = Catalog.FindOutfit(Id);
				if (Outfit && !OwnsOutfit(Player, *Outfit))
				{
					OutReason = FString::Printf(TEXT("outfit %d is not owned"), Id);
					return EPTAppearanceResult::NotOwned;
				}
			}
		}
		return EPTAppearanceResult::Applied;
	}

	bool Wear(FPTAppearance& Appearance, const UPTOutfitDefinition& Outfit, const UPTAppearanceCatalog& Catalog)
	{
		if (Outfit.OutfitId == 0)
		{
			return false;
		}
		for (uint16& Id : Appearance.Worn)
		{
			const UPTOutfitDefinition* Current = Catalog.FindOutfit(Id);
			if (Id == Outfit.OutfitId || (Current && (Current->Slots & Outfit.Slots) != 0))
			{
				Id = 0;
			}
		}
		for (uint16& Id : Appearance.Worn)
		{
			if (Id == 0)
			{
				Id = Outfit.OutfitId;
				return true;
			}
		}
		return false;
	}

	bool Unwear(FPTAppearance& Appearance, uint16 OutfitId)
	{
		bool bRemoved = false;
		for (uint16& Id : Appearance.Worn)
		{
			if (OutfitId != 0 && Id == OutfitId)
			{
				Id = 0;
				bRemoved = true;
			}
		}
		return bRemoved;
	}

	FPTAppearance WithBody(const FPTAppearance& Appearance, uint8 NewBodyId, const UPTAppearanceCatalog& Catalog, const UPTBodyPartCatalog* Parts)
	{
		FPTAppearance Result = Appearance;
		Result.BodyId = NewBodyId;
		if (NewBodyId != Appearance.BodyId)
		{
			const FPTAppearance Starter = Catalog.MakeStarterAppearance(NewBodyId);
			for (int32 Type = 0; Type < static_cast<int32>(EPTBodyPart::Count); ++Type)
			{
				const FPTBodyPartEntry* Part = Parts ? Parts->FindPart(static_cast<EPTBodyPart>(Type), Result.Parts[Type]) : nullptr;
				if (!Part || (Part->BodyId != 0 && Part->BodyId != NewBodyId))
				{
					Result.Parts[Type] = Starter.BodyId == NewBodyId ? Starter.Parts[Type] : 0;
				}
			}
		}
		for (uint16& Id : Result.Worn)
		{
			const UPTOutfitDefinition* Outfit = Catalog.FindOutfit(Id);
			if (!Outfit || !Outfit->SupportsBody(NewBodyId))
			{
				Id = 0;
			}
		}
		if (Result.NumWorn() == 0)
		{
			const FPTAppearance Starter = Catalog.MakeStarterAppearance(NewBodyId);
			FMemory::Memcpy(Result.Worn, Starter.Worn, sizeof(Result.Worn));
		}
		return Result;
	}

	void WriteColors(UPrimitiveComponent& Component, const FPTAppearanceColors& Colors)
	{
		for (int32 Region = 0; Region < FPTAppearance::NumRegions; ++Region)
		{
			const FLinearColor& Color = Colors.Dye[Region];
			Component.SetCustomPrimitiveDataVector4(DyeIndex(static_cast<EPTAppearanceRegion>(Region)), FVector4(Color.R, Color.G, Color.B, Color.A));
		}
		Component.SetCustomPrimitiveDataVector4(SkinIndex, FVector4(Colors.Skin.R, Colors.Skin.G, Colors.Skin.B, Colors.Skin.A));
	}
}
