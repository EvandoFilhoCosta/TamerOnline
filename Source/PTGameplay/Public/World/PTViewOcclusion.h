// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Subsystems/WorldSubsystem.h"
#include "PTViewOcclusion.generated.h"

class UInstancedStaticMeshComponent;

/** What lets the camera above see the trainer under canopies (ADR-035). [/Script/PTGameplay.PTViewOcclusionSettings]. */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "PT View Occlusion"))
class PTGAMEPLAY_API UPTViewOcclusionSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** The instanced trees whose leaves may fade carry this component tag (the map scripts put it). */
	UPROPERTY(config, EditAnywhere, Category = "View")
	FName CanopyTag = TEXT("PTCanopy");

	/** Trees this close to the trainer (cm, from the instance's bounds) fade their leaves. */
	UPROPERTY(config, EditAnywhere, Category = "View", meta = (ClampMin = "0"))
	float Radius = 450.f;

	/** How often it looks again (s). */
	UPROPERTY(config, EditAnywhere, Category = "View", meta = (ClampMin = "0.02"))
	float Interval = 0.1f;
};

namespace PTViewOcclusion
{
	/** What changes between two looks (pure; PT.Gameplay.World.ViewOcclusion): the instances to fade and to bring back. */
	PTGAMEPLAY_API void Diff(const TSet<int32>& Before, const TArray<int32>& Now, TArray<int32>& OutFade, TArray<int32>& OutRestore);
}

/**
 * On a machine that draws: the trees near the trainer the camera follows get per-instance custom data 0 = 1 (the leaf
 * material dithers them away; the nature pack's leaves are patched by Tools/unreal/world01_look.py), and back to 0
 * when it walks off. A timer, no tick; nothing on a dedicated server; nothing replicates.
 */
UCLASS()
class PTGAMEPLAY_API UPTViewOcclusionSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

private:
	void Refresh();

	TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>> Canopies;
	TMap<TWeakObjectPtr<UInstancedStaticMeshComponent>, TSet<int32>> Faded;
	bool bGathered = false;
	FTimerHandle Timer;
};
