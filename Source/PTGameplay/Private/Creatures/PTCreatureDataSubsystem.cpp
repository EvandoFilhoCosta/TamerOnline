// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTCreatureDataSubsystem.h"
#include "Creatures/PTLocalCreatureVisuals.h"
#include "Creatures/PTMoveData.h"
#include "Creatures/PTSpeciesData.h"
#include "PTGameplay.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Engine/AssetManager.h"
#include "Engine/GameInstance.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"

namespace PTCreatureDataSubsystemPrivate
{
	/** Fills Map (id → asset) from the registry tag named after the id property. Duplicates are logged; the first wins. */
	void ReadIds(const FPrimaryAssetType& Type, const FName& IdTag, TMap<int32, FPrimaryAssetId>& Map)
	{
		TArray<FAssetData> Assets;
		UAssetManager::Get().GetPrimaryAssetDataList(Type, Assets);
		for (const FAssetData& Asset : Assets)
		{
			int32 Id = 0;
			if (!Asset.GetTagValue(IdTag, Id) || Id <= 0)
			{
				UE_LOG(LogPTGameplay, Warning, TEXT("%s has no valid %s tag; it is not in the creature catalog"), *Asset.GetObjectPathString(), *IdTag.ToString());
				continue;
			}
			const FPrimaryAssetId AssetId = UAssetManager::Get().GetPrimaryAssetIdForData(Asset);
			if (const FPrimaryAssetId* Existing = Map.Find(Id))
			{
				UE_LOG(LogPTGameplay, Error, TEXT("%s %d is used by both %s and %s (ids are unique, ADR-012)"), *IdTag.ToString(), Id, *Existing->ToString(), *AssetId.ToString());
				continue;
			}
			Map.Add(Id, AssetId);
		}
	}
}

UPTCreatureDataSubsystem* UPTCreatureDataSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UPTCreatureDataSubsystem>() : nullptr;
}

void UPTCreatureDataSubsystem::EnsureCatalog()
{
	if (bCatalogBuilt || !UAssetManager::IsInitialized())
	{
		return;
	}
	SpeciesById.Reset();
	MovesById.Reset();
	PTCreatureDataSubsystemPrivate::ReadIds(UPTSpeciesData::PrimaryAssetType, GET_MEMBER_NAME_CHECKED(UPTSpeciesData, SpeciesId), SpeciesById);
	PTCreatureDataSubsystemPrivate::ReadIds(UPTMoveData::PrimaryAssetType, GET_MEMBER_NAME_CHECKED(UPTMoveData, MoveId), MovesById);
	// In the editor the registry may still be scanning: keep what we found, but read again next time until it is done.
	bCatalogBuilt = !IAssetRegistry::GetChecked().IsLoadingAssets();
	if (bCatalogBuilt)
	{
		UE_LOG(LogPTGameplay, Log, TEXT("Creature catalog: %d species, %d moves"), SpeciesById.Num(), MovesById.Num());
	}
}

FPrimaryAssetId UPTCreatureDataSubsystem::FindSpeciesAssetId(int32 SpeciesId)
{
	EnsureCatalog();
	const FPrimaryAssetId* Found = SpeciesById.Find(SpeciesId);
	return Found ? *Found : FPrimaryAssetId();
}

FPrimaryAssetId UPTCreatureDataSubsystem::FindMoveAssetId(int32 MoveId)
{
	EnsureCatalog();
	const FPrimaryAssetId* Found = MovesById.Find(MoveId);
	return Found ? *Found : FPrimaryAssetId();
}

TSharedPtr<FStreamableHandle> UPTCreatureDataSubsystem::RequestSpecies(const TArray<int32>& SpeciesIds, TFunction<void()> OnLoaded)
{
	TArray<FPrimaryAssetId> AssetIds;
	for (const int32 Id : SpeciesIds)
	{
		const FPrimaryAssetId AssetId = FindSpeciesAssetId(Id);
		if (AssetId.IsValid())
		{
			AssetIds.AddUnique(AssetId);
		}
	}
	return RequestAssets(AssetIds, MoveTemp(OnLoaded));
}

TSharedPtr<FStreamableHandle> UPTCreatureDataSubsystem::RequestMoves(const TArray<int32>& MoveIds, TFunction<void()> OnLoaded)
{
	TArray<FPrimaryAssetId> AssetIds;
	for (const int32 Id : MoveIds)
	{
		const FPrimaryAssetId AssetId = FindMoveAssetId(Id);
		if (AssetId.IsValid())
		{
			AssetIds.AddUnique(AssetId);
		}
	}
	return RequestAssets(AssetIds, MoveTemp(OnLoaded));
}

