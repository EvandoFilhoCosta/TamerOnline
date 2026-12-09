// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PTEmoteComponent.generated.h"

class ACharacter;
class UAnimMontage;
class UPTEmoteSet;

/** What the server says this body is emoting. Sequence changes on every start, so the same emote plays again. */
USTRUCT()
struct FPTEmoteState
{
	GENERATED_BODY()

	static constexpr uint8 None = MAX_uint8;

	UPROPERTY()
	uint8 Index = None;

	UPROPERTY()
	uint8 Sequence = 0;
};

/** Result of a start request, so the caller can tell a bad request from an honest "not now". */
enum class EPTEmoteStartResult : uint8
{
	Started,
	/** Index out of range or no montage: an honest client never sends this (counted as Invalid, ADR-003). */
	InvalidEmote,
	/** Valid emote, but not now (e.g. falling; dead in Stage 3). A normal race, dropped quietly. */
	NotAllowedNow,
};

/** A clip emote starts (bPlaying) or stops on this machine; the body plays the clip it has under Id. */
DECLARE_MULTICAST_DELEGATE_TwoParams(FPTClipEmoteDelegate, FName /*Id*/, bool /*bPlaying*/);

/**
 * Plays emotes on a character, decided by the server (ADR-003, docs/gdd/rede.md).
 *
 * The server sets a replicated EmoteState; every machine plays or stops the montage from it (OnRep). The start is not
 * predicted: the owner sees it one round trip after pressing. Movement always wins: while an emote plays, a 0.1 s timer on
 * the server and on the owning client looks for movement input (CMC acceleration). The server then ends the emote for
 * everyone; the owner blends it out at once without waiting for the server.
 */
UCLASS(ClassGroup = (TamerOnline))
class PTGAMEPLAY_API UPTEmoteComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPTEmoteComponent();

	/** Server only. Called by the controller's validated RPC. */
	EPTEmoteStartResult ServerStartEmote(int32 Index);

	/** Server only. Ends the current emote for everyone. */
	void ServerStopEmote();

	bool IsEmoting() const { return EmoteState.Index != FPTEmoteState::None; }

	/** The replicated state: which emote, and a sequence that changes on every start (read by the acceptance battery). */
	const FPTEmoteState& GetEmoteState() const { return EmoteState; }

	const UPTEmoteSet* GetEmoteSet() const { return EmoteSet; }

	/** The body's own set (FPTBodyEntry::EmoteSet), on every machine alike; null goes back to the default set. */
	void SetBodyEmoteSet(UPTEmoteSet* BodySet);

	/** Clip emotes (FPTEmoteDefinition::IsClipEmote): never on a dedicated server. Creatures bind their visual here. */
	FPTClipEmoteDelegate OnClipEmote;

protected:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** The emotes this body can play. Montages inside are soft references, loaded on first use. */
	UPROPERTY(EditDefaultsOnly, Category = "Emote")
	TObjectPtr<UPTEmoteSet> EmoteSet;

	/** The Blueprint's set, kept while a body's own set is in use. */
	UPROPERTY(Transient)
	TObjectPtr<UPTEmoteSet> DefaultEmoteSet;

	/** How often the server and the owner look for movement input while an emote plays (s). */
	UPROPERTY(EditDefaultsOnly, Category = "Emote", meta = (ClampMin = "0.02"))
	float MovementCheckInterval = 0.1f;

	/**
	 * Movement input is ignored for this long after the emote starts (s). On the server, the move that was still walking
	 * can arrive after the emote RPC (reliable RPCs and unreliable moves aren't ordered).
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Emote", meta = (ClampMin = "0"))
	float MovementCancelGrace = 0.25f;

private:
	UFUNCTION()
	void OnRep_EmoteState();

	/** Makes this machine match EmoteState: start (load, play, watch movement) or stop. */
	void ApplyEmoteState();
	void OnMontageReady(uint8 Index, uint8 Sequence);
	void StopMontageLocally();

	void StartMovementWatch();
	void StopMovementWatch();
	void CheckMovement();

	ACharacter* GetCharacter() const;
	UAnimMontage* FindLoadedMontage(int32 Index) const;

	UPROPERTY(ReplicatedUsing = OnRep_EmoteState)
	FPTEmoteState EmoteState;

	/** Montages loaded so far, by emote index. Kept so a second emote doesn't load again. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UAnimMontage>> LoadedMontages;

	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> PlayingMontage;

	/** The clip emote this machine is showing, if any. */
	FName PlayingClipEmote;

	FTimerHandle MovementTimer;
	FTimerHandle EndTimer;
	double EmoteStartTime = 0.0;

	/** Owner only: the emote sequence it already stopped by moving, so a late montage load doesn't start it again. */
	int32 LocallyStoppedSequence = -1;
};
