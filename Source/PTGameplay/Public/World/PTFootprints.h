// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DeveloperSettings.h"
#include "PTFootprints.generated.h"

class UMaterialInterface;
class UDecalComponent;

/** Footprints on soft ground (ADR-035, the owner's walk of 2026-10-20: the sand keeps the steps). PROVISIONAL numbers. */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "PT Footprints"))
class PTGAMEPLAY_API UPTFootprintSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Words of a ground material's name that keep a print ("Sand": MI_W01_Sand, MI_PT_Starter_Sand). */
	UPROPERTY(config, EditAnywhere, Category = "Footprints")
	TArray<FString> SoftSurfaces;

	/** The print (a deferred decal material) and its size on the ground (cm, length x width). */
	UPROPERTY(config, EditAnywhere, Category = "Footprints")
	TSoftObjectPtr<UMaterialInterface> DecalMaterial;

	UPROPERTY(config, EditAnywhere, Category = "Footprints")
	FVector2D PrintSize = FVector2D(26.f, 14.f);

	/** A print every this many cm walked, this many seconds it stays (it fades at the end), and at most this many per body. */
	UPROPERTY(config, EditAnywhere, Category = "Footprints", meta = (ClampMin = "10"))
	float StepDistance = 60.f;

	UPROPERTY(config, EditAnywhere, Category = "Footprints", meta = (ClampMin = "0.5"))
	float LifeSeconds = 9.f;

	UPROPERTY(config, EditAnywhere, Category = "Footprints", meta = (ClampMin = "1"))
	int32 MaxPrintsPerBody = 24;

	/** How often a body looks at its feet (s). */
	UPROPERTY(config, EditAnywhere, Category = "Footprints", meta = (ClampMin = "0.02"))
	float CheckSeconds = 0.1f;
};

namespace PTFootprints
{
	/** Is it time for the next print (pure; PT.Gameplay.World.Footprints)? Walked far enough on soft ground, moving. */
	PTGAMEPLAY_API bool ShouldPrint(float DistanceSinceLast, float StepDistance, bool bSoftGround, bool bMovingOnGround);
	/** Which side the next print goes (alternating feet) and how far from the middle (cm). */
	PTGAMEPLAY_API float SideOffset(int32 PrintIndex, float Width);
}

/**
 * Leaves prints where its body walks on soft ground (sand): local only, on every machine that draws (never on a
 * dedicated server), a timer and no tick. A print is a decal that fades away after LifeSeconds.
 */
UCLASS(ClassGroup = (PT), meta = (BlueprintSpawnableComponent))
class PTGAMEPLAY_API UPTFootprintComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPTFootprintComponent();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void Check();

	FTimerHandle Timer;
	FVector LastPrint = FVector::ZeroVector;
	bool bHasLast = false;
	int32 Printed = 0;
	TArray<TWeakObjectPtr<UDecalComponent>> Prints;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> Material;
};
