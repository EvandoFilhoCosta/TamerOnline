// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "ActiveGameplayEffectHandle.h"
#include "Appearance/PTAppearanceTypes.h"
#include "GameFramework/PlayerState.h"
#include "Staff/PTStaff.h"
#include "PTPlayerState.generated.h"

class UAbilitySystemComponent;
class UPTCreatureTeamComponent;
class UPTDexComponent;
class UPTInventoryComponent;
class UPTWalletComponent;
class UPTQuestComponent;
class UPTSeasonPassComponent;
class UPTDefenseSet;
class UPTMovementSet;
class UPTVitalSet;

DECLARE_MULTICAST_DELEGATE_TwoParams(FPTOnTrainerLevelChanged, int32 /*OldLevel*/, int32 /*NewLevel*/);

/**
 * The player's record, which outlives the body (the pawn can die and respawn).
 *
 * Holds the trainer's ability system (ADR-004): the ASC and its attribute sets live here, in Mixed replication mode,
 * so attributes and active effects survive a respawn. The trainer character is only the avatar.
 * Also holds the trainer level (public), the staff role (owner only, set by the server) and the appearance record
 * (server only; the trainer's appearance component replicates it to players nearby, F13).
 */
UCLASS()
class PTGAMEPLAY_API APTPlayerState : public APlayerState, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	APTPlayerState();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	int32 GetTrainerLevel() const { return TrainerLevel; }

	/** Server only. Clamped to the progression settings; re-applies the trainer level layer. */
	void SetTrainerLevel(int32 NewLevel);

	/** Experience inside the current level (owner and server). */
	int64 GetTrainerXp() const { return TrainerXp; }
	/** Experience the current level asks for (0 at the last level). Every machine: the curve is data. */
	int64 GetXpToNextLevel() const;
	/** Server: adds experience; the level goes up as many times as it pays for (PTProgression::AddXp). Returns the levels gained. */
	int32 AddTrainerXp(int64 Amount, const TCHAR* Reason);
	/** Server, at join: the stored experience of the stored level. */
	void SetTrainerXp(int64 Xp);
	/** Owner and server: the experience changed. */
	FSimpleMulticastDelegate OnTrainerXpChanged;

	// --- The quick items this character chose (PTQuickItems; owner only, saved) ---
	/** The choice of quick slot Slot (1 to 3): an item id, or 0 for "not chosen". */
	int32 GetQuickItem(int32 Slot) const;
	/** Server only (Net.Action.SetQuickItem, the save): the caller has checked the slot and the item. */
	void SetQuickItem(int32 Slot, int32 ItemId);

	// --- Dungeon energy (ADR-033 section 4; PTEnergy has the rule). Server. ---
	/** What the character has now. */
	int32 GetEnergy() const;
	/** Takes Cost; false when there is not enough (nothing changes). */
	bool SpendEnergy(int32 Cost);
	/** What a save keeps: the amount left and the minute it was counted (0, 0 = never spent: full). */
	void GetStoredEnergy(int32& OutStored, int32& OutAtMinute) const { OutStored = EnergyStored; OutAtMinute = EnergyAtMinute; }

	/** Server: the chat channels this character added (PTSocial::OptionalChannelBit bits; saved as "ChatChannels"). */
	uint8 GetChatChannels() const { return ChatChannels; }
	void SetChatChannels(uint8 Mask) { ChatChannels = Mask; }

	/**
	 * Server: the character's guild (night item 14): its id (the backend's guild_members_for_server, or PTSetGuild in
	 * memory), tag and rank. Empty = none. Never saved by the game: the backend is its record.
	 */
	const FString& GetGuildId() const { return GuildId; }
	const FString& GetGuildTag() const { return GuildTag; }
	void SetGuild(const FString& InGuildId, const FString& InTag, int32 InRank) { GuildId = InGuildId; GuildTag = InTag; GuildRank = InRank; }
private:
	uint8 ChatChannels = 0;
	FString GuildId;
	FString GuildTag;
	int32 GuildRank = 0;
public:
	void SetStoredEnergy(int32 Stored, int32 AtMinute) { EnergyStored = Stored; EnergyAtMinute = AtMinute; }

private:
	int32 EnergyStored = 0;
	int32 EnergyAtMinute = 0;

