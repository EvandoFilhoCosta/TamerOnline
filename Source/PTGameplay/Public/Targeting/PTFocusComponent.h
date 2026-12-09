// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Targeting/PTFocusCandidate.h"
#include "PTFocusComponent.generated.h"

class APawn;
class APlayerController;

DECLARE_MULTICAST_DELEGATE_ThreeParams(FPTOnFocusChanged, EPTFocusChannel /*Channel*/, UObject* /*Old*/, UObject* /*New*/);

/**
 * The one focus service of the local player (Vol. 1 ch. 13, ADR-008): what "the target" is, with or without a
 * cursor. Interaction uses the Interact channel now; creature selection uses the Target channel from M2, so there is
 * a single targeting system.
 *
 * On a timer (FocusInterval, 0.2 s; no tick), per channel:
 * - with the mouse cursor, a hovered candidate in range wins;
 * - otherwise (and on gamepad and touch) the nearest valid candidate in front of the trainer, kept until another one
 *   is clearly better (SwitchMargin), with line of sight checked on the best few;
 * - CycleFocus (IA_SwitchTarget) steps through the valid candidates and keeps the choice while it stays valid.
 *
 * Lives on APTPlayerController and runs only on the local controller. Purely local: nothing is replicated, and the
 * server rechecks everything a focused target is used for.
 */
/** The mouse cursors of the UI pack (DefaultEngine.ini HardwareCursors maps each to its image). */
enum class EPTCursor : uint8 { Default, Attack, Blocked, Take, Talk, Capture };

UCLASS(ClassGroup = (TamerOnline))
class PTGAMEPLAY_API UPTFocusComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPTFocusComponent();

	/** Starts the focus timer. Does nothing on a controller that isn't local. */
	void Start();
	void Stop();

	/** The focused candidate of a channel (an IPTFocusCandidate), or null. */
	UObject* GetFocus(EPTFocusChannel Channel) const;

	template <typename T>
	T* GetFocus(EPTFocusChannel Channel) const { return Cast<T>(GetFocus(Channel)); }

	/** The candidate under the mouse cursor at the last update, in range or not (mouse only), or null. */
	UObject* GetHovered(EPTFocusChannel Channel) const;

	/**
	 * The cursor for what the mouse is over (pure; the names are the pack's, docs/UI). Over a hostile creature: the
	 * sword, or "blocked" with no creature out (the trainer never attacks). Over a fainted body: the ball when the
	 * player carries one, else the hand. Over someone to talk to: the speech cursor. Over anything else usable: the hand.
	 */
	static EPTCursor PickCursor(bool bOverTarget, bool bPartnerOut, bool bOverUsable, bool bUsableIsTalk, bool bUsableIsBody, bool bHasBall);

	/** Moves the focus to the next valid candidate (best first, wrapping) and keeps it while it stays valid. */
	void CycleFocus(EPTFocusChannel Channel);

	/** Picks again now instead of at the next timer (e.g. right after an interaction changed what is valid). */
	void RefreshNow();

	/** Fires on the local machine when a channel's focus changes. */
	FPTOnFocusChanged OnFocusChanged;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	struct FScoredCandidate
	{
		UObject* Object = nullptr;
		IPTFocusCandidate* Candidate = nullptr;
		float Score = -1.f;
	};

	APlayerController* GetLocalController() const;
	void UpdateFocus();
	/** Valid candidates of a channel with their scores, best first. */
	TArray<FScoredCandidate> GatherScored(EPTFocusChannel Channel, const APlayerController& Player, const APawn& Pawn) const;
	bool HasLineOfSightTo(const APawn& Pawn, const IPTFocusCandidate& Candidate) const;
	void SetFocus(EPTFocusChannel Channel, UObject* NewFocus, bool bManual);
	void ClearAll();
	/** The mouse cursor for what is hovered: the attack cursor over a target, the hand over a usable thing. */
	void ApplyCursor();
	/** ADR-014: lights the hovered (else focused) Interact candidate and unlights the previous one. */
	void UpdateHighlight();
	/** pt.Focus.Debug: logs every candidate as the focus sees it, at most once per second. */
	void LogDebugState(const APlayerController& Player, const APawn& Pawn, const struct FPTFocusRules& Rules);
	double LastDebugLogTime = -1.0;

	static constexpr int32 NumChannels = static_cast<int32>(EPTFocusChannel::Count);

	TWeakObjectPtr<UObject> Focus[NumChannels];
	TWeakObjectPtr<UObject> Hovered[NumChannels];
	/** The focus was picked with CycleFocus: keep it while it stays valid. */
	bool bManualFocus[NumChannels] = {};
	TEnumAsByte<EMouseCursor::Type> AppliedCursor = EMouseCursor::Default;
	TArray<TWeakObjectPtr<UObject>> Highlighted[NumChannels];
	/** ADR-020: the local body's camera gets the outline post-process once (desktop, Medium+). */
	void EnsureOutlinePostProcess();
	TWeakObjectPtr<class APawn> OutlinePawn;
	TSharedPtr<struct FStreamableHandle> OutlineHandle;

	FTimerHandle UpdateTimer;
};
