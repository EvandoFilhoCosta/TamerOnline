// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Combat/PTMoveShapes.h"
#include "GameFramework/Actor.h"
#include "PTTelegraphFx.generated.h"

class UStaticMeshComponent;
struct FStreamableHandle;

/**
 * The mark on the ground of a move that is about to land (Vol. 2 ch. 7.3: "a red mark filling up": it can be dodged).
 * Spawned locally by GameplayCue.Move.Telegraph on every client that sees the caster; it never replicates and decides
 * nothing: the server hits whoever is in the same area when the time is up.
 * Two flat meshes: the outline (the whole area, faint) and the fill (grows from the caster or the center until the
 * hit). Meshes and material are soft paths in UPTCombatSettings (engine shapes and M_PT_Telegraph), loaded on demand;
 * Niagara replaces it with the VFX library.
 */
UCLASS()
class PTGAMEPLAY_API APTTelegraphFx : public AActor
{
	GENERATED_BODY()

public:
	APTTelegraphFx();

	/** Marks Area on the ground (Area.Origin is at ground height) and fills it over Seconds, then goes away. */
	void Play(const FPTMoveArea& InArea, float Seconds);

	/** Where a part of the mark goes for a fill of Alpha (0-1; 1 = the whole area), for the engine's 100 cm shapes (pure). */
	static FTransform GetPartTransform(const FPTMoveArea& Area, float Alpha, float Thickness);

protected:
	UPROPERTY(VisibleAnywhere, Category = "Fx")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Fx")
	TObjectPtr<UStaticMeshComponent> Outline;

	UPROPERTY(VisibleAnywhere, Category = "Fx")
	TObjectPtr<UStaticMeshComponent> Fill;

private:
	void Step();

	FPTMoveArea Area;
	float Duration = 0.f;
	double StartTime = 0.0;
	FTimerHandle Timer;
	TSharedPtr<FStreamableHandle> LoadHandle;
};
