// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Characters/PTCharacterBase.h"
#include "PTSelectable.h"
#include "ActiveGameplayEffectHandle.h"
#include "Creatures/PTCreatureInstance.h"
#include "Interaction/PTInteractionHandler.h"
#include "PTCreatureCharacter.generated.h"

class UAbilitySystemComponent;
class UPTCreatureVisualComponent;
class UPTEmoteComponent;
class UPTStateVfxComponent;
class UPTTargetableComponent;
class UPTSpeciesData;
struct FStreamableHandle;
class UPTDefenseSet;
class UPTManaSet;
class UPTMovementSet;
class UPTOffenseSet;
class UPTVitalSet;

/**
 * A creature in the world (wild or partner). AI-driven; species data and behavior arrive in later stages.
 * Selectable: a pointer press on it selects it instead of walking there.
 *
 * Owns its ability system (ADR-004): Minimal replication for wild creatures (tags, cues and attributes only; there are
 * many of them), Mixed for a partner, so its trainer receives its active effects. Creatures have no level: their power
 * will scale with their trainer's level (M4).
 */
UCLASS()
class PTGAMEPLAY_API APTCreatureCharacter : public APTCharacterBase, public IPTSelectable, public IPTInteractionHandler
{
	GENERATED_BODY()

public:
	APTCreatureCharacter(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	/** The creature's own ASC (valid before BeginPlay, unlike the avatar link in the base class). */
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override { return CreatureAbilitySystem; }

	bool IsPartner() const { return bIsPartner; }
	/** The name over a creature (pure): the nickname its owner gave it, else its species' name. */
	static FText PickDisplayName(const FString& InNickname, const FText& SpeciesName);
	/** The nickname of the record this body manifests (replicated to everyone), or empty. */
	const FString& GetNickname() const { return Nickname; }

	/** Wild, or a partner on its trainer's side (the owner's PlayerState, set by the party system in M4). */
	virtual FPTHostilityInfo GetHostilityInfo() const override;

	/**
	 * Server: this creature is the manifestation of a record (F5): its species, then its Potential and Enhancement layers
	 * and its HP/MP. Call before BeginPlay (deferred spawn) or any time after; the species loads asynchronously.
	 */
	void InitFromRecord(const FPTCreatureInstance& InRecord);

	int32 GetSpeciesId() const { return SpeciesId; }

	/** The loaded species once its attributes are built (server), else null. */
	const UPTSpeciesData* GetSpecies() const { return Species; }

	/** Server: the species is loaded and the attributes are built from it. */
	bool IsSpeciesApplied() const { return Species != nullptr; }

	UPTCreatureVisualComponent* GetVisual() const { return Visual; }
	/** Server-decided emotes, replicated to everyone; the player commands the active creature's (M2 S8, emotes.md). */
	UPTEmoteComponent* GetEmote() const { return Emote; }

	/** Server, before FinishSpawning: a wild creature of this species and variant (spawn zones, PTSpawnCreature). */
	void SetWildSpecies(int32 InSpeciesId, EPTCreatureVariant InVariant = EPTCreatureVariant::Normal, bool bInShiny = false);

	/**
	 * Server, before FinishSpawning: a creature of an NPC trainer's team (PTTrainerBattle), sent out against Challenger
	 * only, as strong as a partner of a trainer of Level.
	 */
	void SetTrainerTeamCreature(int32 InSpeciesId, APlayerState* Challenger, int32 Level, bool bInPossessed = false);
	/** Server, before FinishSpawning: the challenger's party in a dungeon run for several players (they fight it too). */
	void SetDuelAllies(const TArray<APlayerState*>& Allies);

	/**
	 * A possessed body (a dungeon's boss, docs/gdd/masmorras.md): as strong as a Shadow captain, drawn dark with a purple
	 * rim and an aura, named "Possessed". Replicated once.
	 */
	bool IsPossessed() const { return bPossessed; }
	/** Drawn as a Shadow: possessed, or a Shadow captain. */
	bool LooksShadow() const { return bPossessed || Variant == EPTCreatureVariant::CaptainShadow; }

	/**
	 * Shiny (Vol. 2 ch. 9): rolled when a wild creature spawns, kept on the record when it is caught. Replicated once:
	 * every client applies its authored shiny materials (or the Custom Primitive Data fallback tint) and marks the name.
	 */
	bool IsShiny() const { return bShiny; }

	/** Replicated: Normal or Leader (ADR-019). */
	EPTCreatureVariant GetVariant() const { return Variant; }

	/** How this creature reacts: a Leader is Aggressive, every other wild creature Passive (ADR-019). */
	EPTTemperament GetTemperament() const;

	/**
	 * Server: turns toward Target for UPTCreatureSettings::FaceSeconds (a trainer selected it). Cosmetic only (ADR-013):
	 * no combat state, no aggro; through the AI focus and the movement component (rule 2).
	 */
	void FaceToward(AActor* Target);

	/**
	 * Server: the body keeps facing Target for as long as it is its combat target (hotfix 2026-10-05): wild creatures
	 * and partners alike, while they chase and attack. Null, or a target that faints or disappears, gives the turning
	 * back to the movement direction. Through the AI focus and the movement component's rotation (rule 2); clients see
	 * it through the body's normal replicated rotation.
	 */
	void SetCombatFacing(AActor* Target);
	AActor* GetCombatFacing() const { return CombatFacing.Get(); }

	/**
	 * Server, before FinishSpawning: this body is Trainer's partner (M2 S5): owned by the trainer's controller (Mixed
	 * replication, ADR-004), followed by APTPartnerAIController. Call InitFromRecord too.
	 */
	void SetPartnerOf(AController* Trainer);

	/** A partner's trainer body (its owner's pawn), or null. */
	APawn* GetPartnerTrainer() const;

	/** Server: the record this body manifests, if any (a partner). */
	const FPTCreatureInstance* GetRecord() const { return Record.GetPtrOrNull(); }

	/** How many ground marks (GameplayCue.Move.Telegraph) this copy of the creature has drawn (the battery reads it). */
	int32 GetTelegraphFxCount() const { return TelegraphFxCount; }

	/** Server: the follow's rescue teleports (the battery reads it). */
	void NoteRescueTeleport() { ++RescueTeleports; }
	int32 GetRescueTeleports() const { return RescueTeleports; }

	/** Server: the partner's trainer-level layer (F6) for Level; replaces the previous one. */
	void ApplyPartnerLevelLayer(int32 Level);

	/**
	 * Server: activates the move granted for Slot (0-5) on Target (M2 S6). False if there is none or it can't start.
	 * Target may be null for a move that needs none (a Self move, an Area around the creature).
	 */
	bool UseMoveOn(int32 Slot, AActor* Target, float Charge = 0.f);

	/**
	 * A move's numbers for this creature: the data, changed by the record's upgrades of that move (M4,
	 * PTMoveUpgrades). A wild creature has no record: the data as it is.
	 */
	struct FPTMoveStats GetMoveStats(const class UPTMoveData& Move) const;

	/** Server: the record this body manifests changed while it is out (move upgrades): the body's copy follows. */
	void RefreshRecord(const FPTCreatureInstance& InRecord);
	/**
	 * Server: its moves in play changed while it is out (Net.Action.EquipMove): the old move abilities leave and the
	 * record's equipped moves are granted again, without a recall (the owner, F12 of 18/10).
	 */
	void RegrantRecordMoves();

	/** Server: the move data granted for Slot, or null. */
	const class UPTMoveData* GetMoveInSlot(int32 Slot) const;

	/**
	 * A partner belongs to its trainer's connection, not to its AI controller (which has none): APawn routes this through
	 * the controller, so without the override the owner-only data (Mana, cooldowns, the Mixed effects) never reaches the
	 * trainer (ADR-015).
	 */
	virtual class UNetConnection* GetNetConnection() const override;

	// --- A fainted wild body (M4, Vol. 2 ch. 10 and 11, docs/gdd/captura.md) ---

	/** A wild creature that has fainted: what is looted and what a ball is thrown at. */
	bool IsBody() const;

	/**
	 * Server (UPTLootSubsystem, at the faint): who owns the defeat (null = nobody), until when only that owner may use
	 * the body (server world seconds) and whether loot waits on it.
	 */
	void SetBodyState(APlayerState* InOwner, float InOpenTime, bool bInHasLoot);
	/** Server: the loot was taken. */
	void SetBodyLootTaken();
	APlayerState* GetBodyOwner() const { return BodyOwner; }
	bool HasBodyLoot() const { return bBodyHasLoot; }
	/** Player may loot this body now: its owner, a nearby member of the owner's party, or anyone after priority. */
	bool IsBodyOpenTo(const APlayerState* Player) const;
	/** Capture deliberately keeps the owner's exclusive time; party loot sharing does not grant a throw. */
	bool IsBodyCaptureOpenTo(const APlayerState* Player) const;

	/** Server: a ball is on its way (one capture per body at a time). Clients hide the body while it is in the ball. */
	void SetBeingCaptured(bool bInBeingCaptured);
	bool IsBeingCaptured() const { return bBeingCaptured; }

	/** The body's Loot interaction (a focus candidate only while loot waits on it). */
	UPTInteractableComponent* GetLootPoint() const { return LootPoint; }

	// IPTInteractionHandler: Loot takes everything that waits on the body.
	virtual EPTInteractionOutcome ServerInteract(APlayerController& Player, UPTInteractableComponent& Interactable) override;
	virtual bool IsInteractableFor(const APlayerController& Player, const UPTInteractableComponent& Interactable) const override;

	/** Move clips and local move effects, handled in code (no cue assets). */
	virtual void HandleGameplayCue(AActor* MyTarget, FGameplayTag EventTag, EGameplayCueEvent::Type EventType, const FGameplayCueParameters& Parameters) override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;
	/** The species name (String Table), with the Leader suffix; a nickname joins when records show one (later). */
	virtual FText GetNameplateText() const override;
	/** Server: a new controller (e.g. the partner handoff, M4) refreshes the cached actor info of the creature's ASC. */
	virtual void PossessedBy(AController* NewController) override;
	virtual void NotifyControllerChanged() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Abilities")
	TObjectPtr<UAbilitySystemComponent> CreatureAbilitySystem;

	UPROPERTY()
	TObjectPtr<UPTVitalSet> VitalSet;

	// Every attribute set (ADR-011): creatures fight, so they have MP and offense on top of the trainer's sets.
	UPROPERTY()
	TObjectPtr<UPTManaSet> ManaSet;

	UPROPERTY()
	TObjectPtr<UPTDefenseSet> DefenseSet;

	UPROPERTY()
	TObjectPtr<UPTOffenseSet> OffenseSet;

	UPROPERTY()
	TObjectPtr<UPTMovementSet> MovementSet;

	/**
	 * The species (UPTSpeciesData::SpeciesId; ADR-012). The server loads it asynchronously at BeginPlay and builds the
	 * attributes from it. Set per Blueprint or per placed creature; a record (InitFromRecord) overrides it.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, ReplicatedUsing = OnRep_SpeciesId, Category = "Creature")
	int32 SpeciesId = 0;

	/** Clients: the species is known (or changed): show its visual. */
	UFUNCTION()
	void OnRep_SpeciesId();

	/** The look on the machines that draw it (never the dedicated server). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<UPTCreatureVisualComponent> Visual;

	/** A candidate of the focus Target channel on the players' machines (ADR-008, ADR-013). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Targeting")
	TObjectPtr<UPTTargetableComponent> Targetable;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<UPTInteractableComponent> LootPoint;

	/** A fainted body blocks nobody (Vol. 2 ch. 10). */
	virtual void OnDeathStateChanged(bool bIsDead) override;

	/** The body's state, to everyone (the prompt, and later the owner's glow). The loot itself never replicates. */
	UPROPERTY(Replicated)
	TObjectPtr<APlayerState> BodyOwner;

	UPROPERTY(Replicated)
	float BodyOpenTime = 0.f;

	UPROPERTY(Replicated)
	bool bBodyHasLoot = false;

	UPROPERTY(ReplicatedUsing = OnRep_BeingCaptured)
	bool bBeingCaptured = false;

	/** A partner's nickname, from its record (validated by the server when it was given): everyone reads it over the body. */
	UPROPERTY(ReplicatedUsing = OnRep_Nickname)
	FString Nickname;

	UFUNCTION()
	void OnRep_Nickname();

	UFUNCTION()
	void OnRep_BeingCaptured();
	FTimerHandle CaptureHideTimer;

	/** Clip emotes from the creature emote set (the clips are the archetype's, by id). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Emote")
	TObjectPtr<UPTEmoteComponent> Emote;

	/** The looks worn while a status, a buff or a shield lasts (cosmetic, local). */
	UPROPERTY(VisibleAnywhere, Category = "Fx")
	TObjectPtr<UPTStateVfxComponent> StateVfx;

	void StopFacing();
	FTimerHandle FaceTimer;
	/** Server, on a timer while a combat facing is set: drops it when the target fainted or is gone. */
	void CheckCombatFacing();
	void ApplyFacing(AActor* Target);
	TWeakObjectPtr<AActor> CombatFacing;
	FTimerHandle CombatFacingTimer;

	FActiveGameplayEffectHandle PartnerLevelLayer;
	int32 RescueTeleports = 0;
	int32 TelegraphFxCount = 0;

	/** Server: grants the record's equipped moves as abilities (a partner, M2 S6). */
	void GrantRecordMoves();
	/** Server: a wild creature's moves, its species' starting moves (M2 S7). */
	void GrantSpeciesMoves();
	void GrantMoves(const TArray<uint16>& MoveIds);
	/** Server: the Variant layer (ADR-005) of a Leader. */
	FActiveGameplayEffectHandle VariantLayer;
	TSharedPtr<FStreamableHandle> MovesLoadHandle;
	/** Server: the partner's trainer controller, restored as owner after the AI possesses the body. */
	TWeakObjectPtr<AController> PartnerTrainer;
	FDelegateHandle TrainerLevelHandle;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Server: asks the catalog for the species, then builds the attributes (and the record's layers, if any). */
	void RequestSpecies();
	void ApplySpecies();

	UPROPERTY(Transient)
	TObjectPtr<const UPTSpeciesData> Species;

	/** The record this creature manifests (partners, M2 S5); unset for wild creatures (Regular potential, no enhancement). */
	TOptional<FPTCreatureInstance> Record;

	TArray<FActiveGameplayEffectHandle> RecordLayerHandles;
	TSharedPtr<FStreamableHandle> SpeciesLoadHandle;

	/**
	 * A trainer's partner (SetPartnerOf, M2 S5): Mixed replication instead of Minimal (Mixed needs the creature's owner
	 * to be the trainer's player controller, so the effects reach that trainer). Replicated once, so every client knows
	 * it is no wild creature (hostility, focus: nobody else can target it).
	 */
	UPROPERTY(EditDefaultsOnly, Replicated, Category = "Abilities")
	bool bIsPartner = false;

	/** Set before spawning finishes and never changed: replicated once. */
	UPROPERTY(Replicated)
	EPTCreatureVariant Variant = EPTCreatureVariant::Normal;

	/** Set before spawning finishes (a wild roll) or from the record (a partner), never changed: replicated once. */
	UPROPERTY(Replicated)
	bool bShiny = false;

	/** Set before spawning finishes, never changed: replicated once. */
	UPROPERTY(Replicated)
	bool bPossessed = false;

	/** A trainer's creature: the one character it fights (replicated once, so every client's targeting agrees). */
	UPROPERTY(Replicated)
	TObjectPtr<APlayerState> DuelSide;

	/** A dungeon creature of a party's run: the other members, who fight it too (replicated once). */
	UPROPERTY(Replicated)
	TArray<TObjectPtr<APlayerState>> DuelAllies;

	/** A trainer's creature: its trainer's level (server). */
	int32 DuelLevel = 1;

	/** Server: the trainer level layer (F6) at Level, replacing the one before. */
	void ApplyLevelLayer(int32 Level);
};
