// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Creatures/PTCreatureTypes.h"
#include "Engine/DataAsset.h"
#include "PTCreatureArchetype.generated.h"

class UAnimSequenceBase;

/** One animation slot of a body kind. */
USTRUCT(BlueprintType)
struct FPTCreatureAnimEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	EPTCreatureAnimSlot Slot = EPTCreatureAnimSlot::Idle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TSoftObjectPtr<UAnimSequenceBase> Animation;
};

/**
 * A body kind (Vol. 2 ch. 1.1): one rig and one set of animations shared by similar species (small biped, quadruped,
 * bird...). Every clip plays in place (root motion off): the CharacterMovementComponent moves the body.
 *
 * Empty in the repository until our own rigs exist. Placeholder clips are local only (M2 S3, never committed).
 */
UCLASS(BlueprintType)
class PTGAMEPLAY_API UPTCreatureArchetype : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	static const FPrimaryAssetType PrimaryAssetType;

	/** The base slots (Idle, Walk, the two moves, Hit, Faint...). One entry per slot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TArray<FPTCreatureAnimEntry> Slots;

	/** Optional anatomy-specific move clips by moves.csv anim_family; the broad move slots remain the fallback. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TMap<FName, TSoftObjectPtr<UAnimSequenceBase>> MoveFamilies;

	/**
	 * Idle variations ("idle break"): played now and then while standing still, picked locally on each client (cosmetic,
	 * never replicated; ideias-backlog.md #6). Empty = only the Idle slot.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TArray<TSoftObjectPtr<UAnimSequenceBase>> IdleBreaks;

	/** Emote clips by emote id (M2 S8, emotes.md): the ids of the creature emote set (UPTEmoteSet). In place, like the rest. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TMap<FName, TSoftObjectPtr<UAnimSequenceBase>> Emotes;

	/** The clip for a slot, or null if the archetype doesn't fill it. */
	TSoftObjectPtr<UAnimSequenceBase> GetAnimation(EPTCreatureAnimSlot Slot) const;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
