// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "PTInteractionSettings.generated.h"

/**
 * Focus and interaction numbers (Vol. 1 ch. 13, ADR-008, docs/gdd/interacao.md). Values live in DefaultGame.ini
 * [/Script/PTGameplay.PTInteractionSettings].
 */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "TamerOnline Interaction"))
class PTGAMEPLAY_API UPTInteractionSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	// --- Focus (client) ---
	/** How often the local player's focus is picked (s). Read when the focus starts. */
	UPROPERTY(config, EditAnywhere, Category = "Focus", meta = (ClampMin = "0.05"))
	float FocusInterval = 0.2f;

	/** Candidates farther than CloseRadius must be inside this cone around the trainer's facing (degrees). */
	UPROPERTY(config, EditAnywhere, Category = "Focus", meta = (ClampMin = "0", ClampMax = "180"))
	float FrontConeHalfAngle = 70.f;

	/** Candidates this close count in any direction (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Focus", meta = (ClampMin = "0"))
	float CloseRadius = 120.f;

	/** Score = distance x (1 + AnglePenalty x (1 - cos(angle)) / 2): higher prefers what is straight ahead. */
	UPROPERTY(config, EditAnywhere, Category = "Focus", meta = (ClampMin = "0"))
	float AnglePenalty = 1.f;

	/** The current focus is kept unless another candidate's score is lower by this fraction (no flicker). */
	UPROPERTY(config, EditAnywhere, Category = "Focus", meta = (ClampMin = "0", ClampMax = "0.9"))
	float SwitchMargin = 0.2f;

	/** Line-of-sight traces per update, tried on the best candidates in order. */
	UPROPERTY(config, EditAnywhere, Category = "Focus", meta = (ClampMin = "1"))
	int32 MaxLineOfSightChecks = 3;

	// --- Interaction ---
	/** Range of an interactable whose own Range is 0 (cm, from the trainer to the interaction point). */
	UPROPERTY(config, EditAnywhere, Category = "Interaction", meta = (ClampMin = "1"))
	float DefaultRange = 250.f;

	/** Extra range the server allows for latency (cm). Beyond Range + this, a request is Invalid. */
	UPROPERTY(config, EditAnywhere, Category = "Interaction", meta = (ClampMin = "0"))
	float ServerRangeTolerance = 75.f;

	/** A click on an interactable out of range walks until this fraction of its range, then interacts. */
	UPROPERTY(config, EditAnywhere, Category = "Interaction", meta = (ClampMin = "0.1", ClampMax = "1"))
	float ClickWalkRangeFactor = 0.8f;

	/**
	 * Gamepad: the move slot (0-based) whose face button interacts instead while something usable is in focus and the
	 * trainer is out of combat (the user's rule of 2026-10-13: the A button). -1 turns it off.
	 */
	UPROPERTY(config, EditAnywhere, Category = "Interaction", meta = (ClampMin = "-1"))
	int32 GamepadInteractSkillSlot = 0;

	/** Every conversation of the game (generated from dialogues.csv by m6_dialogue_data.py). Loaded on first use. */
	UPROPERTY(config, EditAnywhere, Category = "Dialogue")
	TSoftObjectPtr<class UPTDialogueSet> Dialogues;

	/** The conversation box closes by itself once the trainer walked this far from where it opened (cm; 0 = never). */
	UPROPERTY(config, EditAnywhere, Category = "Dialogue", meta = (ClampMin = "0"))
	float DialogueWalkAwayDistance = 250.f;

	/** How far from the NPC an answer that asks something of it is still taken (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Dialogue", meta = (ClampMin = "100"))
	float DialogueActionDistance = 500.f;

	/** How long a cleared field obstacle (a tree cut, a rock smashed: APTFieldObstacle) stays gone (s). PROVISIONAL. */
	UPROPERTY(config, EditAnywhere, Category = "Obstacles", meta = (ClampMin = "1"))
	float FieldObstacleReturnSeconds = 120.f;

	/** How long a result text (a sign, "the chest is empty") stays on screen (s). */
	UPROPERTY(config, EditAnywhere, Category = "Interaction", meta = (ClampMin = "0.5"))
	float MessageDuration = 6.f;

	/**
	 * The real outline of usable things (ADR-020): a post-process material reading Custom Stencil (M_PT_Outline, made by
	 * Tools/unreal/m2b5_outline.py). Used on desktop with sg.PostProcessQuality >= OutlineMinQuality; elsewhere (mobile,
	 * Low) the cheap CPD rim of M_PT_Prop (ADR-014).
	 */
	UPROPERTY(config, EditAnywhere, Category = "Highlight", meta = (AllowedClasses = "/Script/Engine.MaterialInterface"))
	TSoftObjectPtr<class UMaterialInterface> OutlineMaterial;

	UPROPERTY(config, EditAnywhere, Category = "Highlight", meta = (ClampMin = "0", ClampMax = "4"))
	int32 OutlineMinQuality = 1;

	/** The Custom Stencil value highlighted meshes write (the outline material looks for any non-zero value). */
	UPROPERTY(config, EditAnywhere, Category = "Highlight", meta = (ClampMin = "1", ClampMax = "255"))
	int32 OutlineStencilValue = 1;
};
