// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/PTInteractionHandler.h"
#include "PTNpcActor.generated.h"

class UPTInteractableComponent;
class UStaticMeshComponent;
struct FStreamableHandle;

/**
 * A test NPC (M2 S4c): says one phrase when used. Like the sign, the server only confirms the request and the text is
 * map data every client has, so only the outcome travels. Not replicated: a static map actor. Real NPCs (dialogue
 * trees, quests, shops) come in Vol. 3; this one exercises the Talk interaction and the highlight (ADR-014).
 * The meshes are set in the Blueprint shell (BP_PT_Npc).
 */
UCLASS()
class PTGAMEPLAY_API APTNpcActor : public AActor, public IPTInteractionHandler
{
	GENERATED_BODY()

public:
	APTNpcActor();

	/** How a label must be turned to be read from a camera that looks along CameraRotation (pure). */
	static FRotator LabelRotation(const FRotator& CameraRotation);

	/** The yaw a figure turns to, in degrees from its own front (pure): toward someone within reach, else its glance. */
	static float WantedYaw(const FVector& Npc, float NpcYaw, const FVector* Visitor, float FaceDistance, float MaxTurn, float Glance);

	/** Phrase, or the PTWorld String Table entry "Npc.Default" when it is empty. */
	FText GetPhrase() const;
	/** Local presentation: the HUD reuses the authored speaker name below a focused NPC. */
	class UTextRenderComponent* GetNameLabel() const { return NameLabel; }
	/** The dungeon this NPC keeps (None for most), and the middle of its room in the world. */
	FName GetDungeonId() const { return DungeonId; }
	/** The conversation this NPC has (dialogues.csv), or none. */
	FName GetDialogueId() const { return DialogueId; }
	bool HealsTeam() const { return bHealsTeam; }
	FName GetShopId() const { return ShopId; }
	FName GetCitizenshipCity() const { return CitizenshipCity; }
	FVector GetDungeonRoom() const { return GetActorTransform().TransformPosition(DungeonRoom); }
	/** Server: an answer of the conversation asks Action of this NPC. False when this NPC does not do that. */
	bool ServerRunAction(class APTPlayerController& Player, FName Action);

	// IPTInteractionHandler
	virtual EPTInteractionOutcome ServerInteract(APlayerController& Player, UPTInteractableComponent& Interactable) override;
	virtual FText GetResultMessage(const UPTInteractableComponent& Interactable, EPTInteractionOutcome Outcome) const override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Npc")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Npc")
	TObjectPtr<UStaticMeshComponent> Head;

	/** Optional local-only authored model, loaded by the DialogueId/LookKey folder convention. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Npc")
	TObjectPtr<UStaticMeshComponent> LocalModel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Npc")
	TObjectPtr<UPTInteractableComponent> Interactable;

	/**
	 * The NPC as a person: a body of the appearance catalog dressed by the catalog's NpcLooks entry of this NPC
	 * (LookKey, or DialogueId when that is empty). Worked out on every machine that draws; with no entry, or a look
	 * this machine's catalog can't make, the Blueprint's shapes (Body, Head) stay.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Npc")
	TObjectPtr<class USkeletalMeshComponent> Figure;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Npc")
	TObjectPtr<class UPTAppearanceComponent> Appearance;

	/**
	 * The NPC's name over its head (ui.md 2.3), on every machine that draws: a trainer's name, else who speaks in its
	 * conversation (the start node's speaker). Hidden for an NPC with neither. It faces the fixed top-down camera.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Npc")
	TObjectPtr<class UTextRenderComponent> NameLabel;

	/** The catalog's NpcLooks key of this NPC; empty = its DialogueId. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Npc")
	FName LookKey;

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// --- How the figure lives (cosmetic, worked out on each machine; timers, never tick) ---
	/** Someone this close (cm) is looked at. */
	UPROPERTY(EditDefaultsOnly, Category = "Npc|Life", meta = (ClampMin = "0"))
	float FaceDistance = 450.f;

	/** How far the figure turns from its own front, at most (degrees). */
	UPROPERTY(EditDefaultsOnly, Category = "Npc|Life", meta = (ClampMin = "0", ClampMax = "180"))
	float MaxTurn = 70.f;

	/** Alone, it glances to a side this wide (degrees), every GlanceSeconds (a range, in seconds). */
	UPROPERTY(EditDefaultsOnly, Category = "Npc|Life", meta = (ClampMin = "0", ClampMax = "90"))
	float GlanceAngle = 30.f;

	UPROPERTY(EditDefaultsOnly, Category = "Npc|Life")
	FVector2D GlanceSeconds = FVector2D(3.0, 8.0);

	/** Degrees per second of a turn, at most; it slows down as it gets there (TurnEase). */
	UPROPERTY(EditDefaultsOnly, Category = "Npc|Life", meta = (ClampMin = "1"))
	float TurnSpeed = 140.f;

	/** How fast a turn eases into its end (higher = sharper); the owner, 18/10: the turns looked stiff. */
	UPROPERTY(EditDefaultsOnly, Category = "Npc|Life", meta = (ClampMin = "0.5"))
	float TurnEase = 5.f;

	/** A model that has no animation (a local NPC model) breathes: it grows this much taller and back (0.012 = 1.2 %). */
	UPROPERTY(EditDefaultsOnly, Category = "Npc|Life", meta = (ClampMin = "0"))
	float BreathAmount = 0.012f;

	/** Seconds of one breath. */
	UPROPERTY(EditDefaultsOnly, Category = "Npc|Life", meta = (ClampMin = "0.5"))
	float BreathSeconds = 3.6f;

