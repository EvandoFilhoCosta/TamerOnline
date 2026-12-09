// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTCreatureArt.h"
#include "Creatures/PTGrowth.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/Texture2D.h"
#include "Misc/PackageName.h"

const FSoftObjectPath UPTLocalCreatureSprites::AssetPath(TEXT("/Game/_LocalPlaceholder/DA_PT_LocalCreatureSprites.DA_PT_LocalCreatureSprites"));

namespace
{
	// The local asset is asked for once per process: it is there or it is not.
	TWeakObjectPtr<const UPTLocalCreatureSprites> LocalSprites;
	TSharedPtr<FStreamableHandle> LocalHandle;
	bool bLocalAsked = false;
	// Textures being loaded, so a screen that asks every refresh starts one load only. The handles keep them in memory.
	TMap<FSoftObjectPath, TSharedPtr<FStreamableHandle>> TextureLoads;
}

TSoftObjectPtr<UTexture2D> PTCreatureArt::Pick(const FPTSpeciesSprites* Local, const FPTSpeciesSprites* Own, EPTCreatureArt Kind)
{
	for (const FPTSpeciesSprites* Source : { Local, Own })
	{
		if (Source)
		{
			const TSoftObjectPtr<UTexture2D>& Picture = Kind == EPTCreatureArt::Icon ? Source->Icon : Source->Portrait;
			if (!Picture.IsNull())
			{
				return Picture;
			}
		}
	}
	return TSoftObjectPtr<UTexture2D>();
}

const UPTLocalCreatureSprites* PTCreatureArt::GetLocal()
{
	return LocalSprites.Get();
}

namespace
{
	/** Asks for the local asset once. False while it is still loading. */
	bool LocalReady()
	{
		if (!bLocalAsked)
		{
			bLocalAsked = true;
			if (FPackageName::DoesPackageExist(UPTLocalCreatureSprites::AssetPath.GetLongPackageName()))
			{
				LocalHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(UPTLocalCreatureSprites::AssetPath, []()
				{
					LocalSprites = Cast<UPTLocalCreatureSprites>(UPTLocalCreatureSprites::AssetPath.ResolveObject());
				});
			}
		}
		return !LocalHandle.IsValid() || LocalHandle->HasLoadCompleted();
	}

	UTexture2D* LoadedOrAsk(const TSoftObjectPtr<UTexture2D>& Picture)
	{
		if (Picture.IsNull())
		{
			return nullptr;
		}
		if (UTexture2D* Loaded = Picture.Get())
		{
			return Loaded;
		}
		const FSoftObjectPath Path = Picture.ToSoftObjectPath();
		if (!TextureLoads.Contains(Path))
		{
			TextureLoads.Add(Path, UAssetManager::GetStreamableManager().RequestAsyncLoad(Path));
		}
		return nullptr;
	}
}

UTexture2D* PTCreatureArt::GetItemIcon(int32 ItemId)
{
	// A growth cube has its own committed icon (its tier on its element's colour, ADR-034), on every machine, before
	// any local picture.
	const FSoftObjectPath Cube = PTGrowth::CubeIconPath(ItemId, *GetDefault<UPTGrowthSettings>());
	if (Cube.IsValid())
	{
		return LoadedOrAsk(TSoftObjectPtr<UTexture2D>(Cube));
	}
	const UPTLocalCreatureSprites* Local = LocalReady() ? LocalSprites.Get() : nullptr;
	const TSoftObjectPtr<UTexture2D>* Picture = Local ? Local->Items.Find(ItemId) : nullptr;
	return Picture ? LoadedOrAsk(*Picture) : nullptr;
}

UTexture2D* PTCreatureArt::Get(int32 SpeciesId, const UPTSpeciesData* Species, EPTCreatureArt Kind)
{
	if (!LocalReady())
	{
		return nullptr; // the answer may be a local sprite: wait for the asset rather than show the other one first
	}
	const UPTLocalCreatureSprites* Local = LocalSprites.Get();
	const TSoftObjectPtr<UTexture2D> Picture = Pick(Local ? Local->Species.Find(SpeciesId) : nullptr, Species ? &Species->Sprites : nullptr, Kind);
	return LoadedOrAsk(Picture);
}
