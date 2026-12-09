// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Targeting/PTFocusCandidate.h"
#include "Targeting/PTTargetableComponent.h"
#include "PTTargetSelectionComponent.generated.h"

class APTSelectionRing;
class UPTFocusComponent;

DECLARE_MULTICAST_DELEGATE_OneParam(FPTOnSelectedTargetChanged, AActor* /*NewTarget*/);

/**
 * The player's selected target (ADR-013), on APTPlayerController: what the trainer's creature will act on (M2 S6).
 * - The server owns it: the controller's Net.Action.SelectTarget RPC asks ServerTrySelect, which checks alive, range
 *   and UPTHostility::CanTarget. It is cleared when the target faints, disappears or goes past the keep range.
 * - Only the owner receives it (a controller replicates to its own connection only).
 * - Locally: a click selects (UPTClickToMoveComponent), IA_SwitchTarget selects the next focus candidate, and on gamepad
 *   and touch an attack command with nothing selected picks the nearest valid target (no cursor needed; nothing is
 *   selected by walking near it, 2026-10-10). A ring marks it.
 * Selecting never provokes a wild creature: the target only turns toward its selector, cosmetically (ADR-013).
 */
UCLASS(ClassGroup = (TamerOnline))
class PTGAMEPLAY_API UPTTargetSelectionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPTTargetSelectionComponent();

	AActor* GetSelected() const { return Selected; }

	/**
	 * Local: asks the server to select Target (null clears). bProvoke = the player picked it on purpose (a click, RMB,
	 * the switch-target control): a wild creature answers by attacking. The automatic selection never provokes.
	 * Skipped when it is already the selection and nothing would be provoked.
	 */
	void RequestSelect(AActor* Target, bool bProvoke = false);

	/**
	 * Local, gamepad and touch: with nothing (alive) selected, selects the focused target, as a command would (it
	 * provokes). Called by an attack command; never by walking. Returns true when it asked for a selection.
	 */
	bool SelectFocusedIfNone();

	/** The rule of SelectFocusedIfNone (pure; PT.Gameplay.Targeting.NoSelectionByItself). */
	static bool ShouldPickFocused(bool bUsesPointer, bool bHasLivingSelection, bool bHasFocusCandidate);

	/** Local: keeps the focus component a command picks its target from on gamepad and touch. */
	void StartLocal(UPTFocusComponent* InFocus);

	/** Server: checks and stores the selection; the target turns toward the trainer. Returns why not, if not. */
	EPTSelectCheck ServerTrySelect(AActor* Target);

	/** Server: clears the selection. */
	void ServerClear();

	/** Every machine that knows the selection (server and owner): it changed. */
	FPTOnSelectedTargetChanged OnSelectedChanged;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** The ring under the selected target (a Blueprint shell of APTSelectionRing). Loaded on first use. */
	UPROPERTY(EditDefaultsOnly, Category = "Targeting")
	TSoftClassPtr<APTSelectionRing> RingClass;

private:
	UFUNCTION()
	void OnRep_Selected();

	void SetSelected(AActor* Target);
	void ServerCheckSelection();
	/** Owning client, on a timer while something is selected: the target vanished here (relevancy): clear. */
	void LocalCheckSelection();
	FTimerHandle LocalCheckTimer;
	void OnFocusChanged(EPTFocusChannel Channel, UObject* Old, UObject* New);
	bool UsesPointer() const;
	void UpdateRing();
	FDelegateHandle OrderHandle;

	/** Which actor the focus ring marks (pure): the creature a command would pick, only without a pointer and only
	 *  while it is not already the selection. */
public:
	static AActor* PickFocusRingTarget(bool bUsesPointer, AActor* FocusCandidate, AActor* SelectedNow);
private:
	/** Local, on a slow timer: the focus ring follows what it marks. (No ring under the player's own creature: 2026-10-12.) */
	void UpdateAuxRings();
	UPROPERTY(Transient)
	TObjectPtr<APTSelectionRing> FocusRing;
	FTimerHandle AuxRingTimer;
	bool bAuxRingsAsked = false;
	APlayerController* GetController() const;

	UPROPERTY(ReplicatedUsing = OnRep_Selected)
	TObjectPtr<AActor> Selected;

	UPROPERTY(Transient)
	TObjectPtr<APTSelectionRing> Ring;

	TWeakObjectPtr<UPTFocusComponent> Focus;
	FDelegateHandle FocusChangedHandle;
	FTimerHandle CheckTimer;
	bool bLoadingRing = false;
};
