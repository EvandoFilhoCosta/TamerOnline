// Copyright TamerOnline. All Rights Reserved.

#include "Items/PTItemCatalog.h"
#include "PTGameplay.h"
#include "Engine/AssetManager.h"
#include "Engine/GameInstance.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
#include "Misc/DataValidation.h"

#define LOCTEXT_NAMESPACE "PTItemCatalog"

FText FPTItemDefinition::GetDisplayName() const
{
	return FText::FromStringTable(PTGameplayStringTables::Items, FString::Printf(TEXT("Item.%s"), *Key.ToString()));
}

FText FPTItemDefinition::GetDescription() const
{
	const FStringTableConstPtr Table = FStringTableRegistry::Get().FindStringTable(PTGameplayStringTables::Items);
	FString Source;
	for (const FString& Entry : { FString::Printf(TEXT("Item.%s.Desc"), *Key.ToString()), FString(Key.ToString().EndsWith(TEXT("Cube")) ? TEXT("Item.Cube.Desc") : TEXT("")) })
	{
		if (!Entry.IsEmpty() && Table.IsValid() && Table->GetSourceString(Entry, Source))
		{
			return FText::FromStringTable(PTGameplayStringTables::Items, Entry);
		}
	}
	return FText::GetEmpty();
}

const FPTItemDefinition* UPTItemCatalog::Find(int32 ItemId) const
{
	return Items.FindByPredicate([ItemId](const FPTItemDefinition& Item) { return Item.ItemId == ItemId; });
}

#if WITH_EDITOR
EDataValidationResult UPTItemCatalog::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);
	TSet<int32> Ids;
	TSet<FName> Keys;
	for (const FPTItemDefinition& Item : Items)
	{
		bool bIdSeen = false;
		bool bKeySeen = false;
		Ids.Add(Item.ItemId, &bIdSeen);
		Keys.Add(Item.Key, &bKeySeen);
		const bool bBackpack = Item.Category == EPTItemCategory::Backpack;
		if (Item.ItemId <= 0 || bIdSeen || Item.Key.IsNone() || bKeySeen || Item.MaxStack < 1 || Item.Value < 0
			|| (bBackpack && (Item.BackpackSlots <= 0 || Item.MaxStack != 1)) || (!bBackpack && Item.BackpackSlots != 0))
		{
			Context.AddError(FText::Format(LOCTEXT("BadItem", "Item {0} ({1}): the id must be above 0 and unique, the key unique, MaxStack at least 1; a backpack has slots and never stacks, anything else has no slots."),
				FText::AsNumber(Item.ItemId), FText::FromName(Item.Key)));
			Result = EDataValidationResult::Invalid;
		}
	}
	return Result;
}
#endif

UPTItemSubsystem* UPTItemSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UPTItemSubsystem>() : nullptr;
}

void UPTItemSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	const TSoftObjectPtr<UPTItemCatalog> Path = GetDefault<UPTItemSettings>()->Catalog;
	if (Path.IsNull())
	{
		UE_LOG(LogPTGameplay, Warning, TEXT("No item catalog set (PTItemSettings.Catalog): run Tools/unreal/m3_item_data.py"));
		return;
	}
	// Asynchronous (rule 6); definitions are tiny, so it is there a moment after the game starts.
	Handle = UAssetManager::GetStreamableManager().RequestAsyncLoad(Path.ToSoftObjectPath(), FStreamableDelegate::CreateWeakLambda(this, [this, Path]()
	{
		Catalog = Path.Get();
		UE_LOG(LogPTGameplay, Log, TEXT("Item catalog loaded: %d items"), Catalog ? Catalog->Items.Num() : 0);
	}));
	const TSoftObjectPtr<UPTDropCatalog> DropPath = GetDefault<UPTItemSettings>()->DropCatalog;
	if (!DropPath.IsNull())
	{
		DropsHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(DropPath.ToSoftObjectPath(), FStreamableDelegate::CreateWeakLambda(this, [this, DropPath]()
		{
			Drops = DropPath.Get();
			UE_LOG(LogPTGameplay, Log, TEXT("Drop sheet loaded: %d entries"), Drops ? Drops->Entries.Num() : 0);
		}));
	}
}

TArray<FPTDropEntry> UPTDropCatalog::FindDrops(int32 SpeciesId) const
{
	return Entries.FilterByPredicate([SpeciesId](const FPTDropEntry& Entry) { return Entry.SpeciesId == SpeciesId; });
}

TArray<FPTDropEntry> UPTItemSubsystem::FindDrops(int32 SpeciesId) const
{
	if (const TArray<FPTDropEntry>* Override = DropOverrides.Find(SpeciesId))
	{
		return *Override; // a fixture's sheet (SetDropOverride)
	}
	return Drops ? Drops->FindDrops(SpeciesId) : TArray<FPTDropEntry>();
}

void UPTItemSubsystem::Deinitialize()
{
	DropsHandle.Reset();
	Drops = nullptr;
	Handle.Reset();
	Catalog = nullptr;
	Super::Deinitialize();
}

const FPTItemDefinition* UPTItemSubsystem::FindItem(int32 ItemId) const
{
	return Catalog ? Catalog->Find(ItemId) : nullptr;
}

#undef LOCTEXT_NAMESPACE
