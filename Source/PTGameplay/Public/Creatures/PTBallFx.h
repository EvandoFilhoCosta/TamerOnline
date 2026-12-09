// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PTBallFx.generated.h"

class UMaterialInterface;
class UStaticMeshComponent;
struct FStreamableHandle;

namespace PTBallFx
{
	/** A point of the throw: straight from From to To, lifted by a parabola that peaks Height above at the middle (pure). */
	PTGAMEPLAY_API FVector ArcPoint(const FVector& From, const FVector& To, float Height, float Alpha);

	/** 0 at both ends, 1 in the middle: the open pulse, the flash and the beam grow and shrink with it (pure). */
	PTGAMEPLAY_API float Pulse(float Alpha);
}

/**
 * The cosmetic ball of a release or a recall (Vol. 2 ch. 6.1; the user's night block 7): spawned locally by
 * GameplayCue.Partner.Release / Recall on every client that sees the trainer. It never replicates and decides nothing:
 * the server already released or recalled the creature.
 * - Release: the ball flies in an arc from the trainer's hand to the creature's spot, opens (a pulse) and a flash grows
 *   and fades where the creature appears.
 * - Recall: a beam from the creature's spot back to the ball in the trainer's hand, then both fade.
 * The meshes and materials are set in the Blueprint shell (BP_PT_BallFx: engine shapes). On a machine with the local
 * placeholders (UPTLocalCreatureVisuals::BallMesh, never committed) the ball takes that mesh. Niagara replaces the
 * flash and the beam with the VFX library (M4).
 */
UCLASS()
class PTGAMEPLAY_API APTBallFx : public AActor
{
	GENERATED_BODY()

public:
	APTBallFx();

	/** Creature = the center of the creature's body, HalfHeight its capsule half height (the ball lands at its feet). */
	void PlayRelease(const FVector& Hand, const FVector& Creature, float HalfHeight);
	void PlayRecall(const FVector& Hand, const FVector& Creature, float HalfHeight);
	/**
	 * A capture (GameplayCue.Capture.Throw, Vol. 2 ch. 11.1): the ball flies to the fainted body, a glow shrinks into it,
	 * it shakes Shakes times, then the result shows as a light on the ball (the user's answer of 2026-10-08, instead of
	 * three dots): **green** and the ball stays (bCaught), **red** and the ball breaks. Provisional until the VFX library.
	 */
	void PlayCapture(const FVector& Hand, const FVector& Creature, float HalfHeight, int32 Shakes, bool bCaught);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fx")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fx")
	TObjectPtr<UStaticMeshComponent> Ball;

	/** A glowing sphere that grows and fades where the creature appears. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fx")
	TObjectPtr<UStaticMeshComponent> Flash;

	/** A glowing cylinder (its length along Z) stretched from the creature to the ball on a recall. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fx")
	TObjectPtr<UStaticMeshComponent> Beam;

	/** The flash's material when a capture succeeded (green) and when the ball broke (red). Set in the Blueprint shell. */
	UPROPERTY(EditDefaultsOnly, Category = "Fx")
	TObjectPtr<UMaterialInterface> CaughtGlowMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "Fx")
	TObjectPtr<UMaterialInterface> BrokeGlowMaterial;

private:
	void Begin(bool bInRelease, const FVector& InHand, const FVector& InCreature, float InHalfHeight);
	void Step();
	void UseLocalBall();

	bool bRelease = true;
	bool bCapture = false;
	int32 CaptureShakes = 0;
	bool bCaptureCaught = false;
	bool bResultShown = false;
	FVector Hand = FVector::ZeroVector;
	FVector Creature = FVector::ZeroVector;
	float HalfHeight = 0.f;
	FVector BallBaseScale = FVector::OneVector;
	double StartTime = 0.0;
	FTimerHandle Timer;
	TSharedPtr<FStreamableHandle> BallHandle;
};
