// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/PTInteractionHandler.h"
#include "PTChestActor.generated.h"

class UPTInteractableComponent;
class UStaticMeshComponent;

/** Server-side "once per character" bookkeeping, kept apart from the actor so it is unit-tested. */
struct FPTOncePerCharacter
{
	/** True the first time a key is used; false for every repeat. */
	bool TryUse(const FString& CharacterKey)
	{
		bool bAlreadyUsed = false;
		Used.Add(CharacterKey, &bAlreadyUsed);
		return !bAlreadyUsed;
	}

	bool HasUsed(const FString& CharacterKey) const { return Used.Contains(CharacterKey); }

private:
	TSet<FString> Used;
};

/**
 * A chest that each character can open once in its lifetime (Vol. 1 ch. 13 test object). It is the first case of the
 * "quest chest" type; the other chest types are designed in docs/gdd/interacao.md §6 (not built yet).
 * - Server: remembers who opened it, by character key. **Not persisted: a server restart forgets it.** Until M5 there
 *   are no characters, so the key is the player's net id; M5 swaps it for the character id plus a stable chest id and
 *   stores the record server-side (it also feeds the website quest tracker).
 * - Client: the lid opens locally for the player who opened it (per-player, like instanced loot), and the prompt
 *   hides for that player. After a reconnect the prompt shows again and the server answers AlreadyUsed.
 * No reward yet: items come at M3, loot and the Looted event at M4. Not replicated (a static map actor).
 * Meshes are set in the Blueprint shell (BP_PT_Chest).
 */
UCLASS()
class PTGAMEPLAY_API APTChestActor : public AActor, public IPTInteractionHandler
{
	GENERATED_BODY()

public:
	APTChestActor();

	/**
	 * The server-side key of the player's character. Until M5 (characters) it is the PlayerState's unique net id, or
	 * its PlayerId without one.
	 */
	static FString GetCharacterKey(const APlayerController& Player);
	/** The record a stored character keeps of this chest (APTPlayerState::HasRecord): the map and the actor's name. */
	static FName MakeRecordId(const FString& MapName, const FString& ActorName);

	// IPTInteractionHandler
	virtual EPTInteractionOutcome ServerInteract(APlayerController& Player, UPTInteractableComponent& Interactable) override;
	virtual bool IsInteractableFor(const APlayerController& Player, const UPTInteractableComponent& Interactable) const override;
	virtual void OnInteractionConfirmed(APlayerController& Player, UPTInteractableComponent& Interactable, EPTInteractionOutcome Outcome) override;
	virtual FText GetResultMessage(const UPTInteractableComponent& Interactable, EPTInteractionOutcome Outcome) const override;

	/** A chest of a choice group (UPTChestSettings): the character takes one chest of the group, once, forever. */
	FName GetChoiceGroup() const { return ChoiceGroup; }
	int32 GetChoiceIndex() const { return ChoiceIndex; }
	/** Local: the group's choice is known (Chosen: the chest taken). That one stands open, the others go. */
	void ShowChoice(int32 Chosen);
	/** Local: stands open (or goes) as the local player's known chest records say (APTPlayerController::KnowsChestRecord). */
	void ShowKnownState(const class APTPlayerController& Viewer);
	/** This chest's record for a stored character ("chest.<Map>.<Actor>"). */
	FName GetRecordId() const;

protected:
	virtual void BeginPlay() override;
	void OpenLid();
public:

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<UStaticMeshComponent> Base;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<UStaticMeshComponent> Lid;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<UPTInteractableComponent> Interactable;

	/** Added to the lid's relative rotation once opened (local, per player). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest")
	FRotator LidOpenRotation = FRotator(70.f, 0.f, 0.f);

	/** Added to the lid's relative location once opened (the placeholder lid pivots at its centre). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest")
	FVector LidOpenOffset = FVector(-30.f, 0.f, 30.f);

	/** None: a plain chest. Else its group in [/Script/PTGameplay.PTChestSettings] Choices. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest")
	FName ChoiceGroup;

	/** Which chest of the group this is (its line among the group's lines, from 0). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest", meta = (ClampMin = "0"))
	int32 ChoiceIndex = 0;

private:
	/** Server only. */
	FPTOncePerCharacter OpenedBy;

	/** Client only: the local player opened it (this session). */
	bool bOpenedLocally = false;
};
