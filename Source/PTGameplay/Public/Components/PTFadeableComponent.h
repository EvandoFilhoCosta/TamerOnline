// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PTFadeable.h"
#include "PTFadeableComponent.generated.h"

class UMaterialInstanceDynamic;

/**
 * Makes its owner fade (dithered) when it blocks the local camera. Add it to props, walls, roofs, trees.
 * The owner's materials must expose the scalar FadeParameterName (M_PT_Fadeable does). Cosmetic and local:
 * it never runs on a dedicated server and never replicates.
 */
UCLASS(ClassGroup = (TamerOnline), meta = (BlueprintSpawnableComponent))
class PTGAMEPLAY_API UPTFadeableComponent : public UActorComponent, public IPTFadeable
{
	GENERATED_BODY()

public:
	UPTFadeableComponent();

	virtual void SetOccluding(bool bOccluding) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Scalar material parameter that drives the dither: 0 = solid, 1 = gone. */
	UPROPERTY(EditDefaultsOnly, Category = "Fade")
	FName FadeParameterName = TEXT("FadeAmount");

	/** How far it fades while occluding (0-1). Below 1, so the shape stays readable. */
	UPROPERTY(EditDefaultsOnly, Category = "Fade", meta = (ClampMin = "0", ClampMax = "1"))
	float MaxFade = 0.8f;

	/** Fade change per second, in and out. */
	UPROPERTY(EditDefaultsOnly, Category = "Fade", meta = (ClampMin = "0.1"))
	float FadeSpeed = 4.f;

	/** Update rate of the fade timer while it is animating. */
	UPROPERTY(EditDefaultsOnly, Category = "Fade", meta = (ClampMin = "1"))
	float FadeUpdateRate = 30.f;

private:
	void EnsureMaterials();
	void StepFade();
	void ApplyFade(float Value);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> FadeMaterials;

	bool bMaterialsCreated = false;
	float CurrentFade = 0.f;
	float TargetFade = 0.f;
	FTimerHandle FadeTimer;
};