TSharedPtr<FStreamableHandle> UPTCreatureDataSubsystem::RequestAssets(const TArray<FPrimaryAssetId>& AssetIds, TFunction<void()> OnLoaded)
{
	if (AssetIds.IsEmpty() || !UAssetManager::IsInitialized())
	{
		if (OnLoaded)
		{
			OnLoaded();
		}
		return nullptr;
	}
	// The Asset Manager keeps loaded primary assets in memory until they are unloaded; the delegate runs at once when
	// everything is already there.
	return UAssetManager::Get().LoadPrimaryAssets(AssetIds, TArray<FName>(),
		FStreamableDelegate::CreateLambda([Callback = MoveTemp(OnLoaded)]()
		{
			if (Callback)
			{
				Callback();
			}
		}));
}

const UPTSpeciesData* UPTCreatureDataSubsystem::FindLoadedSpecies(int32 SpeciesId)
{
	const FPrimaryAssetId AssetId = FindSpeciesAssetId(SpeciesId);
	return AssetId.IsValid() ? UAssetManager::Get().GetPrimaryAssetObject<UPTSpeciesData>(AssetId) : nullptr;
}

const UPTMoveData* UPTCreatureDataSubsystem::FindLoadedMove(int32 MoveId)
{
	const FPrimaryAssetId AssetId = FindMoveAssetId(MoveId);
	return AssetId.IsValid() ? UAssetManager::Get().GetPrimaryAssetObject<UPTMoveData>(AssetId) : nullptr;
}

TArray<int32> UPTCreatureDataSubsystem::GetAllSpeciesIds()
{
	EnsureCatalog();
	TArray<int32> Ids;
	SpeciesById.GetKeys(Ids);
	Ids.Sort();
	return Ids;
}

#if !UE_BUILD_SHIPPING
TSharedPtr<FStreamableHandle> UPTCreatureDataSubsystem::LoadLocalVisualsAt(const FSoftObjectPath& Path, TFunction<void(const UPTLocalCreatureVisuals*)> OnLoaded)
{
	// Ask the registry first: a missing asset is the normal case on every other machine, and loading it would log errors.
	if (!UAssetManager::IsInitialized() || !IAssetRegistry::GetChecked().GetAssetByObjectPath(Path).IsValid())
	{
		if (OnLoaded)
		{
			OnLoaded(nullptr);
		}
		return nullptr;
	}
	return UAssetManager::GetStreamableManager().RequestAsyncLoad(Path,
		FStreamableDelegate::CreateLambda([Path, Callback = MoveTemp(OnLoaded)]()
		{
			if (Callback)
			{
				Callback(Cast<UPTLocalCreatureVisuals>(Path.ResolveObject()));
			}
		}));
}

void UPTCreatureDataSubsystem::RequestLocalVisuals(TFunction<void(const UPTLocalCreatureVisuals*)> OnLoaded)
{
	if (const UPTLocalCreatureVisuals* Loaded = GetLocalVisuals())
	{
		if (OnLoaded)
		{
			OnLoaded(Loaded);
		}
		return;
	}
	if (OnLoaded)
	{
		PendingLocalVisuals.Add(MoveTemp(OnLoaded));
	}
	if (LocalVisualsHandle.IsValid() && LocalVisualsHandle->IsLoadingInProgress())
	{
		return;  // the load in flight runs the new callback too
	}
	LocalVisualsHandle = LoadLocalVisualsAt(UPTLocalCreatureVisuals::AssetPath, [WeakThis = TWeakObjectPtr<UPTCreatureDataSubsystem>(this)](const UPTLocalCreatureVisuals* Visuals)
	{
		UPTCreatureDataSubsystem* Self = WeakThis.Get();
		if (!Self)
		{
			return;
		}
		if (Visuals)
		{
			UE_LOG(LogPTGameplay, Log, TEXT("Local placeholder visuals loaded: %d species, %d archetypes"), Visuals->Species.Num(), Visuals->Archetypes.Num());
		}
		TArray<TFunction<void(const UPTLocalCreatureVisuals*)>> Callbacks = MoveTemp(Self->PendingLocalVisuals);
		for (const TFunction<void(const UPTLocalCreatureVisuals*)>& Callback : Callbacks)
		{
			Callback(Visuals);
		}
	});
}

const UPTLocalCreatureVisuals* UPTCreatureDataSubsystem::GetLocalVisuals() const
{
	return LocalVisualsHandle.IsValid() && LocalVisualsHandle->HasLoadCompleted()
		? Cast<UPTLocalCreatureVisuals>(LocalVisualsHandle->GetLoadedAsset())
		: nullptr;
}
#endif
