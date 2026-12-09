// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

class AActor;

/**
 * Net relevancy is measured from the viewer's body, not its camera (ADR-010, docs/gdd/rede.md §3).
 * The top-down camera sits 13-19 m from the trainer, and the engine measures relevancy from the camera
 * (FNetViewer -> APlayerController::GetPlayerViewPoint). Every distance-culled replicated actor feeds this location
 * to Super::IsNetRelevantFor instead of the camera's; GetPlayerViewPoint itself is left alone, because it also feeds
 * streaming sources, eyes view point and audio.
 */
namespace PTNetRelevancy
{
	/**
	 * Where relevancy is measured from: the viewer controller's pawn, else the connection's view target, else the
	 * engine's view point (the camera). Arguments are the ones IsNetRelevantFor receives.
	 */
	PTCORE_API FVector GetViewerLocation(const AActor* RealViewer, const AActor* ViewTarget, const FVector& ViewPoint);
}
