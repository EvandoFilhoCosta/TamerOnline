// Copyright TamerOnline. All Rights Reserved.

#include "PTCreatureDataImporter.h"
#include "Abilities/PTCombatEffects.h"
#include "Creatures/PTCreatureArchetype.h"
#include "Creatures/PTCreatureCsv.h"
#include "Creatures/PTMoveData.h"
#include "Creatures/PTSpeciesData.h"
#include "PTGameplayTags.h"
#include "AssetToolsModule.h"
#include "Factories/DataAssetFactory.h"
#include "FileHelpers.h"
#include "IAssetTools.h"
#include "Modules/ModuleManager.h"

const TCHAR* UPTCreatureDataImporter::SpeciesFolder = TEXT("/Game/TamerOnline/Data/Creatures/Species");
const TCHAR* UPTCreatureDataImporter::MovesFolder = TEXT("/Game/TamerOnline/Data/Creatures/Moves");
const TCHAR* UPTCreatureDataImporter::ArchetypesFolder = TEXT("/Game/TamerOnline/Data/Creatures/Archetypes");

namespace PTCreatureImportPrivate
{
	struct FContext
	{
		TArray<FString> Lines;
		TArray<UPackage*> Packages;

		void Error(const FString& Message) { Lines.Add(TEXT("ERROR: ") + Message); }
		void Info(const FString& Message) { Lines.Add(Message); }
	};

	/** The asset at Folder/Name, created as a T if missing. Null (and an error) if the path holds another class. */
	template <typename T>
	T* FindOrCreate(const FString& Folder, const FString& Name, FContext& Context)
	{
		const FString ObjectPath = FString::Printf(TEXT("%s/%s.%s"), *Folder, *Name, *Name);
		T* Asset = LoadObject<T>(nullptr, *ObjectPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Asset)
		{
			UDataAssetFactory* Factory = NewObject<UDataAssetFactory>();
			Factory->DataAssetClass = T::StaticClass();
			IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools")).Get();
			Asset = Cast<T>(AssetTools.CreateAsset(Name, Folder, T::StaticClass(), Factory));
			if (!Asset)
			{
				Context.Error(FString::Printf(TEXT("can't create %s (another asset at that path?)"), *ObjectPath));
				return nullptr;
			}
			Context.Info(FString::Printf(TEXT("created %s"), *ObjectPath));
		}
		Asset->Modify();
		Context.Packages.AddUnique(Asset->GetPackage());
		return Asset;
	}

	template <typename EnumType>
	bool ParseEnum(const FString& Value, EnumType& OutValue, const TCHAR* What, FContext& Context)
	{
		const int64 Raw = StaticEnum<EnumType>()->GetValueByNameString(Value);
		if (Raw == INDEX_NONE)
		{
			Context.Error(FString::Printf(TEXT("'%s' is not a valid %s"), *Value, What));
			return false;
		}
		OutValue = static_cast<EnumType>(Raw);
		return true;
	}

	bool ParseType(const FString& Value, FGameplayTag& OutTag, FContext& Context)
	{
		OutTag = FGameplayTag::RequestGameplayTag(FName(*(TEXT("Type.") + Value)), /*ErrorIfNotFound*/ false);
		if (!PTTags::GetAllTypeTags().Contains(OutTag))
		{
			Context.Error(FString::Printf(TEXT("'%s' is not a type (Type.* leaf name)"), *Value));
			return false;
		}
		return true;
	}

	bool IsValidKey(const FString& Key)
	{
		if (Key.IsEmpty())
		{
			return false;
		}
		for (const TCHAR Char : Key)
		{
			if (!FChar::IsAlnum(Char) && Char != TEXT('_'))
			{
				return false;
			}
		}
		return true;
	}
}

