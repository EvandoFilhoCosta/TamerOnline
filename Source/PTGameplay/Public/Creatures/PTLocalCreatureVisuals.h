// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Creatures/PTCreatureArchetype.h"
#include "Creatures/PTSpeciesData.h"
#include "Engine/DataAsset.h"
#include "PTLocalCreatureVisuals.generated.h"

/** The clips of one archetype in the local placeholder set (the same shape as UPTCreatureArchetype). */
USTRUCT(BlueprintType)
struct FPTLocalArchetypeAnimations
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TArray<FPTCreatureAnimEntry> Slots;

	/** Optional anatomy-specific move clips by moves.csv anim_family. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TMap<FName, TSoftObjectPtr<UAnimSequenceBase>> MoveFamilies;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TArray<TSoftObjectPtr<UAnimSequenceBase>> IdleBreaks;

	/** Emote clips by emote id (the same shape as UPTCreatureArchetype::Emotes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TMap<FName, TSoftObjectPtr<UAnimSequenceBase>> Emotes;
};

/**
 * Local-only placeholder visuals (M2 S3, docs/pipeline/external-art.md). The class is in the repository; the one asset
 * (AssetPath) lives in /Game/_LocalPlaceholder, which is git-ignored and never cooked, and only exists on a machine
 * that ran Tools/unreal/m2s3_import_placeholders.py. No committed asset may reference it
 * (PT.Editor.Content.PlaceholderIsolation): code finds it by path, outside Shipping only.
 */
UCLASS(BlueprintType)
class PTGAMEPLAY_API UPTLocalCreatureVisuals : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Where the import script writes the asset. */
	static const FSoftObjectPath AssetPath;

	/** Species id → visual. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TMap<int32, FPTCreatureVisual> Species;

	/** Archetype asset name (e.g. DA_PT_Archetype_BipedSmall) → clips. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TMap<FName, FPTLocalArchetypeAnimations> Archetypes;

	/** The ball of a release and a recall (APTBallFx), written by Tools/unreal/m2n7_import_ball_placeholder.py; none = the
	 *  Blueprint's sphere. Its materials are on the mesh. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ball")
	TSoftObjectPtr<UStaticMesh> BallMesh;

	/** The scale that makes BallMesh the size of a ball in the hand. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ball", meta = (ClampMin = "0.001"))
	float BallScale = 1.f;

	const FPTCreatureVisual* FindSpeciesVisual(int32 SpeciesId) const { return Species.Find(SpeciesId); }

	const FPTLocalArchetypeAnimations* FindArchetypeAnimations(FName ArchetypeName) const { return Archetypes.Find(ArchetypeName); }

	/**
	 * The visual a species shows: the local placeholder if Local has one, else the species' own visual if it has a mesh,
	 * else null (the creature keeps its Blueprint's gray dummy).
	 */
	static const FPTCreatureVisual* ResolveVisual(const UPTSpeciesData* Species, const UPTLocalCreatureVisuals* Local);

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
