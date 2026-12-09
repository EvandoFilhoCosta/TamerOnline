// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTCreatureDataChecks.h"
#include "Creatures/PTMoveData.h"
#include "Creatures/PTSpeciesData.h"
#include "PTGameplay.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"

#define LOCTEXT_NAMESPACE "PTCreatureDataChecks"

namespace PTCreatureDataChecksPrivate
{
	void ReadIds(const UClass* Class, const FName& Tag, TMultiMap<int32, FSoftObjectPath>& Out)
	{
		const IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
		TArray<FAssetData> Assets;
		Registry.GetAssetsByClass(Class->GetClassPathName(), Assets);
		for (const FAssetData& Asset : Assets)
		{
			int32 Id = 0;
			if (Asset.GetTagValue(Tag, Id))
			{
				Out.Add(Id, Asset.GetSoftObjectPath());
			}
		}
	}

	/** Another asset than Self holds Id. */
	bool IsTakenByOther(const TMultiMap<int32, FSoftObjectPath>& Map, int32 Id, const FSoftObjectPath& Self)
	{
		TArray<FSoftObjectPath> Holders;
		Map.MultiFind(Id, Holders);
		return Holders.ContainsByPredicate([&Self](const FSoftObjectPath& Path) { return Path != Self; });
	}
}

FPTCreatureIdIndex FPTCreatureIdIndex::FromAssetRegistry()
{
	FPTCreatureIdIndex Index;
	PTCreatureDataChecksPrivate::ReadIds(UPTSpeciesData::StaticClass(), GET_MEMBER_NAME_CHECKED(UPTSpeciesData, SpeciesId), Index.Species);
	PTCreatureDataChecksPrivate::ReadIds(UPTMoveData::StaticClass(), GET_MEMBER_NAME_CHECKED(UPTMoveData, MoveId), Index.Moves);
	return Index;
}

namespace PTCreatureDataChecks
{
	bool HasNameKey(const FString& Key)
	{
		const FStringTableConstPtr Table = FStringTableRegistry::Get().FindStringTable(PTGameplayStringTables::Creatures);
		return Table.IsValid() && Table->FindEntry(Key).IsValid();
	}

	TArray<FText> CheckSpecies(const UPTSpeciesData& Species, const FPTCreatureIdIndex& Index)
	{
		using namespace PTCreatureDataChecksPrivate;
		TArray<FText> Errors;
		const FSoftObjectPath Self(&Species);
		if (IsTakenByOther(Index.Species, Species.SpeciesId, Self))
		{
			Errors.Add(FText::Format(LOCTEXT("SpeciesIdTaken", "SpeciesId {0} is used by another species (ids are unique, ADR-012)"), Species.SpeciesId));
		}
		for (const FPTSpeciesMove& Move : Species.Moves)
		{
			if (!Index.Moves.Contains(Move.MoveId))
			{
				Errors.Add(FText::Format(LOCTEXT("SpeciesMoveMissing", "Move {0} doesn't exist"), Move.MoveId));
			}
		}
		for (const FPTEvolution& Evolution : Species.Evolutions)
		{
			if (!Index.Species.Contains(Evolution.ToSpeciesId))
			{
				Errors.Add(FText::Format(LOCTEXT("SpeciesEvolutionMissing", "Evolution target species {0} doesn't exist"), Evolution.ToSpeciesId));
			}
		}
		const FString NameKey = TEXT("Species.") + Species.Key.ToString();
		if (!HasNameKey(NameKey))
		{
			Errors.Add(FText::Format(LOCTEXT("SpeciesName", "{0} is not in the PTCreatures string table"), FText::FromString(NameKey)));
		}
		return Errors;
	}

	TArray<FText> CheckMove(const UPTMoveData& Move, const FPTCreatureIdIndex& Index)
	{
		TArray<FText> Errors;
		if (PTCreatureDataChecksPrivate::IsTakenByOther(Index.Moves, Move.MoveId, FSoftObjectPath(&Move)))
		{
			Errors.Add(FText::Format(LOCTEXT("MoveIdTaken", "MoveId {0} is used by another move (ids are unique, ADR-012)"), Move.MoveId));
		}
		const FString NameKey = TEXT("Move.") + Move.Key.ToString();
		if (!HasNameKey(NameKey))
		{
			Errors.Add(FText::Format(LOCTEXT("MoveName", "{0} is not in the PTCreatures string table"), FText::FromString(NameKey)));
		}
		return Errors;
	}
}

#undef LOCTEXT_NAMESPACE
