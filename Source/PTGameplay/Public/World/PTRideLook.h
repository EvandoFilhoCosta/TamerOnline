// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DeveloperSettings.h"
#include "GameFramework/Character.h"
#include "PTRideLook.generated.h"

class UPTCreatureVisualComponent;
struct FStreamableHandle;

/** How a ridden creature is drawn (the owner, 27/10). [/Script/PTGameplay.PTRideLookSettings]. PROVISIONAL numbers. */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "PT Ride Look"))
class PTGAMEPLAY_API UPTRideLookSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** How far under the trainer's hips the seat is (cm, at the body's scale 1): the hips sit this much above the creature's top. */
	UPROPERTY(config, EditAnywhere, Category = "Ride", meta = (ClampMin = "0"))
	float SeatDrop = 85.f;

	/** The share of a ridden creature's height under the water while it carries its trainer (0 = on top, 1 = under). */
	UPROPERTY(config, EditAnywhere, Category = "Ride", meta = (ClampMin = "0", ClampMax = "1"))
	float SurfSink = 0.45f;

	/** The share of the creature's height where the trainer sits (its back, not the top of its head). */
	UPROPERTY(config, EditAnywhere, Category = "Ride", meta = (ClampMin = "0.2", ClampMax = "1"))
	float SeatShare = 0.8f;

	/** How often the look follows the ride state (s; the state replicates, nothing ticks). */
	UPROPERTY(config, EditAnywhere, Category = "Ride", meta = (ClampMin = "0.05"))
	float CheckSeconds = 0.2f;

	/** The trainer's riding pose: an animation named this plus "_" and the skeleton's name, beside its skeleton
	 *  (Tools/unreal/trainer_ride_pose.py). */
	UPROPERTY(config, EditAnywhere, Category = "Ride")
	FName RidePoseName = TEXT("A_PT_RideSit");

};

/** What carries a trainer, as the look draws it. */
enum class EPTRideMode : uint8
{
	None,
	/** On the ground (Net.Action.Mount, a creature with Capability.Ride). */
	Ride,
	/** In the air (the mount also has Capability.Fly). */
	Fly,
	/** On the water (deep water with a creature of Capability.Surf): the creature swims, the trainer sits above it. */
	Surf,
};

namespace PTRideLook
{
	/** Where the creature's feet go, from the trainer's capsule middle (cm): the capsule's bottom, or under the water's
	 *  surface (taken as the swimming capsule's middle) by SurfSink of its height. */
	PTGAMEPLAY_API float CreatureBaseZ(EPTRideMode Mode, float HalfHeight, float CreatureHeight, float SurfSink);
	/** Where the trainer's feet (its mesh's origin) go, from the capsule middle (cm): its hips on the creature's back. */
	PTGAMEPLAY_API float TrainerFeetZ(EPTRideMode Mode, float HalfHeight, float CreatureHeight, float TrainerScale, const UPTRideLookSettings& Settings);
}

/**
 * The creature under a riding, flying or surfing trainer: local and cosmetic on every machine that draws (never on a
 * dedicated server, never replicated), attached to the trainer. A character only so the creature's look and animation
 * work as on any body (UPTCreatureVisualComponent); it never moves by itself: its speed is the trainer's.
 */
UCLASS(NotPlaceable)
class PTGAMEPLAY_API APTRideLook : public ACharacter
{
	GENERATED_BODY()

public:
	APTRideLook(const FObjectInitializer& ObjectInitializer);

	void ShowSpecies(int32 SpeciesId);
	/** The drawn creature's height (cm), or 0 while its look is loading. */
	float GetDrawnHeight() const;

	virtual FVector GetVelocity() const override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Ride")
	TObjectPtr<UPTCreatureVisualComponent> Visual;
};

/**
 * On the trainer, on the machines that draw: follows the replicated ride state (UPTMountComponent, UPTSurfComponent)
 * and draws it. The creature (APTRideLook) under the trainer, the trainer raised onto its back in its riding pose; on
 * the water the creature swims at the surface and the trainer stays dry above it. Timers, no tick.
 */
UCLASS(ClassGroup = (PT), meta = (BlueprintSpawnableComponent))
class PTGAMEPLAY_API UPTRideLookComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPTRideLookComponent();

	EPTRideMode GetShownMode() const { return ShownMode; }
	const APTRideLook* GetLook() const { return Look.Get(); }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void Refresh();
	void Show(EPTRideMode Mode, int32 SpeciesId);
	void Clear();
	void PlacePieces();
	void LoadPose();
	void StopPose();

	EPTRideMode ShownMode = EPTRideMode::None;
	int32 ShownSpecies = 0;
	bool bPlaced = false;
	FVector BaseMeshOffset = FVector::ZeroVector;
	FRotator BaseMeshRotation = FRotator::ZeroRotator;
	bool bHasBaseOffset = false;
	TWeakObjectPtr<APTRideLook> Look;
	/** The body's animation blueprint while the riding pose plays over the whole body. */
	UPROPERTY(Transient)
	TObjectPtr<UClass> RiderAnimClass;
	bool bPosePlaying = false;
	TSharedPtr<FStreamableHandle> PoseHandle;
	FTimerHandle CheckTimer;
};

/**
 * Creatures flying in a ring over a place (the pirate islands' Creature016 and Creature021 instead of the pack's gulls): local
 * and cosmetic, placed by a map script; each bird is an APTRideLook on a turning ring (URotatingMovementComponent), so
 * nothing of ours ticks and nothing replicates. Never on a dedicated server.
 */
UCLASS()
class PTGAMEPLAY_API APTAmbientFlyers : public AActor
{
	GENERATED_BODY()

public:
	APTAmbientFlyers(const FObjectInitializer& ObjectInitializer);

	/** The species flying here, one picked per bird in turn. */
	UPROPERTY(EditAnywhere, Category = "Flyers")
	TArray<int32> SpeciesIds;

	UPROPERTY(EditAnywhere, Category = "Flyers", meta = (ClampMin = "1", ClampMax = "12"))
	int32 Count = 4;

	/** The ring's radius (cm) and how far a bird strays from it, in and out and up and down. */
	UPROPERTY(EditAnywhere, Category = "Flyers", meta = (ClampMin = "100"))
	float Radius = 1500.f;

	UPROPERTY(EditAnywhere, Category = "Flyers", meta = (ClampMin = "0"))
	float Spread = 400.f;

	/** How fast a bird goes round (cm/s). */
	UPROPERTY(EditAnywhere, Category = "Flyers", meta = (ClampMin = "50"))
	float Speed = 600.f;

	virtual FVector GetVelocity() const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Flyers")
	TObjectPtr<class URotatingMovementComponent> Turning;

	TArray<TWeakObjectPtr<APTRideLook>> Birds;
};
