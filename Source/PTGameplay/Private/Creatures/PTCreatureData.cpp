// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTCreatureArchetype.h"
#include "Creatures/PTMoveData.h"
#include "Creatures/PTSpeciesData.h"
#include "Animation/PTAnimationChecks.h"
#include "Attributes/PTDefenseSet.h"
#include "Attributes/PTManaSet.h"
#include "Attributes/PTMovementSet.h"
#include "Attributes/PTOffenseSet.h"
#include "Attributes/PTVitalSet.h"
#include "PTGameplay.h"
#include "PTGameplayTags.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimSequenceBase.h"
#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#define LOCTEXT_NAMESPACE "PTCreatureData"

const FPrimaryAssetType UPTSpeciesData::PrimaryAssetType(TEXT("PTSpecies"));
const FPrimaryAssetType UPTMoveData::PrimaryAssetType(TEXT("PTMove"));
const FPrimaryAssetType UPTCreatureArchetype::PrimaryAssetType(TEXT("PTArchetype"));

namespace PTCreatureDataPrivate
{
	/** Ids are stored as uint16 in records (F5). */
	constexpr int32 MaxId = MAX_uint16;

	FText NameFromTable(const TCHAR* Prefix, const FName& Key)
	{
		return FText::FromStringTable(PTGameplayStringTables::Creatures, FString::Printf(TEXT("%s.%s"), Prefix, *Key.ToString()));
	}
}

// --- Species -----------------------------------------------------------------------------------------------------

void FPTSpeciesBaseStats::ApplyTo(UAbilitySystemComponent& ASC) const
{
	// Maximums first: Health and Mana are clamped to them.
	ASC.SetNumericAttributeBase(UPTVitalSet::GetMaxHealthAttribute(), MaxHealth);
	ASC.SetNumericAttributeBase(UPTManaSet::GetMaxManaAttribute(), MaxMana);
	ASC.SetNumericAttributeBase(UPTManaSet::GetManaRegenAttribute(), ManaRegen);

	ASC.SetNumericAttributeBase(UPTOffenseSet::GetAttackAttribute(), Attack);
	ASC.SetNumericAttributeBase(UPTDefenseSet::GetDefenseAttribute(), Defense);
	ASC.SetNumericAttributeBase(UPTOffenseSet::GetSpAttackAttribute(), SpAttack);
	ASC.SetNumericAttributeBase(UPTDefenseSet::GetSpDefenseAttribute(), SpDefense);
	ASC.SetNumericAttributeBase(UPTOffenseSet::GetSpeedAttribute(), Speed);
	ASC.SetNumericAttributeBase(UPTDefenseSet::GetEvasionAttribute(), Evasion);
	ASC.SetNumericAttributeBase(UPTOffenseSet::GetAccuracyAttribute(), Accuracy);

	ASC.SetNumericAttributeBase(UPTMovementSet::GetMoveSpeedAttribute(), MoveSpeed);

	// Start full, at whatever the maximums are after the other layers.
	ASC.SetNumericAttributeBase(UPTVitalSet::GetHealthAttribute(), ASC.GetNumericAttribute(UPTVitalSet::GetMaxHealthAttribute()));
	ASC.SetNumericAttributeBase(UPTManaSet::GetManaAttribute(), ASC.GetNumericAttribute(UPTManaSet::GetMaxManaAttribute()));
}

FPrimaryAssetId UPTSpeciesData::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(PrimaryAssetType, GetFName());
}

FText UPTSpeciesData::GetDisplayName() const
{
	return PTCreatureDataPrivate::NameFromTable(TEXT("Species"), Key);
}

FText UPTSpeciesData::GetKindText() const
{
	return PTCreatureDataPrivate::NameFromTable(TEXT("Species"), FName(*(Key.ToString() + TEXT(".Kind"))));
}

FText UPTSpeciesData::GetDescription() const
{
	return PTCreatureDataPrivate::NameFromTable(TEXT("Species"), FName(*(Key.ToString() + TEXT(".Desc"))));
}

