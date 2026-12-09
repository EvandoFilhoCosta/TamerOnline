// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DeveloperSettings.h"
#include "PTMount.generated.h"

class ACharacter;
struct FPTZoneRules;

/** Riding and flying (night item 2, docs/gdd/capacidades.md). [/Script/PTGameplay.PTMountSettings]. PROVISIONAL numbers. */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "PT Mount"))
class PTGAMEPLAY_API UPTMountSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** How high a flying trainer keeps above the ground or the water's surface (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Fly", meta = (ClampMin = "100"))
	float FlyHeight = 350.f;

	/** Above FlyHeight plus this the server lands the trainer (cm): a client never flies higher than the rule. */
	UPROPERTY(config, EditAnywhere, Category = "Fly", meta = (ClampMin = "50"))
	float FlyHeightTolerance = 250.f;

	/** A flyer's speed against the species' ride_speed. */
	UPROPERTY(config, EditAnywhere, Category = "Fly", meta = (ClampMin = "0.1"))
	float FlySpeedFactor = 1.2f;

	/** How hard the flyer climbs or sinks towards FlyHeight (movement input per metre of difference, up to 1). */
	UPROPERTY(config, EditAnywhere, Category = "Fly", meta = (ClampMin = "0.1"))
	float LiftPerMetre = 1.f;
};

/** What a mount request gets (pure; PT.Gameplay.World.Mount). */
enum class EPTMountCheck : uint8
{
	/** Rides (on the ground). */
	Ride,
	/** Rides a creature that also flies, where flying is allowed. */
	Fly,
	/** The trainer is fighting, fainted or in the water: told, nothing changes. */
	Busy,
	/** No creature of the team carries a trainer (Capability.Ride) at the trainer's level. */
	NoCreature,
	/** The zone forbids riding here. */
	ForbiddenHere,
};

namespace PTMount
{
	/** bCanRide / bCanFly: the capability answers (a creature that has it and the zone's word) already asked. */
	PTGAMEPLAY_API EPTMountCheck Decide(bool bBusy, bool bHasRideCreature, bool bRideAllowedHere, bool bCanFly);
	/** The walk speed scale that makes a trainer of MoveSpeed go at RideSpeed (1 when either is unknown). */
	PTGAMEPLAY_API float SpeedScale(float RideSpeed, float MoveSpeed);
	/** The vertical movement input that brings a flyer at Z towards Wanted (-1 to 1). */
	PTGAMEPLAY_API float Lift(float Z, float Wanted, float LiftPerMetre);
}

/** What a trainer rides: replicated to everyone (the look will follow it), applied on the server and the owner. */
USTRUCT()
struct FPTMountState
{
	GENERATED_BODY()

	/** 0 = on foot. */
	UPROPERTY()
	int32 SpeciesId = 0;

	UPROPERTY()
	bool bFlying = false;

	UPROPERTY()
	float Speed = 0.f;
};

/**
 * On the trainer: Net.Action.Mount toggles riding the team's creature that carries a trainer (Capability.Ride, the one
 * capability question). A creature that also has Capability.Fly (and a zone that allows it) flies at FlyHeight over the
 * ground and the water. The walking partner goes back to its ball; deep water, a fight or a faint end the ride. Ticks
 * only while flying (the owner holds the height; the server keeps it within the rule).
 */
UCLASS(ClassGroup = (PT), meta = (BlueprintSpawnableComponent))
class PTGAMEPLAY_API UPTMountComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPTMountComponent();

	bool IsMounted() const { return State.SpeciesId != 0; }
	bool IsFlying() const { return State.bFlying; }
	int32 GetMountSpecies() const { return State.SpeciesId; }

	/** Server: mounts or dismounts; the answer for the player (EPTMountCheck). */
	EPTMountCheck ServerToggle();
	/** Server: back on foot (a fight, a faint, deep water). */
	void ServerDismount();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void OnRep_State();
	UFUNCTION()
	void HandleMovementModeChanged(ACharacter* Character, EMovementMode PreviousMovementMode, uint8 PreviousCustomMode);

	/** Speed and movement mode from State, on the server and the owning client alike (prediction needs both). */
	void Apply();
	/** The height a flyer here should keep: the ground or a water surface under it, plus FlyHeight. */
	float WantedFlyZ() const;

	UPROPERTY(ReplicatedUsing = OnRep_State)
	FPTMountState State;
};
