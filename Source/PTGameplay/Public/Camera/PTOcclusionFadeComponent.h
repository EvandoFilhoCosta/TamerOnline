// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PTOcclusionFadeComponent.generated.h"

/**
 * On the locally controlled trainer: every CheckInterval seconds, sweeps from the camera to the owner and tells
 * anything IPTFadeable in the way to fade out, and anything that stopped blocking to come back (ADR-002).
 * Active only on the owning client; the trainer deactivates it everywhere else.
 */
UCLASS(ClassGroup = (TamerOnline), meta = (BlueprintSpawnableComponent))
class PTGAMEPLAY_API UPTOcclusionFadeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPTOcclusionFadeComponent();

	virtual void Activate(bool bReset = false) override;
	virtual void Deactivate() override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditDefaultsOnly, Category = "Occlusion")
	float CheckInterval = 0.1f;

	/** Sweep radius, so thin gaps don't flicker and the character's width is covered. */
	UPROPERTY(EditDefaultsOnly, Category = "Occlusion")
	float SweepRadius = 40.f;

	/** Object types that can occlude. */
	UPROPERTY(EditDefaultsOnly, Category = "Occlusion")
	TArray<TEnumAsByte<EObjectTypeQuery>> OccluderObjectTypes;

private:
	void CheckOcclusion();
	void ClearAll();

	/** Faded objects from the last check (the IPTFadeable components), so we know what to bring back. */
	TSet<TWeakObjectPtr<UObject>> Faded;
	FTimerHandle CheckTimer;
};