TArray<uint16> UPTSpeciesData::GetStartingMoves() const
{
	TArray<uint16> Starting;
	for (const FPTSpeciesMove& Move : Moves)
	{
		if (Move.bStarting && Move.MoveId != 0 && Starting.Num() < PTCreature::NumMoveSlots)
		{
			Starting.Add(Move.MoveId);
		}
	}
	return Starting;
}

TArray<uint16> UPTSpeciesData::GetBossMoves(int32 ExtraMoves) const
{
	TArray<uint16> Result = GetStartingMoves();
	for (const FPTSpeciesMove& Move : Moves)
	{
		if (ExtraMoves <= 0 || Result.Num() >= PTCreature::NumMoveSlots)
		{
			break;
		}
		if (!Move.bStarting && Move.MoveId != 0 && !Result.Contains(Move.MoveId))
		{
			Result.Add(Move.MoveId);
			--ExtraMoves;
		}
	}
	return Result;
}

TArray<uint16> UPTSpeciesData::GetMovesAtLevel(int32 TrainerLevel) const
{
	TArray<uint16> Result = GetStartingMoves();
	for (const FPTSpeciesMove& Move : Moves)
	{
		if (Result.Num() >= PTCreature::NumMoveSlots)
		{
			break;
		}
		if (!Move.bStarting && Move.MoveId != 0 && Move.MinTrainerLevel <= TrainerLevel && !Result.Contains(Move.MoveId))
		{
			Result.Add(Move.MoveId);
		}
	}
	return Result;
}

#if WITH_EDITOR
EDataValidationResult UPTSpeciesData::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);
	auto Fail = [&Context, &Result](const FText& Message)
	{
		Context.AddError(Message);
		Result = EDataValidationResult::Invalid;
	};

	if (SpeciesId <= 0 || SpeciesId > PTCreatureDataPrivate::MaxId)
	{
		Fail(FText::Format(LOCTEXT("SpeciesId", "SpeciesId {0} must be in 1..65535"), SpeciesId));
	}
	if (Key.IsNone())
	{
		Fail(LOCTEXT("SpeciesKey", "Key is empty: the display name has no string table key"));
	}
	const TArray<FGameplayTag> TypeTags = Types.GetGameplayTagArray();
	if (TypeTags.Num() < 1 || TypeTags.Num() > 2)
	{
		Fail(FText::Format(LOCTEXT("SpeciesTypeCount", "A species has 1 or 2 types, not {0}"), TypeTags.Num()));
	}
	for (const FGameplayTag& Type : TypeTags)
	{
		if (!PTTags::GetAllTypeTags().Contains(Type))
		{
			Fail(FText::Format(LOCTEXT("SpeciesType", "{0} is not a Type.* tag"), FText::FromString(Type.ToString())));
		}
	}
	if (Archetype.IsNull())
	{
		Fail(LOCTEXT("SpeciesArchetype", "Archetype is not set"));
	}
	if (BaseStats.MaxHealth <= 0.f || BaseStats.MoveSpeed <= 0.f)
	{
		Fail(LOCTEXT("SpeciesStats", "BaseStats needs MaxHealth and MoveSpeed above 0"));
	}
	for (const FPTSpeciesMove& Move : Moves)
	{
		if (Move.MoveId == 0)
		{
			Fail(LOCTEXT("SpeciesMoveZero", "A move entry has MoveId 0"));
		}
	}
	for (const FPTEvolution& Evolution : Evolutions)
	{
		if (Evolution.ToSpeciesId == 0 || Evolution.ToSpeciesId == SpeciesId)
		{
			Fail(LOCTEXT("SpeciesEvolution", "An evolution points to species 0 or to itself"));
		}
	}
	return Result;
}
#endif

// --- Move --------------------------------------------------------------------------------------------------------

FPrimaryAssetId UPTMoveData::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(PrimaryAssetType, GetFName());
}

FText UPTMoveData::GetDisplayName() const
{
	return PTCreatureDataPrivate::NameFromTable(TEXT("Move"), Key);
}