private:
	void LookAround();
	void ShowName(FName NameKey);
	void FaceNameToCamera();
	FTimerHandle NameTimer;
	void StepTurn();
	/** Starts the optional local model load. True means it owns the NPC's visuals, even while loading. */
	bool AskForLocalModel();
	FTimerHandle LookTimer;
	FTimerHandle TurnTimer;
	/** The breathing of a local model (cosmetic, this machine only; a timer, never a tick). */
	void StepBreath();
	FTimerHandle BreathTimer;
	float BreathPhase = 0.f;
	/** The model's own scale, which the breath rides on. */
	FVector BreathBase = FVector::OneVector;
	float Glance = 0.f;
	float GoalYaw = 0.f;
	float FigureYaw = 0.f;
	double NextGlanceTime = 0.0;
	TSharedPtr<FStreamableHandle> LocalModelHandle;

protected:

	/**
	 * A TEMPORARY QA helper (2026-10-03), not the creature center of M6: used, the server heals the player's whole team
	 * (PTPartner::HealTeam: full HP and MP, fainted ones conscious again, the partner that is out too, and the living
	 * trainer's HP) and the NPC says
	 * "Npc.Healer". No dialogue, no respawn point.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Npc")
	bool bHealsTeam = false;

	/**
	 * A TEMPORARY test depot point (M3, 2026-10-03), not the creature center's counter of M6: used, the server opens
	 * the player's item depot (APTPlayerController::ServerOpenDepot) while the trainer stays close; the NPC says
	 * "Npc.Depot".
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Npc")
	bool bOpensDepot = false;

	/** The conversation answer "Market" opens the Market's screen for the player (docs/gdd/mercado.md). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Npc")
	bool bOpensMarket = false;

	/**
	 * The professor (2026-10-13): used by a character that has no creature and never chose one, the server offers the
	 * starters (APTPlayerController::ServerOfferStarter); the choice itself is Net.Action.ChooseStarter.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Npc")
	bool bOffersStarter = false;

	/**
	 * The conversation this NPC has (UPTDialogueSet, dialogues.csv). With one, using the NPC only opens it: what the NPC
	 * does (heal, shop, depot, starter) happens when an answer asks for it (ServerRunAction), so "the healer asks first".
	 * Without one the NPC acts at once and says its phrase, as the test NPCs of L_Dev do.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Npc")
	FName DialogueId;

	/** The rival (2026-10-14): asked, tells which first creature it took (the one that beats the player's). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Npc")
	bool bRival = false;

	/**
	 * A trainer (treinadores.md): asked (the answer "Battle"; or used, when it has no conversation), the server starts
	 * this fight of UPTTrainerSettings. Empty = the trainer named like its DialogueId, if there is one.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Npc")
	FName TrainerId;

	/**
	 * The keeper of a dungeon (masmorras.md): asked (the answer "Dungeon"; or used, when it has no conversation), the
	 * server starts a run of this dungeon of UPTDungeonSettings, its room at DungeonRoom from this NPC (in its own
	 * space: X forward).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Npc")
	FName DungeonId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Npc")
	FVector DungeonRoom = FVector(1200.0, 0.0, 0.0);

	/** The trainer this NPC is, or None. */
	FName GetTrainerId() const;

	/** Server: this NPC healed Player's team. */
	void NoteHealed(APlayerController& Player) const;

	/** A shopkeeper (2026-10-13): used, the server opens this shop of UPTShopSettings for the player (ServerOpenShop). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Npc")
	FName ShopId;

	/**
	 * Sells this city's citizenship (answer "Citizenship"; [/Script/PTGameplay.PTCitizenshipSettings]): a faint brings
	 * the buyer back at CitizenshipCenter, the city's Center in this map. None = sells nothing.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Npc")
	FName CitizenshipCity;

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Npc")
	TObjectPtr<AActor> CitizenshipCenter;

	/** The String Table entry (PTWorld) of what it says when Phrase is empty and no flag names one ("Npc.Guard"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Npc")
	FName PhraseKey;

	/** What the NPC says (localizable; use a String Table entry). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Npc", meta = (MultiLine = "true"))
	FText Phrase;
};
