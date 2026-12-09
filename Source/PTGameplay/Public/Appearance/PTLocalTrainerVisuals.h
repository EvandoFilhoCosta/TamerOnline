// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "PTLocalTrainerVisuals.generated.h"

class UAnimInstance;
class USkeletalMesh;

/** What one body of the catalog looks like on this machine: a leader mesh, the parts that follow it, its animation. */
USTRUCT(BlueprintType)
struct PTGAMEPLAY_API FPTLocalTrainerBody
{
	GENERATED_BODY()

	/** FPTBodyEntry::BodyId of the catalog. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Body")
	uint8 BodyId = 0;

	/** The leader of the pose: a part with the whole skeleton (the head). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Body")
	TSoftObjectPtr<USkeletalMesh> Body;

	/** Clothes, hands, hair: they follow the leader's pose and keep their own materials. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Body")
	TArray<TSoftObjectPtr<USkeletalMesh>> Parts;

	/** The animation of that skeleton (the project's own is for the standard skeleton). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Body")
	TSoftClassPtr<UAnimInstance> AnimClass;
};

/**
 * The trainer bodies of a character pack that lives only on this machine (Content/Action_Male_and_Female, git-ignored;
 * docs/pipeline/external-art.md): the same idea as UPTLocalCreatureVisuals. When the asset exists, a trainer whose
 * BodyId it names shows the pack's model instead of the gray body and its outfits; nothing replicated changes (the
 * appearance is still only ids). Written by Tools/unreal/local_trainer_visuals.py; never committed, never cooked.
 */
UCLASS()
class PTGAMEPLAY_API UPTLocalTrainerVisuals : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Where the script writes the asset. */
	static const FSoftObjectPath AssetPath;

	/** Off in processes that must look the same on every machine (the acceptance battery's bots). */
	static bool bEnabled;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bodies")
	TArray<FPTLocalTrainerBody> Bodies;

	const FPTLocalTrainerBody* FindBody(uint8 BodyId) const;

	/** Pure: the local body is used when it is on, the asset has that body, and no full look is worn. */
	static bool ShouldUse(bool bOn, bool bHasBody, int32 LookId);

	/** The asset is on this machine (its package exists) and the option is on. */
	static bool IsAvailable();
};
