// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "Creatures/PTCreatureTypes.h"
#include "PTCreatureAnimInstance.generated.h"

class UAnimSequenceBase;

/** What the creature's body is doing, for picking its clip (pure; PT.Gameplay.Creature.AnimSlotPick). */
struct FPTCreatureAnimInput
{
	float Speed = 0.f;
	bool bDead = false;
	/** The Faint clip has finished: hold FaintLoop. */
	bool bFaintDone = false;
	bool bInCombat = false;
	/** A Hit clip is playing. */
	bool bHitActive = false;
	/** A move clip is playing (PhysicalMove or SpecialMove, M2 S6). */
	bool bMoveActive = false;
	EPTCreatureAnimSlot MoveSlot = EPTCreatureAnimSlot::PhysicalMove;
};

namespace PTCreatureAnim
{
	/** The archetype slot for a state: faint > hit > move > run > walk > battle idle > idle. */
	PTGAMEPLAY_API EPTCreatureAnimSlot PickSlot(const FPTCreatureAnimInput& Input, float WalkMinSpeed, float RunMinSpeed);

	/** Slots that loop; the others play once (Hit, Faint, the two moves, Happy). */
	PTGAMEPLAY_API bool IsLooping(EPTCreatureAnimSlot Slot);

	/**
	 * Which bones keep walking under a move clip (pure; PT.Gameplay.Creature.AnimLegs): 1 for the bones the legs layer
	 * drives (everything outside the first spine bone's branch, and any leg, thigh, calf, knee, foot or toe inside it),
	 * 0 for the upper body that plays the move. Names and parents are the skeleton's, in order. Empty when the body has
	 * no spine bone (a fish, a snake): the move then plays on the whole body.
	 */
	PTGAMEPLAY_API TArray<uint8> MakeLegsMask(const TArray<FName>& BoneNames, const TArray<int32>& Parents);

	/** A family clip when present, otherwise the existing physical/special fallback (pure). */
	PTGAMEPLAY_API UAnimSequenceBase* PickMoveMontage(
		const TMap<FName, TObjectPtr<UAnimSequenceBase>>& FamilyMontages, FName Family,
		UAnimSequenceBase* Physical, UAnimSequenceBase* Special, bool bPhysical);
}

/** Evaluates the current clip, cross-faded from the previous one (worker thread; state copied in PreUpdate). */
USTRUCT()
struct FPTCreatureAnimInstanceProxy : public FAnimInstanceProxy
{
	GENERATED_BODY()

	FPTCreatureAnimInstanceProxy() = default;
	explicit FPTCreatureAnimInstanceProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}

	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override;
	virtual bool Evaluate(FPoseContext& Output) override;

private:
	const UAnimSequenceBase* Current = nullptr;
	const UAnimSequenceBase* Previous = nullptr;
	double CurrentTime = 0.0;
	double PreviousTime = 0.0;
	/** 0 = all previous, 1 = all current. */
	float Blend = 1.f;
	/** The walk under a move: its clip, time and weight, and which mesh bones it drives. */
	const UAnimSequenceBase* Legs = nullptr;
	double LegsTime = 0.0;
	float LegsWeight = 0.f;
	TArray<uint8> LegsMask;
};

/**
 * A creature's animation without an Animation Blueprint (M2 S4): plays the archetype's clips by state and cross-fades
 * between them (UPTCreatureSettings::AnimCrossfadeSeconds). Idle breaks play now and then while idle, picked locally
 * (cosmetic, never replicated). Every clip plays in place: the CharacterMovementComponent moves the body.
 * Clients only: the dedicated server never loads visuals.
 */
UCLASS(Transient, NotBlueprintable)
class PTGAMEPLAY_API UPTCreatureAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

	friend struct FPTCreatureAnimInstanceProxy;

public:
	/** The archetype's clips (slot → clip) and idle breaks, already loaded. */
	void SetClips(const TMap<EPTCreatureAnimSlot, TObjectPtr<UAnimSequenceBase>>& InClips,
		const TMap<FName, TObjectPtr<UAnimSequenceBase>>& InMoveFamilies,
		const TArray<TObjectPtr<UAnimSequenceBase>>& InIdleBreaks);

	/** Fainted (State.Dead) or back. */
	void SetDead(bool bInDead);

	/** Plays the Hit clip once (the body took damage). */
	void PlayHit();

	/** Plays a move's clip once (GameplayCue.Move.Use, M2 S6). */
	void PlayMove(FName Family, bool bPhysical);

	/** Plays an emote clip once while the body stands (idle or battle idle); anything else (walking, a hit, a move,
	 *  a faint) ends it (M2 S8). */
	void PlayEmote(UAnimSequenceBase* Clip);
	void StopEmote();
	bool IsPlayingEmote() const { return bEmoteActive; }

	EPTCreatureAnimSlot GetCurrentSlot() const { return CurrentSlot; }

protected:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;

private:
	void Switch(UAnimSequenceBase* Clip, EPTCreatureAnimSlot Slot);
	UAnimSequenceBase* FindClip(EPTCreatureAnimSlot Slot) const;
	void ScheduleIdleBreak();
	/** The legs mask of the mesh in use (built once per mesh). */
	void RefreshLegsMask();
	/** Moving while a move clip plays: the legs keep the walk or the run (the owner, F11 of 18/10 and 19/10). */
	void UpdateLegs(float DeltaSeconds, float Speed, bool bMovePlaying);

	UPROPERTY(Transient)
	TMap<EPTCreatureAnimSlot, TObjectPtr<UAnimSequenceBase>> Clips;

	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<UAnimSequenceBase>> MoveFamilies;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UAnimSequenceBase>> IdleBreaks;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> CurrentClip;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> PreviousClip;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> MoveClip;

	EPTCreatureAnimSlot CurrentSlot = EPTCreatureAnimSlot::Idle;
	double CurrentTime = 0.0;
	double PreviousTime = 0.0;
	float Blend = 1.f;
	bool bDead = false;
	bool bFaintDone = false;
	bool bHitActive = false;
	bool bMoveActive = false;
	EPTCreatureAnimSlot MoveSlot = EPTCreatureAnimSlot::PhysicalMove;
	bool bPlayingIdleBreak = false;
	/** The one-shot playing over the idle is a commanded emote, not an idle break. */
	bool bEmoteActive = false;
	/** Seconds of idle left before the next idle break. */
	float IdleBreakIn = 0.f;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> LegsClip;
	double LegsTime = 0.0;
	float LegsWeight = 0.f;
	TArray<uint8> LegsMask;
	TWeakObjectPtr<const UObject> LegsMaskMesh;
};
