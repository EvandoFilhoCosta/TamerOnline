// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Creatures/PTCreatureInstance.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "PTCreatureTeamComponent.generated.h"

class UPTCreatureTeamComponent;

/** One creature of the team. */
USTRUCT()
struct FPTCreatureTeamEntry : public FFastArraySerializerItem
{
	GENERATED_BODY()

	UPROPERTY()
	FPTCreatureInstance Record;
};

/** The team's records (CLAUDE.md: replicated arrays are FFastArraySerializer). */
USTRUCT()
struct FPTCreatureTeamArray : public FFastArraySerializer
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FPTCreatureTeamEntry> Items;

	/** Not replicated: the component that owns the array (client change notifications). */
	UPROPERTY(NotReplicated)
	TObjectPtr<UPTCreatureTeamComponent> Owner;

	void PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize);
	void PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize);
	void PreReplicatedRemove(const TArrayView<int32>& RemovedIndices, int32 FinalSize);

	bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParams)
	{
		return FFastArraySerializer::FastArrayDeltaSerialize<FPTCreatureTeamEntry, FPTCreatureTeamArray>(Items, DeltaParams, *this);
	}
};

template<>
struct TStructOpsTypeTraits<FPTCreatureTeamArray> : public TStructOpsTypeTraitsBase2<FPTCreatureTeamArray>
{
	enum { WithNetDeltaSerializer = true };
};

/** Why the server refused to add a creature. */
UENUM()
enum class EPTTeamAddResult : uint8
{
	Added,
	/** The team already has UPTCreatureSettings::MaxTeamSize creatures (the 7th goes to the DP box, M4). */
	TeamFull,
	/** Empty record, unknown species, or an InstanceId already in the team. */
	InvalidRecord,
};

/**
 * A trainer's team (equipe.md, ADR-012): up to MaxTeamSize creature records, on the PlayerState, replicated to the owner
 * only (COND_OwnerOnly: private data, like the bag). The server is the only writer. The active creature and swaps come
 * in M2 S5 / M4; persistence in M5.
 */
UCLASS(ClassGroup = (TamerOnline), meta = (BlueprintSpawnableComponent))
class PTGAMEPLAY_API UPTCreatureTeamComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPTCreatureTeamComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Server: adds a record. Checks the size, the record, the species (catalog) and duplicate InstanceIds. */
	EPTTeamAddResult AddCreature(const FPTCreatureInstance& Record);

	/** Server: removes the record with this InstanceId; false if it isn't in the team. */
	bool RemoveCreature(const FGuid& InstanceId);

	/** Owner and server: the team, in order. */
	TArray<FPTCreatureInstance> GetRecords() const;
	int32 Num() const { return Team.Items.Num(); }

	/**
	 * The creature depot (the "DP", M4) is the same list with another size: the seventh creature caught goes there.
	 * Constructor only.
	 */
	void SetIsDepot() { bIsDepot = true; }
	bool IsDepot() const { return bIsDepot; }
	/** MaxTeamSize, or CreatureDepotSize for the depot. */
	int32 GetCapacity() const;
	const FPTCreatureInstance* FindRecord(const FGuid& InstanceId) const;

	/** Server: writes a record's current vitals (a partner's recall or faint, M2 S5). False if it isn't in the team. */
	bool UpdateRecordVitals(const FGuid& InstanceId, float CurrentHP, float CurrentMP);
	/** Server: the statuses a record carries in its ball (a recall writes them, a release or a full heal empties them). */
	bool UpdateRecordStatuses(const FGuid& InstanceId, const TArray<FPTStoredStatus>& Statuses);

	/**
	 * Server: puts MoveId in a record's Slot (0-5). If the move is already equipped in another slot the two swap, so a
	 * move is never equipped twice. MoveId 0 empties the slot. False if the record isn't here or the slot is out of range.
	 */
	bool SetEquippedMove(const FGuid& InstanceId, int32 Slot, uint16 MoveId);

	/**
	 * Server: writes Record over the stored record with the same InstanceId (evolution, move upgrades...). False if it
	 * isn't here or Record is not valid. The InstanceId never changes.
	 */
	bool ReplaceRecord(const FPTCreatureInstance& Record);

	/** The first record that can come out (conscious: HP above 0), in team order (the lead first), or null. */
	const FPTCreatureInstance* FindFirstConscious() const;

	/** Owner and server: the team changed (added, removed or a record updated). */
	FSimpleMulticastDelegate OnTeamChanged;

	/** Called by the array on clients. */
	void NotifyTeamChanged() { OnTeamChanged.Broadcast(); }

private:
	UPROPERTY(Replicated)
	FPTCreatureTeamArray Team;

	bool bIsDepot = false;
};
