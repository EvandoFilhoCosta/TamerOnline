// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PTSelectionRing.generated.h"

class UStaticMeshComponent;

/**
 * The ring on the ground under the selected target (Vol. 2 ch. 2: a ring and not a post-process outline, which costs
 * an extra pass on mobile). Local and cosmetic only: spawned by the owning client's UPTTargetSelectionComponent, never
 * replicated. Mesh and material are set in the Blueprint shell (BP_SelectionRing).
 */
UCLASS()
class PTGAMEPLAY_API APTSelectionRing : public AActor
{
	GENERATED_BODY()

public:
	APTSelectionRing();

	/** Follows Target at its feet, sized to its capsule; null hides the ring. */
	void ShowOn(AActor* Target);

	/**
	 * The mark of "my creature is attacking this one by itself" (2026-10-11): while engaged the ring beats (its size
	 * goes up and down, on a timer: no tick). Local, like the ring itself.
	 */
	void SetEngaged(bool bInEngaged);

	/** Another look for the same ring (the focus ring, the ally ring). */
	void SetRingMaterial(class UMaterialInterface* Material);
	bool IsEngaged() const { return bEngaged; }

	/** The ring's size factor at Time seconds of a beat (pure): 1 at rest, up to 1 + Amplitude. */
	static float PulseScale(float Time, float BeatsPerSecond, float Amplitude);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ring")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** The ring's diameter as a multiple of the target's capsule diameter. */
	UPROPERTY(EditDefaultsOnly, Category = "Ring", meta = (ClampMin = "0.1"))
	float SizeFactor = 1.6f;

	/** The mesh's own diameter at scale 1 (cm; the engine plane is 100). */
	UPROPERTY(EditDefaultsOnly, Category = "Ring", meta = (ClampMin = "1"))
	float MeshDiameter = 100.f;

	/** The beat of an engaged ring: how many per second and how much bigger at its peak (0.2 = 20 %). */
	UPROPERTY(EditDefaultsOnly, Category = "Ring", meta = (ClampMin = "0"))
	float EngagedBeatsPerSecond = 1.6f;

	UPROPERTY(EditDefaultsOnly, Category = "Ring", meta = (ClampMin = "0"))
	float EngagedAmplitude = 0.22f;

private:
	void Beat();
	bool bEngaged = false;
	float BaseScale = 1.f;
	double EngagedSince = 0.0;
	FTimerHandle BeatTimer;
};
