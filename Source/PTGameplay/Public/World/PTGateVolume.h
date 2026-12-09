// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PTGateVolume.generated.h"

class UBoxComponent;

/**
 * A way out that only lets through a trainer who has a creature (2026-10-13: the gate of the village before the first
 * creature; a trainer never fights, so without one the route is no place to be). Server only: a trainer with no
 * creature that walks into the box is put back at ReturnOffset and told why (EPTPartnerNotice::NeedPartnerFirst).
 * Putting the body back is a correction, like a respawn, not movement. A static map actor: nothing replicates.
 */
UCLASS()
class PTGAMEPLAY_API APTGateVolume : public AActor
{
	GENERATED_BODY()

public:
	APTGateVolume();

	/** The rule (pure; PT.Gameplay.Creature.Starter): only who owns no creature at all is turned back. */
	static bool ShouldTurnBack(int32 OwnedCreatures) { return OwnedCreatures <= 0; }

	void SetBoxExtent(const FVector& Extent);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gate")
	TObjectPtr<UBoxComponent> Box;

	/** Where a turned-back trainer is put, from this actor (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gate", meta = (MakeEditWidget))
	FVector ReturnOffset = FVector(-300.f, 0.f, 0.f);

private:
	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
		const FHitResult& SweepResult);
};
