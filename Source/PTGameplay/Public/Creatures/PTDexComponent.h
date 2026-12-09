// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DeveloperSettings.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "Subsystems/WorldSubsystem.h"
#include "PTDexComponent.generated.h"

class UPTDexComponent;
struct FPTDamagedEvent;

/** One species of a character's creature index: seen, and maybe caught. */
USTRUCT()
struct FPTDexEntry : public FFastArraySerializerItem
{
	GENERATED_BODY()

	/** UPTSpeciesData::SpeciesId. An entry exists from the first time the species was seen. */
	UPROPERTY()
	uint16 SpeciesId = 0;

	/** The character has owned one (capture, evolution, a gift). Never goes back to false. */
	UPROPERTY()
	bool bCaught = false;

	/** The character has owned a shiny one. */
	UPROPERTY()
	bool bCaughtShiny = false;

	/** The character registered it in the index (once: it paid UPTDexSettings::RegisterXp). */
	UPROPERTY()
	bool bRegistered = false;
};

/** The index entries (CLAUDE.md: replicated arrays are FFastArraySerializer). */
USTRUCT()
struct FPTDexArray : public FFastArraySerializer
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FPTDexEntry> Items;

	/** Not replicated: the component that owns the array (client change notifications). */
	UPROPERTY(NotReplicated)
	TObjectPtr<UPTDexComponent> Owner;

	void PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize);
	void PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize);

	bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParams)
	{
		return FFastArraySerializer::FastArrayDeltaSerialize<FPTDexEntry, FPTDexArray>(Items, DeltaParams, *this);
	}
};

template<>
struct TStructOpsTypeTraits<FPTDexArray> : public TStructOpsTypeTraitsBase2<FPTDexArray>
{
	enum { WithNetDeltaSerializer = true };
};

/** A place a species lives in, for the index's "Where to find". */
USTRUCT()
struct PTGAMEPLAY_API FPTDexStage
{
	GENERATED_BODY()

	UPROPERTY(config, EditAnywhere, Category = "Dex")
	int32 SpeciesId = 0;

	UPROPERTY(config, EditAnywhere, Category = "Dex")
	int32 Stage = 1;
};

USTRUCT()
struct PTGAMEPLAY_API FPTDexPlace
{
	GENERATED_BODY()

	UPROPERTY(config, EditAnywhere, Category = "Dex")
	int32 SpeciesId = 0;

	/** The PTWorld String Table entry of the place's name. */
	UPROPERTY(config, EditAnywhere, Category = "Dex")
	FString PlaceKey;
};

/**
 * Where each species lives, for the index (bestiary.md). The list is generated from the spawn data by
 * Tools/unreal/spawn_tables.py into DefaultGame.ini [/Script/PTGameplay.PTDexSettings]: never written by hand.
 */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "PT Dex"))
class PTGAMEPLAY_API UPTDexSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(config, EditAnywhere, Category = "Dex")
	TArray<FPTDexPlace> Places;

	/**
	 * Registering a seen species pays trainer experience once, by its evolution stage (ADR-033): the first number for
	 * a base form, the second for a second form, the third for a third. A stage beyond the list pays the last.
	 */
	UPROPERTY(config, EditAnywhere, Category = "Dex")
	TArray<int64> RegisterXpByStage;

	/** The species that are not a base form, with their stage (2 or 3). Generated from species.csv. */
	UPROPERTY(config, EditAnywhere, Category = "Dex")
	TArray<FPTDexStage> Stages;

	/** 1 for a base form (or a species not listed), 2 and 3 for its evolutions. */
	int32 GetStage(int32 SpeciesId) const;
	/** What registering SpeciesId pays. */
	int64 GetRegisterXp(int32 SpeciesId) const;
	/** The pure rule of the two above. */
	static int64 PickRegisterXp(const TArray<int64>& ByStage, int32 Stage);

	/** The places of a species, in the list's order, at most Max. */
	TArray<FString> FindPlaces(int32 SpeciesId, int32 Max = 3) const;
};

/**
 * A character's creature index (the "dex"; M4, Vol. 2 ch. 11.3): which species it has **seen** (the first time it
 * fights one) and which it has **caught** (it owned one: a capture, an evolution, a gift). On the PlayerState,
 * replicated to the owner only (private data, like the bag and the team); the server is the only writer. An entry is
 * never removed and caught never goes back. Persistence comes in M5; the XP for a first registration with the trainer
 * XP system.
 */
UCLASS(ClassGroup = (TamerOnline), meta = (BlueprintSpawnableComponent))
class PTGAMEPLAY_API UPTDexComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPTDexComponent();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Server: the species was met in a fight. True if that is new. */
	bool MarkSeen(int32 SpeciesId);
	/** Server: the character owns one (seen too). True if anything is new (first of the species, or first shiny). */
	bool MarkCaught(int32 SpeciesId, bool bShiny = false);

	/** Server, at join only: the stored index of the character (added to what is there). */
	void RestoreEntries(const TArray<FPTDexEntry>& Stored);
	bool IsSeen(int32 SpeciesId) const { return Find(SpeciesId) != nullptr; }
	bool IsCaught(int32 SpeciesId) const;
	bool IsCaughtShiny(int32 SpeciesId) const;
	/** The character registered the species (it took the index's experience for it). Never goes back to false. */
	bool IsRegistered(int32 SpeciesId) const;
	/** Server: marks a seen species as registered. True only the first time (the caller then pays the experience). */
	bool MarkRegistered(int32 SpeciesId);
	int32 NumSeen() const { return Dex.Items.Num(); }
	int32 NumCaught() const;
	/** Owner and server: the entries, by species id. */
	TArray<FPTDexEntry> GetEntries() const;

	/** Owner and server: an entry was added or changed. */
	FSimpleMulticastDelegate OnDexChanged;
	/** Called by the array on clients. */
	void NotifyDexChanged() { OnDexChanged.Broadcast(); }

private:
	const FPTDexEntry* Find(int32 SpeciesId) const;

	UPROPERTY(Replicated)
	FPTDexArray Dex;
};

/**
 * Fills the "seen" half of every player's index (server only): it listens to the Damaged event (nothing calls it,
 * CLAUDE.md). When a player's side and a wild creature hit each other, in either direction and even on a miss, that
 * player has seen the species. The "caught" half follows the team and the creature depot (APTPlayerState).
 */
UCLASS()
class PTGAMEPLAY_API UPTDexSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

private:
	void HandleDamaged(const FPTDamagedEvent& Event);

	FDelegateHandle DamagedHandle;
};
