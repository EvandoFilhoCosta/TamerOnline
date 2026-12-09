// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Subsystems/WorldSubsystem.h"
#include "PTSignificance.generated.h"

/**
 * What a wild creature costs where nobody looks (night item 45, docs/budgets.md): measured with 200 wild creatures in
 * L_World01 on 2026-10-20, their movement took 13-19 ms of the game thread and their vital bars 10 ms. PROVISIONAL.
 */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "PT Significance"))
class PTGAMEPLAY_API UPTSignificanceSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** How often the service looks again (s). */
	UPROPERTY(config, EditAnywhere, Category = "Significance", meta = (ClampMin = "0.1"))
	float Interval = 0.5f;

	/** Server: a wild creature farther than this from every player (cm) moves on a slower tick... */
	UPROPERTY(config, EditAnywhere, Category = "Movement", meta = (ClampMin = "0"))
	float FarMovementDistance = 3000.f;

	/** ...of this interval (s). */
	UPROPERTY(config, EditAnywhere, Category = "Movement", meta = (ClampMin = "0"))
	float FarMovementTickInterval = 0.2f;

	/** Client: the vital bars drawn are the nearest MaxVitalBars wild creatures within VitalBarDistance (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Vital bars", meta = (ClampMin = "0"))
	float VitalBarDistance = 2500.f;

	UPROPERTY(config, EditAnywhere, Category = "Vital bars", meta = (ClampMin = "0"))
	int32 MaxVitalBars = 24;
};

namespace PTSignificance
{
	/**
	 * Which of these distances keep their vital bar (pure; PT.Gameplay.World.Significance): the nearest Max within
	 * MaxDistance, in the order given.
	 */
	PTGAMEPLAY_API TArray<bool> PickNearest(TConstArrayView<float> Distances, int32 Max, float MaxDistance);
	/** The movement tick of a creature that far from the nearest player (pure): 0 (every frame) near, else Far. */
	PTGAMEPLAY_API float MovementInterval(float NearestPlayerDistance, float FarDistance, float FarInterval);
}

/**
 * Looks at the wild creatures every Interval (a timer, no tick): on the server a creature far from every player moves
 * on a slower tick; on a machine that draws, only the nearest few show their vital bar. A partner, a trainer's team
 * body and a fainted body are left as they are.
 */
UCLASS()
class PTGAMEPLAY_API UPTSignificanceSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

private:
	void Refresh();

	FTimerHandle Timer;
};
