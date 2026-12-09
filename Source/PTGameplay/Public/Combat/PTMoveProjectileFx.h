// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PTMoveProjectileFx.generated.h"

class UStaticMeshComponent;

/**
 * The cosmetic ball of a projectile move (M2 S6, Vol. 2 ch. 3.4): spawned locally by GameplayCue.Move.Projectile on
 * every client that sees the creature, it flies to the target and disappears. It never replicates and never hits
 * anything: the server decides the hit on its own clock. The mesh and material are set in the Blueprint shell
 * (BP_PT_MoveProjectile); the VFX library (Niagara) replaces it later.
 */
UCLASS()
class PTGAMEPLAY_API APTMoveProjectileFx : public AActor
{
	GENERATED_BODY()

public:
	APTMoveProjectileFx();

	/** Flies from the current location to Target in Seconds, then destroys itself. */
	void Fly(const FVector& Target, float Seconds);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fx")
	TObjectPtr<UStaticMeshComponent> Mesh;

private:
	void Step();

	FVector From = FVector::ZeroVector;
	FVector To = FVector::ZeroVector;
	double StartTime = 0.0;
	float Duration = 0.f;
	FTimerHandle Timer;
};
