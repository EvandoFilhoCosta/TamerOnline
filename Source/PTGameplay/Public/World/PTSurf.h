// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DeveloperSettings.h"
#include "GameFramework/PhysicsVolume.h"
#include "PTSurf.generated.h"

class ACharacter;

/** Surf (night item 1, docs/gdd/capacidades.md). [/Script/PTGameplay.PTSurfSettings]. PROVISIONAL numbers. */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "PT Surf"))
class PTGAMEPLAY_API UPTSurfSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** How fast a trainer goes on the water with a creature that has Surf (cm/s). */
	UPROPERTY(config, EditAnywhere, Category = "Surf", meta = (ClampMin = "50"))
	float SurfSpeed = 520.f;

	/** How often the trainer's last dry place is written down (s): where one without Surf is sent back. */
	UPROPERTY(config, EditAnywhere, Category = "Surf", meta = (ClampMin = "0.05"))
	float DryCheckSeconds = 0.25f;
};

/** What the server does when a trainer's body goes into deep water (pure; PT.Gameplay.World.Surf). */
enum class EPTSurfAnswer : uint8
{
	/** Not in deep water: walking, wading in the shallows. */
	Walk,
	/** Deep water and a creature of the team may Surf here. */
	Surf,
	/** Deep water and no Surf (or the zone forbids it): back to the last dry place. */
	TurnBack,
};

namespace PTSurf
{
	PTGAMEPLAY_API EPTSurfAnswer Decide(bool bInDeepWater, bool bCanSurf);
}

/**
 * The map's water (L_World01: one per water surface, its top on the surface). A water physics volume: the character
 * movement swims once the body's middle is under the top, so the shallows are walked and only deep water asks for Surf.
 */
UCLASS()
class PTGAMEPLAY_API APTWaterVolume : public APhysicsVolume
{
	GENERATED_BODY()

public:
	APTWaterVolume(const FObjectInitializer& ObjectInitializer);
};

/**
 * Server, on the trainer: when its body starts swimming (deep water) it asks the capability question (a creature of
 * the team with Capability.Surf, the zone's rules); with it the trainer surfs at SurfSpeed and the partner goes back to
 * its ball, without it the trainer is put back at the last dry place and told why. Timers and the movement mode event,
 * no tick.
 */
UCLASS(ClassGroup = (PT), meta = (BlueprintSpawnableComponent))
class PTGAMEPLAY_API UPTSurfComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPTSurfComponent();

	bool IsSurfing() const { return bSurfing; }
	/** The species carrying the trainer on the water (0 = not surfing), on every machine: what UPTRideLookComponent draws. */
	int32 GetSurfSpecies() const { return SurfSpeciesId; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleMovementModeChanged(ACharacter* Character, EMovementMode PreviousMovementMode, uint8 PreviousCustomMode);
	void NoteDryPlace();
	/** The species of the team's creature that may carry the trainer on the water here, or 0. */
	int32 FindSurfSpecies() const;

	FVector LastDry = FVector::ZeroVector;
	bool bHasDry = false;
	bool bSurfing = false;
	FTimerHandle DryTimer;

	UPROPERTY(Replicated)
	int32 SurfSpeciesId = 0;
};
