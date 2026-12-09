// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTCreatureTeamComponent.h"
#include "Creatures/PTCreatureDataSubsystem.h"
#include "Creatures/PTCreatureSettings.h"
#include "PTGameplay.h"
#include "Net/UnrealNetwork.h"

void FPTCreatureTeamArray::PostReplicatedAdd(const TArrayView<int32>& /*AddedIndices*/, int32 /*FinalSize*/)
{
	if (Owner)
	{
		Owner->NotifyTeamChanged();
	}
}

void FPTCreatureTeamArray::PostReplicatedChange(const TArrayView<int32>& /*ChangedIndices*/, int32 /*FinalSize*/)
{
	if (Owner)
	{
		Owner->NotifyTeamChanged();
	}
}

void FPTCreatureTeamArray::PreReplicatedRemove(const TArrayView<int32>& /*RemovedIndices*/, int32 /*FinalSize*/)
{
	if (Owner)
	{
		Owner->NotifyTeamChanged();
	}
}

UPTCreatureTeamComponent::UPTCreatureTeamComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
	Team.Owner = this;
}

void UPTCreatureTeamComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	// Private data (CLAUDE.md, ADR-012): only the owning player receives its team.
	DOREPLIFETIME_CONDITION(UPTCreatureTeamComponent, Team, COND_OwnerOnly);
}

int32 UPTCreatureTeamComponent::GetCapacity() const
{
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	return bIsDepot ? Settings->CreatureDepotSize : Settings->MaxTeamSize;
}

EPTTeamAddResult UPTCreatureTeamComponent::AddCreature(const FPTCreatureInstance& Record)
{
	if (!ensureMsgf(GetOwner() && GetOwner()->HasAuthority(), TEXT("AddCreature is server only")))
	{
		return EPTTeamAddResult::InvalidRecord;
	}
	if (Team.Items.Num() >= GetCapacity())
	{
		return EPTTeamAddResult::TeamFull;
	}
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	const bool bKnownSpecies = !Catalog || Catalog->HasSpecies(Record.SpeciesId); // no catalog: a bare test world
	if (!Record.IsValid() || !bKnownSpecies || FindRecord(Record.InstanceId))
	{
		return EPTTeamAddResult::InvalidRecord;
	}
	FPTCreatureTeamEntry& Entry = Team.Items.AddDefaulted_GetRef();
	Entry.Record = Record;
	Team.MarkItemDirty(Entry);
	OnTeamChanged.Broadcast();
	return EPTTeamAddResult::Added;
}

bool UPTCreatureTeamComponent::RemoveCreature(const FGuid& InstanceId)
{
	const int32 Index = Team.Items.IndexOfByPredicate([&InstanceId](const FPTCreatureTeamEntry& Entry) { return Entry.Record.InstanceId == InstanceId; });
	if (Index == INDEX_NONE)
	{
		return false;
	}
	Team.Items.RemoveAt(Index);
	Team.MarkArrayDirty();
	OnTeamChanged.Broadcast();
	return true;
}

TArray<FPTCreatureInstance> UPTCreatureTeamComponent::GetRecords() const
{
	TArray<FPTCreatureInstance> Records;
	Records.Reserve(Team.Items.Num());
	for (const FPTCreatureTeamEntry& Entry : Team.Items)
	{
		Records.Add(Entry.Record);
	}
	return Records;
}

const FPTCreatureInstance* UPTCreatureTeamComponent::FindRecord(const FGuid& InstanceId) const
{
	const FPTCreatureTeamEntry* Entry = Team.Items.FindByPredicate([&InstanceId](const FPTCreatureTeamEntry& Candidate) { return Candidate.Record.InstanceId == InstanceId; });
	return Entry ? &Entry->Record : nullptr;
}

bool UPTCreatureTeamComponent::SetEquippedMove(const FGuid& InstanceId, int32 Slot, uint16 MoveId)
{
	if (!ensureMsgf(GetOwner() && GetOwner()->HasAuthority(), TEXT("SetEquippedMove is server only")))
	{
		return false;
	}
	FPTCreatureTeamEntry* Entry = Team.Items.FindByPredicate([&InstanceId](const FPTCreatureTeamEntry& Item) { return Item.Record.InstanceId == InstanceId; });
	if (!Entry || Slot < 0 || Slot >= PTCreature::NumMoveSlots)
	{
		return false;
	}
	uint16* Moves = Entry->Record.EquippedMoves;
	for (int32 Other = 0; MoveId != 0 && Other < PTCreature::NumMoveSlots; ++Other)
	{
		if (Other != Slot && Moves[Other] == MoveId)
		{
			Moves[Other] = Moves[Slot]; // it was already equipped: the two slots swap
		}
	}
	Moves[Slot] = MoveId;
	Team.MarkItemDirty(*Entry);
	OnTeamChanged.Broadcast();
	return true;
}

bool UPTCreatureTeamComponent::ReplaceRecord(const FPTCreatureInstance& Record)
{
	if (!ensureMsgf(GetOwner() && GetOwner()->HasAuthority(), TEXT("ReplaceRecord is server only")))
	{
		return false;
	}
	FPTCreatureTeamEntry* Entry = Team.Items.FindByPredicate([&Record](const FPTCreatureTeamEntry& Item) { return Item.Record.InstanceId == Record.InstanceId; });
	if (!Entry || !Record.IsValid())
	{
		return false;
	}
	Entry->Record = Record;
	Team.MarkItemDirty(*Entry);
	OnTeamChanged.Broadcast();
	return true;
}

bool UPTCreatureTeamComponent::UpdateRecordVitals(const FGuid& InstanceId, float CurrentHP, float CurrentMP)
{
	if (!ensureMsgf(GetOwner() && GetOwner()->HasAuthority(), TEXT("UpdateRecordVitals is server only")))
	{
		return false;
	}
	FPTCreatureTeamEntry* Entry = Team.Items.FindByPredicate([&InstanceId](const FPTCreatureTeamEntry& Item) { return Item.Record.InstanceId == InstanceId; });
	if (!Entry)
	{
		return false;
	}
	Entry->Record.CurrentHP = FMath::Max(CurrentHP, 0.f);
	Entry->Record.CurrentMP = FMath::Max(CurrentMP, 0.f);
	Team.MarkItemDirty(*Entry);
	OnTeamChanged.Broadcast();
	return true;
}

bool UPTCreatureTeamComponent::UpdateRecordStatuses(const FGuid& InstanceId, const TArray<FPTStoredStatus>& Statuses)
{
	if (!ensureMsgf(GetOwner() && GetOwner()->HasAuthority(), TEXT("UpdateRecordStatuses is server only")))
	{
		return false;
	}
	FPTCreatureTeamEntry* Entry = Team.Items.FindByPredicate([&InstanceId](const FPTCreatureTeamEntry& Item) { return Item.Record.InstanceId == InstanceId; });
	if (!Entry || Entry->Record.Statuses == Statuses)
	{
		return Entry != nullptr;
	}
	Entry->Record.Statuses = Statuses;
	Team.MarkItemDirty(*Entry);
	OnTeamChanged.Broadcast();
	return true;
}

const FPTCreatureInstance* UPTCreatureTeamComponent::FindFirstConscious() const
{
	const FPTCreatureTeamEntry* Entry = Team.Items.FindByPredicate([](const FPTCreatureTeamEntry& Item) { return Item.Record.CurrentHP > 0.f; });
	return Entry ? &Entry->Record : nullptr;
}