public:
	FSimpleMulticastDelegate OnQuickItemsChanged;

	EPTStaffRole GetStaffRole() const { return StaffRole; }

	// --- The stored character (M5; server only, never replicated) ---
	/** Valid when this player is a character of the backend (it came in with a ticket). */
	const FGuid& GetCharacterId() const { return CharacterId; }
	int32 GetSaveVersion() const { return SaveVersion; }
	void SetCharacter(const FGuid& InCharacterId, int32 InVersion) { CharacterId = InCharacterId; SaveVersion = InVersion; }
	void SetSaveVersion(int32 InVersion) { SaveVersion = InVersion; }
	/** Things that happen once per character (the starter was chosen...). Saved with the character. */
	bool HasCharacterFlag(FName Flag) const { return CharacterFlags.Contains(Flag); }
	void SetCharacterFlag(FName Flag) { CharacterFlags.Add(Flag); }
	void ClearCharacterFlag(FName Flag) { CharacterFlags.Remove(Flag); }
	const TSet<FName>& GetCharacterFlags() const { return CharacterFlags; }
	/** Things done once per character in the world (an opened chest...): "chest.<Map>.<Actor>". Only ever added; saved. */
	bool HasRecord(FName Record) const { return Records.Contains(Record); }
	void AddRecord(FName Record) { Records.Add(Record); }
	/** Staff tools only: a record is a fact that happened. */
	void RemoveRecord(FName Record) { Records.Remove(Record); }
	const TSet<FName>& GetRecords() const { return Records; }
	/** Server: the Market's notes (counters "Market.*", PTMarketNotes): escrows not yet confirmed, returns granted. Saved. */
	TMap<FName, int32>& GetMarketNotes() { return MarketNotes; }
	const TMap<FName, int32>& GetMarketNotes() const { return MarketNotes; }
	/** Where the character was when it was last saved, on this map: the body appears there (once). */
	const TOptional<FVector>& GetSavedSpot() const { return SavedSpot; }
	void SetSavedSpot(const FVector& Spot) { SavedSpot = Spot; }

	/** Server only. The role comes from the backend (M5); until then from the dev setting (APTGameMode::PostLogin). */
	void SetStaffRole(EPTStaffRole NewRole);

	/** Every machine: the level changed (UI). */
	FPTOnTrainerLevelChanged OnTrainerLevelChanged;

	/**
	 * Server: the trainer has a creature in the field, so attackers can neither target nor hit it (combate.md §8):
	 * a released partner that hasn't fainted (M2 S5).
	 */
	bool HasActiveCreature() const;

	/** Server: the partner in the field, or null (M2 S5). */
	class APTCreatureCharacter* GetActivePartner() const;
	void SetActivePartner(class APTCreatureCharacter* Partner);
	/** Everyone: the species of the creature this trainer has out, 0 = none (the party panel; changes only at release and recall). */
	int32 GetOutSpecies() const { return OutSpecies; }

	/** Server: the party bar's swap rule (equipe.md §2): when the last swap happened, and whether the partner fainted since. */
	double GetLastSwapTime() const { return LastSwapTime; }
	bool HasPartnerFaintedSinceSwap() const { return bPartnerFaintedSinceSwap; }
	void NoteSwap(double Now) { LastSwapTime = Now; bPartnerFaintedSinceSwap = false; }
	void NotePartnerFainted() { bPartnerFaintedSinceSwap = true; }

	/** The record of the partner out (owner only; the party bar). Invalid when none is out. */
	const FGuid& GetActiveInstanceId() const { return ActiveInstanceId; }

	/** The creature team (equipe.md): records, owner only. */
	UPTCreatureTeamComponent* GetCreatureTeam() const { return CreatureTeam; }

	/** The creature depot (the "DP", M4): the records that are not in the team, owner only. */
	UPTCreatureTeamComponent* GetCreatureDepot() const { return CreatureDepot; }

	/** The creature index (the "dex", M4): the species seen and caught, owner only. */
	UPTDexComponent* GetDex() const { return Dex; }

	/** The character's items in all its containers (F3, M3; owner only). */
	UPTInventoryComponent* GetInventory() const { return Inventory; }

	/** The character's money: an int64 balance, never an item (F2, M3; owner only). */
	UPTWalletComponent* GetWallet() const { return Wallet; }

	/** The character's quests and achievements (M8, missoes.md; owner only). */
	UPTQuestComponent* GetQuests() const { return Quests; }

	UPTSeasonPassComponent* GetSeasonPass() const { return SeasonPass; }

	// --- Appearance (F13, ADR-007) ---

	/** Server: the chosen look (persisted from M5). Clients read the trainer's appearance component instead. */
	const FPTAppearance& GetAppearance() const { return Appearance; }

	/**
	 * Server only. The one entry point for appearance changes: validates against the catalog, checks ownership for
	 * Player requests (F16 stub), stores the record and pushes it to the trainer. OutReason explains a refusal.
	 */
	EPTAppearanceResult TryApplyAppearance(const FPTAppearance& Requested, EPTAppearanceChangeSource Source, FString& OutReason);

	/** Owner and server: the player has picked a body on the pick screen (once per session until login, M5). */
	bool HasChosenBody() const { return bBodyChosen; }
	/**
	 * Server: this character already has its body (a stored character comes with the look made at creation): the dev
	 * pick screen must not be offered, or one click would replace that look.
	 */
	void MarkBodyChosen();

	/** Server only. The pick screen: the starter look of that body, as a Player request. Marks the body as chosen. */
	EPTAppearanceResult SelectBody(uint8 BodyId, FString& OutReason);

	/** Owner and server: HasChosenBody changed (the pick screen closes). */
	FSimpleMulticastDelegate OnBodyChosenChanged;