#if WITH_EDITOR
EDataValidationResult UPTMoveData::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);
	auto Fail = [&Context, &Result](const FText& Message)
	{
		Context.AddError(Message);
		Result = EDataValidationResult::Invalid;
	};

	if (MoveId <= 0 || MoveId > PTCreatureDataPrivate::MaxId)
	{
		Fail(FText::Format(LOCTEXT("MoveId", "MoveId {0} must be in 1..65535"), MoveId));
	}
	if (Key.IsNone())
	{
		Fail(LOCTEXT("MoveKey", "Key is empty: the display name has no string table key"));
	}
	if (!PTTags::GetAllTypeTags().Contains(Type))
	{
		Fail(FText::Format(LOCTEXT("MoveType", "{0} is not a Type.* tag"), FText::FromString(Type.ToString())));
	}
	if (Category != EPTMoveCategory::Status && Power <= 0.f)
	{
		Fail(LOCTEXT("MovePower", "A damaging move needs Power above 0"));
	}
	if (AnimSlot != EPTCreatureAnimSlot::PhysicalMove && AnimSlot != EPTCreatureAnimSlot::SpecialMove)
	{
		Fail(LOCTEXT("MoveAnimSlot", "AnimSlot must be PhysicalMove or SpecialMove"));
	}
	if (AnimFamily.IsNone())
	{
		Fail(LOCTEXT("MoveAnimFamily", "AnimFamily is empty"));
	}
	return Result;
}
#endif

// --- Archetype ---------------------------------------------------------------------------------------------------

TSoftObjectPtr<UAnimSequenceBase> UPTCreatureArchetype::GetAnimation(EPTCreatureAnimSlot Slot) const
{
	const FPTCreatureAnimEntry* Entry = Slots.FindByPredicate([Slot](const FPTCreatureAnimEntry& Candidate) { return Candidate.Slot == Slot; });
	return Entry ? Entry->Animation : TSoftObjectPtr<UAnimSequenceBase>();
}

FPrimaryAssetId UPTCreatureArchetype::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(PrimaryAssetType, GetFName());
}

#if WITH_EDITOR
EDataValidationResult UPTCreatureArchetype::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);
	TSet<EPTCreatureAnimSlot> Seen;
	for (const FPTCreatureAnimEntry& Entry : Slots)
	{
		bool bDuplicate = false;
		Seen.Add(Entry.Slot, &bDuplicate);
		if (bDuplicate)
		{
			Context.AddError(FText::Format(LOCTEXT("ArchetypeDuplicate", "Slot {0} appears twice"), UEnum::GetDisplayValueAsText(Entry.Slot)));
			Result = EDataValidationResult::Invalid;
		}
		// Loaded only to check: the editor validator, never the game.
		if (PTAnimation::WarnIfRootMotion(Entry.Animation.LoadSynchronous(), this, TEXT("archetype")))
		{
			Context.AddError(FText::Format(LOCTEXT("ArchetypeRootMotion", "Slot {0} has root motion; clips play in place"), UEnum::GetDisplayValueAsText(Entry.Slot)));
			Result = EDataValidationResult::Invalid;
		}
	}
	for (const TSoftObjectPtr<UAnimSequenceBase>& IdleBreak : IdleBreaks)
	{
		if (PTAnimation::WarnIfRootMotion(IdleBreak.LoadSynchronous(), this, TEXT("idle break")))
		{
			Context.AddError(LOCTEXT("ArchetypeIdleBreakRootMotion", "An idle break has root motion; clips play in place"));
			Result = EDataValidationResult::Invalid;
		}
	}
	for (const TPair<FName, TSoftObjectPtr<UAnimSequenceBase>>& Family : MoveFamilies)
	{
		if (Family.Key.IsNone())
		{
			Context.AddError(LOCTEXT("ArchetypeEmptyMoveFamily", "A move family key is empty"));
			Result = EDataValidationResult::Invalid;
		}
		if (PTAnimation::WarnIfRootMotion(Family.Value.LoadSynchronous(), this, TEXT("move family")))
		{
			Context.AddError(FText::Format(LOCTEXT("ArchetypeMoveFamilyRootMotion", "Move family {0} has root motion; clips play in place"), FText::FromName(Family.Key)));
			Result = EDataValidationResult::Invalid;
		}
	}
	return Result;
}
#endif

#undef LOCTEXT_NAMESPACE