FString UPTCreatureDataImporter::ImportCreatureData(const FString& DataDirectory)
{
	using namespace PTCreatureImportPrivate;
	using PTCreatureCsv::GetFloat;
	using PTCreatureCsv::GetInt;
	using PTCreatureCsv::GetString;
	FContext Context;

	TArray<PTCreatureCsv::FRow> SpeciesRows;
	TArray<PTCreatureCsv::FRow> SpeciesMoveRows;
	TArray<PTCreatureCsv::FRow> MoveRows;
	FString ParseError;
	if (!PTCreatureCsv::ParseFile(DataDirectory / TEXT("species.csv"), PTCreatureCsv::SpeciesColumns(), SpeciesRows, ParseError)
		|| !PTCreatureCsv::ParseFile(DataDirectory / TEXT("species_moves.csv"), PTCreatureCsv::SpeciesMoveColumns(), SpeciesMoveRows, ParseError)
		|| !PTCreatureCsv::ParseFile(DataDirectory / TEXT("moves.csv"), PTCreatureCsv::MoveColumns(), MoveRows, ParseError))
	{
		return TEXT("ERROR: ") + ParseError;
	}

	// --- Moves ---
	TSet<int32> MoveIds;
	for (const PTCreatureCsv::FRow& Row : MoveRows)
	{
		const int32 MoveId = GetInt(Row, TEXT("move_id"));
		const FString Key = GetString(Row, TEXT("key"));
		bool bDuplicate = false;
		MoveIds.Add(MoveId, &bDuplicate);
		if (MoveId <= 0 || MoveId > MAX_uint16 || bDuplicate || !IsValidKey(Key))
		{
			Context.Error(FString::Printf(TEXT("moves.csv: bad or duplicate move_id %d / key '%s'"), MoveId, *Key));
			continue;
		}
		if (GetInt(Row, TEXT("retired")) != 0)
		{
			Context.Info(FString::Printf(TEXT("move %d (%s) is retired: skipped, its id stays reserved"), MoveId, *Key));
			continue;
		}
		UPTMoveData* Move = FindOrCreate<UPTMoveData>(MovesFolder, TEXT("DA_PT_Move_") + Key, Context);
		if (!Move)
		{
			continue;
		}
		Move->MoveId = MoveId;
		Move->Key = FName(*Key);
		ParseType(GetString(Row, TEXT("type")), Move->Type, Context);
		ParseEnum(GetString(Row, TEXT("category")), Move->Category, TEXT("move category"), Context);
		ParseEnum(GetString(Row, TEXT("shape")), Move->Shape, TEXT("move shape"), Context);
		ParseEnum(GetString(Row, TEXT("anim_slot")), Move->AnimSlot, TEXT("animation slot"), Context);
		Move->AnimFamily = FName(*GetString(Row, TEXT("anim_family")));
		Move->VfxLook = FName(*GetString(Row, TEXT("vfx_look")));
		Move->Power = GetFloat(Row, TEXT("power"));
		Move->ManaCost = GetFloat(Row, TEXT("mana_cost"));
		Move->Cooldown = GetFloat(Row, TEXT("cooldown"));
		Move->Range = GetFloat(Row, TEXT("range"));
		// M4 shapes: the size of a Cone (degrees), a Line (width) or an Area (radius), the mark's time, what a miss
		// gives back and what a Self move heals.
		Move->ShapeSize = FMath::Max(GetFloat(Row, TEXT("shape_size")), 0.f);
		Move->TelegraphSeconds = FMath::Max(GetFloat(Row, TEXT("telegraph")), 0.f);
		Move->ChargeSeconds = FMath::Max(GetFloat(Row, TEXT("charge_seconds")), 0.f);
		Move->ChargePowerBonus = FMath::Max(GetFloat(Row, TEXT("charge_bonus")), 0.f);
		Move->MissCooldownRefund = FMath::Clamp(GetFloat(Row, TEXT("miss_refund")), 0.f, 1.f);
		Move->bCastStanding = GetFloat(Row, TEXT("cast_standing")) > 0.5f;
		Move->SelfHealFraction = FMath::Clamp(GetFloat(Row, TEXT("self_heal")), 0.f, 1.f);
		// What a Self move gives its user: an attribute name (Attack, SpAttack, Defense, SpDefense, Evasion, MoveSpeed) or NONE.
		const FString SelfBuff = GetString(Row, TEXT("self_buff"));
		Move->SelfBuffAttribute = FGameplayAttribute();
		Move->SelfBuffMultiplier = 1.f;
		Move->SelfBuffSeconds = 0.f;
		if (!SelfBuff.IsEmpty() && !SelfBuff.Equals(TEXT("NONE"), ESearchCase::IgnoreCase))
		{
			Move->SelfBuffAttribute = UPTGE_MoveBuff::FindAttribute(FName(*SelfBuff));
			Move->SelfBuffMultiplier = FMath::Max(GetFloat(Row, TEXT("self_buff_multiplier")), 0.f);
			Move->SelfBuffSeconds = FMath::Max(GetFloat(Row, TEXT("self_buff_seconds")), 0.f);
			if (!Move->SelfBuffAttribute.IsValid() || Move->SelfBuffMultiplier <= 0.f || Move->SelfBuffSeconds <= 0.f)
			{
				Context.Error(FString::Printf(TEXT("moves.csv: move %d: self_buff '%s' needs a known attribute, a multiplier and seconds above 0"), MoveId, *SelfBuff));
			}
		}
		const bool bShaped = Move->Shape == EPTMoveShape::Cone || Move->Shape == EPTMoveShape::Line || Move->Shape == EPTMoveShape::Area;
		if (bShaped && Move->ShapeSize <= 0.f)
		{
			Context.Error(FString::Printf(TEXT("moves.csv: move %d: a Cone, Line or Area move needs a shape_size above 0"), MoveId));
		}
		// What a hit that lands does to its target for a while: an attribute name or NONE.
		const FString Debuff = GetString(Row, TEXT("target_debuff"));
		Move->TargetDebuffAttribute = FGameplayAttribute();
		Move->TargetDebuffMultiplier = 1.f;
		Move->TargetDebuffSeconds = 0.f;
		if (!Debuff.IsEmpty() && !Debuff.Equals(TEXT("NONE"), ESearchCase::IgnoreCase))
		{
			Move->TargetDebuffAttribute = UPTGE_MoveBuff::FindAttribute(FName(*Debuff));
			Move->TargetDebuffMultiplier = FMath::Max(GetFloat(Row, TEXT("target_debuff_multiplier")), 0.f);
			Move->TargetDebuffSeconds = FMath::Max(GetFloat(Row, TEXT("target_debuff_seconds")), 0.f);
			if (!Move->TargetDebuffAttribute.IsValid() || Move->TargetDebuffMultiplier <= 0.f || Move->TargetDebuffMultiplier >= 1.f || Move->TargetDebuffSeconds <= 0.f)
			{
				Context.Error(FString::Printf(TEXT("moves.csv: move %d: target_debuff '%s' needs a known attribute, a multiplier between 0 and 1 and seconds above 0"), MoveId, *Debuff));
			}
		}
		// M4: the status a hit may cause: a Status.* tag name without the prefix (Burn, Poison, Paralysis) or NONE.
		const FString Status = GetString(Row, TEXT("status"));
		Move->OnHitStatus = FGameplayTag();
		Move->OnHitStatusChance = 0.f;
		if (!Status.IsEmpty() && !Status.Equals(TEXT("NONE"), ESearchCase::IgnoreCase))
		{
			Move->OnHitStatus = FGameplayTag::RequestGameplayTag(FName(*(TEXT("Status.") + Status)), /*ErrorIfNotFound*/ false);
			Move->OnHitStatusChance = FMath::Clamp(GetFloat(Row, TEXT("status_chance")), 0.f, 1.f);
			if (!Move->OnHitStatus.IsValid())
			{
				Context.Error(FString::Printf(TEXT("moves.csv: move %d: unknown status '%s'"), MoveId, *Status));
			}
		}
		Move->MarkPackageDirty();
		Context.Info(FString::Printf(TEXT("move %d %s"), MoveId, *Key));
	}

	// --- Moves per species ---
	TMap<int32, TArray<FPTSpeciesMove>> MovesBySpecies;
	for (const PTCreatureCsv::FRow& Row : SpeciesMoveRows)
	{
		FPTSpeciesMove Entry;
		Entry.MoveId = static_cast<uint16>(GetInt(Row, TEXT("move_id")));
		Entry.MinTrainerLevel = FMath::Max(1, GetInt(Row, TEXT("min_trainer_level")));
		Entry.bStarting = GetInt(Row, TEXT("starting")) != 0;
		if (!MoveIds.Contains(Entry.MoveId))
		{
			Context.Error(FString::Printf(TEXT("species_moves.csv: move %d is not in moves.csv"), Entry.MoveId));
			continue;
		}
		MovesBySpecies.FindOrAdd(GetInt(Row, TEXT("species_id"))).Add(Entry);
	}

	// --- Species (and their archetypes) ---
	TSet<int32> SpeciesIds;
	for (const PTCreatureCsv::FRow& Row : SpeciesRows)
	{
		SpeciesIds.Add(GetInt(Row, TEXT("species_id")));
	}
	TSet<int32> Seen;
	for (const PTCreatureCsv::FRow& Row : SpeciesRows)
	{
		const int32 SpeciesId = GetInt(Row, TEXT("species_id"));
		const FString Key = GetString(Row, TEXT("key"));
		bool bDuplicate = false;
		Seen.Add(SpeciesId, &bDuplicate);
		if (SpeciesId <= 0 || SpeciesId > MAX_uint16 || bDuplicate || !IsValidKey(Key))
		{
			Context.Error(FString::Printf(TEXT("species.csv: bad or duplicate species_id %d / key '%s'"), SpeciesId, *Key));
			continue;
		}
		const FString ArchetypeKey = GetString(Row, TEXT("archetype"));
		UPTCreatureArchetype* Archetype = IsValidKey(ArchetypeKey)
			? FindOrCreate<UPTCreatureArchetype>(ArchetypesFolder, TEXT("DA_PT_Archetype_") + ArchetypeKey, Context) : nullptr;
		if (!Archetype)
		{
			Context.Error(FString::Printf(TEXT("species %d: bad archetype '%s'"), SpeciesId, *ArchetypeKey));
			continue;
		}

		UPTSpeciesData* Species = FindOrCreate<UPTSpeciesData>(SpeciesFolder, TEXT("DA_PT_Species_") + Key, Context);
		if (!Species)
		{
			continue;
		}
		Species->SpeciesId = SpeciesId;
		Species->Key = FName(*Key);
		Species->Types.Reset();
		for (const TCHAR* Column : { TEXT("type1"), TEXT("type2") })
		{
			const FString TypeName = GetString(Row, Column);
			FGameplayTag Type;
			if (!TypeName.IsEmpty() && ParseType(TypeName, Type, Context))
			{
				Species->Types.AddTag(Type);
			}
		}
		Species->Archetype = Archetype;
		Species->MinTrainerLevel = FMath::Max(1, GetInt(Row, TEXT("min_trainer_level")));

		FPTSpeciesBaseStats& Stats = Species->BaseStats;
		Stats.MaxHealth = GetFloat(Row, TEXT("max_health"));
		Stats.MaxMana = GetFloat(Row, TEXT("max_mana"));
		Stats.ManaRegen = GetFloat(Row, TEXT("mana_regen"));
		Stats.Attack = GetFloat(Row, TEXT("attack"));
		Stats.Defense = GetFloat(Row, TEXT("defense"));
		Stats.SpAttack = GetFloat(Row, TEXT("sp_attack"));
		Stats.SpDefense = GetFloat(Row, TEXT("sp_defense"));
		Stats.Speed = GetFloat(Row, TEXT("speed"));
		Stats.Evasion = GetFloat(Row, TEXT("evasion"));
		Stats.Accuracy = GetFloat(Row, TEXT("accuracy"));
		Stats.MoveSpeed = GetFloat(Row, TEXT("move_speed"));

		Species->CatchRate = FMath::Clamp(GetFloat(Row, TEXT("catch_rate")), 0.f, 1.f);
		Species->HeightMeters = FMath::Max(GetFloat(Row, TEXT("height_m")), 0.f);
		Species->WeightKg = FMath::Max(GetFloat(Row, TEXT("weight_kg")), 0.f);
		// F12: field capabilities, "Cut|Headbutt" (names of Capability.* tags), and the two flags of the book.
		Species->Capabilities.Reset();
		TArray<FString> CapabilityNames;
		GetString(Row, TEXT("capabilities")).ParseIntoArray(CapabilityNames, TEXT("|"), /*bCullEmpty*/ true);
		for (const FString& Name : CapabilityNames)
		{
			const FGameplayTag Capability = FGameplayTag::RequestGameplayTag(FName(*(TEXT("Capability.") + Name.TrimStartAndEnd())), /*ErrorIfNotFound*/ false);
			if (Capability.IsValid())
			{
				Species->Capabilities.AddTag(Capability);
			}
			else
			{
				Context.Error(FString::Printf(TEXT("species.csv: species %d: unknown capability '%s'"), SpeciesId, *Name));
			}
		}
		Species->RideSpeed = FMath::Max(GetFloat(Row, TEXT("ride_speed")), 0.f);
		Species->bCapturable = GetInt(Row, TEXT("capturable")) != 0;
		Species->bBossOnly = GetInt(Row, TEXT("boss_only")) != 0;

		Species->Evolutions.Reset();
		const int32 EvolvesTo = GetInt(Row, TEXT("evolves_to"));
		if (EvolvesTo > 0)
		{
			if (!SpeciesIds.Contains(EvolvesTo))
			{
				Context.Error(FString::Printf(TEXT("species %d evolves to %d, which is not in species.csv"), SpeciesId, EvolvesTo));
			}
			FPTEvolution& Evolution = Species->Evolutions.AddDefaulted_GetRef();
			Evolution.ToSpeciesId = static_cast<uint16>(EvolvesTo);
			Evolution.RequiredItemId = GetInt(Row, TEXT("evolve_item"));
			Evolution.MinTrainerLevel = FMath::Max(1, GetInt(Row, TEXT("evolve_min_trainer_level")));
		}

		const TArray<FPTSpeciesMove>* Moves = MovesBySpecies.Find(SpeciesId);
		Species->Moves = Moves ? *Moves : TArray<FPTSpeciesMove>();
		Species->MarkPackageDirty();
		Context.Info(FString::Printf(TEXT("species %d %s: %d move(s)"), SpeciesId, *Key, Species->Moves.Num()));
	}
	for (const TPair<int32, TArray<FPTSpeciesMove>>& Pair : MovesBySpecies)
	{
		if (!SpeciesIds.Contains(Pair.Key))
		{
			Context.Error(FString::Printf(TEXT("species_moves.csv: species %d is not in species.csv"), Pair.Key));
		}
	}

	if (!Context.Packages.IsEmpty() && !UEditorLoadingAndSavingUtils::SavePackages(Context.Packages, /*bOnlyDirty*/ false))
	{
		Context.Error(TEXT("saving the packages failed"));
	}
	Context.Info(FString::Printf(TEXT("%d package(s) saved"), Context.Packages.Num()));
	return FString::Join(Context.Lines, TEXT("\n"));
}