protected:
	virtual void PostInitializeComponents() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Abilities")
	TObjectPtr<UAbilitySystemComponent> AbilitySystem;

	UPROPERTY()
	TObjectPtr<UPTVitalSet> VitalSet;

	/** Trainers have only the defensive side of combat and no MP (combate.md §7, ADR-011). */
	UPROPERTY()
	TObjectPtr<UPTDefenseSet> DefenseSet;

	UPROPERTY()
	TObjectPtr<UPTMovementSet> MovementSet;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Creatures")
	TObjectPtr<UPTCreatureTeamComponent> CreatureTeam;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Creatures")
	TObjectPtr<UPTCreatureTeamComponent> CreatureDepot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Creatures")
	TObjectPtr<UPTDexComponent> Dex;

	/** Server: every species in the team and the creature depot is registered as caught (owning one = caught). */
	void RegisterOwnedSpecies();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Items")
	TObjectPtr<UPTInventoryComponent> Inventory;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Items")
	TObjectPtr<UPTWalletComponent> Wallet;

	UPROPERTY(VisibleAnywhere, Category = "Quests")
	TObjectPtr<UPTQuestComponent> Quests;

	UPROPERTY(VisibleAnywhere, Category = "Season Pass")
	TObjectPtr<UPTSeasonPassComponent> SeasonPass;

private:
	FGuid CharacterId;
	int32 SaveVersion = 0;
	TSet<FName> CharacterFlags;
	TSet<FName> Records;
	TMap<FName, int32> MarketNotes;
	TOptional<FVector> SavedSpot;

	/** Server: the released partner (M2 S5). Not replicated: everyone sees the body itself. */
	TWeakObjectPtr<class APTCreatureCharacter> ActivePartner;

	UPROPERTY(Replicated)
	int32 OutSpecies = 0;

	UPROPERTY(ReplicatedUsing = OnRep_ActiveInstanceId)
	FGuid ActiveInstanceId;

	UFUNCTION()
	void OnRep_ActiveInstanceId();
	double LastSwapTime = -1.0e9;
	bool bPartnerFaintedSinceSwap = false;

	/** Server: base attributes from the data asset, then the trainer level layer. */
	void InitTrainerAttributes();
	void ApplyTrainerLevelLayer();

	UFUNCTION()
	void OnRep_TrainerLevel(int32 OldLevel);

	/** Server: a new record starts with the catalog's default body and its starter outfits. */
	void InitDefaultAppearance();

	/** Server: copies the record to the possessed trainer's appearance component. */
	void PushAppearanceToBody() const;

	UFUNCTION()
	void OnRep_BodyChosen();

	/** Server only, never replicated from here: the trainer's component replicates it by relevancy (docs/gdd/rede.md). */
	UPROPERTY(Transient)
	FPTAppearance Appearance;

	UPROPERTY(ReplicatedUsing = OnRep_BodyChosen)
	bool bBodyChosen = false;

	/** Public: other players see the level. */
	UPROPERTY(ReplicatedUsing = OnRep_TrainerLevel)
	int32 TrainerLevel = 1;

	UFUNCTION()
	void OnRep_TrainerXp();

	/** Private to its owner, like the wallet. */
	UPROPERTY(ReplicatedUsing = OnRep_TrainerXp)
	int64 TrainerXp = 0;

	UFUNCTION()
	void OnRep_QuickItems();

	/** By slot - 1; shorter than PTQuickItems::NumSlots until something is chosen. */
	UPROPERTY(ReplicatedUsing = OnRep_QuickItems)
	TArray<int32> QuickItems;

	/** Private to the owner (a future staff menu). The server only ever reads its own copy. */
	UPROPERTY(Replicated)
	EPTStaffRole StaffRole = EPTStaffRole::None;

	FActiveGameplayEffectHandle TrainerLevelLayer;
};
