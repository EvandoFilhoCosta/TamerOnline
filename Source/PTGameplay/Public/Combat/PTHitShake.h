// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraShakeBase.h"
#include "PTHitShake.generated.h"

class AActor;

/**
 * The short camera shake of a hit (Vol. 2 ch. 7.3, with the white flash): cosmetic and local. It plays on the machine
 * of a player whose own partner was hit, or whose selected target was hit. Nothing replicates: the client reacts to
 * the Health it already receives. The numbers are in UPTCombatSettings (HitShake*); bHitShake turns it off (the
 * options menu will own that switch).
 */
namespace PTHitShake
{
	/**
	 * The camera-local offset (cm) of the shake at Elapsed seconds (pure): a wave on the screen plane that dies out
	 * linearly. Zero before 0, at Duration and after, and never longer than Amplitude.
	 */
	PTGAMEPLAY_API FVector ComputeOffset(float Elapsed, float Duration, float Amplitude, float Frequency);

	/** Client: Victim just lost Health. Shakes the local player's camera if the hit concerns that player. */
	PTGAMEPLAY_API void NotifyHit(const AActor& Victim);
}

/** The shake's pattern: PTHitShake::ComputeOffset over UPTCombatSettings::HitShakeSeconds. */
UCLASS()
class UPTHitShakePattern : public UCameraShakePattern
{
	GENERATED_BODY()

private:
	virtual void GetShakePatternInfoImpl(FCameraShakeInfo& OutInfo) const override;
	virtual void StartShakePatternImpl(const FCameraShakePatternStartParams& Params) override;
	virtual void UpdateShakePatternImpl(const FCameraShakePatternUpdateParams& Params, FCameraShakePatternUpdateResult& OutResult) override;
	virtual bool IsFinishedImpl() const override;

	float Elapsed = 0.f;
};

/** One instance per camera: a new hit restarts it instead of stacking. */
UCLASS()
class PTGAMEPLAY_API UPTHitCameraShake : public UCameraShakeBase
{
	GENERATED_BODY()

public:
	UPTHitCameraShake(const FObjectInitializer& ObjectInitializer);
};
