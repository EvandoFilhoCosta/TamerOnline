// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "PTEmoteSet.generated.h"

class UAnimMontage;

/** Whose emote the player asks for (the emote wheel's two pages, emotes.md §2). */
UENUM()
enum class EPTEmoteBody : uint8
{
	Trainer,
	/** The active creature (the partner that is out). */
	Creature,
};

/**
 * One emote: an id and the montage every client plays (loaded on demand).
 * Members are EditAnywhere: a struct has no defaults of its own, so EditDefaultsOnly would lock it wherever it isn't
 * inside an asset (e.g. built from Python). Where it can be edited is decided by the owning property (UPTEmoteSet::Emotes).
 */
USTRUCT(BlueprintType)
struct FPTEmoteDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Emote")
	FName Id;

	/**
	 * Plays on the DefaultSlot (full body), so any movement ends the emote (ADR-003). Must play in place: its sequences
	 * have root motion off and the root locked (data validation reports a montage with root motion).
	 */
	UPROPERTY(EditAnywhere, Category = "Emote")
	TSoftObjectPtr<UAnimMontage> Montage;

	/**
	 * A clip emote (M2 S8): no montage. The body plays the clip its own animation data has under Id (a creature's
	 * archetype, UPTCreatureArchetype::Emotes), and the server, which loads no visuals, ends the emote after this long (s).
	 */
	UPROPERTY(EditAnywhere, Category = "Emote", meta = (ClampMin = "0"))
	float ClipSeconds = 0.f;

	bool IsClipEmote() const { return Montage.IsNull() && ClipSeconds > 0.f; }
};

/**
 * The emotes a body can play. The RPC sends an index into Emotes, so the order is part of the data.
 * Player-facing names are in the PTUI String Table ("Emote.<Id>"), shown by the emote wheel.
 */
UCLASS(BlueprintType, Const)
class PTGAMEPLAY_API UPTEmoteSet : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "Emote")
	TArray<FPTEmoteDefinition> Emotes;

#if WITH_EDITOR
	/** Every emote needs a montage, and no emote montage may have root motion (emotes play in place). */
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
