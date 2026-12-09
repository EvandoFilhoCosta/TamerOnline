// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "PTBiomeMood.generated.h"

class ADirectionalLight;
class AExponentialHeightFog;
class APostProcessVolume;
class ASkyLight;
class UBoxComponent;
struct FStreamableHandle;

/**
 * The look of a place (ADR-025 §10, docs/gdd/arte.md §12): each biome has its own mood and **there is no day and night
 * cycle**. Lighting is not realistic: a forest is bright daytime with strong contrast, snow is overcast and cold, the
 * Ghost island is dark. Everything is a number here, so a new place is a new asset, not code.
 */
USTRUCT(BlueprintType)
struct PTGAMEPLAY_API FPTMoodValues
{
	GENERATED_BODY()

	/** The sun: color, strength (lux) and where it comes from (pitch down, yaw). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sun")
	FLinearColor SunColor = FLinearColor(1.f, 0.94f, 0.86f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sun", meta = (ClampMin = "0"))
	float SunIntensity = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sun", meta = (ClampMin = "-89", ClampMax = "-5"))
	float SunPitch = -55.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sun")
	float SunYaw = -35.f;

	/** The fill in the shade (the sky light): raise it and the shadows open up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sky")
	FLinearColor SkyColor = FLinearColor(0.82f, 0.88f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sky", meta = (ClampMin = "0"))
	float SkyIntensity = 1.f;

	/** Height fog: what gives a place its air (0 density = none). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fog")
	FLinearColor FogColor = FLinearColor(0.45f, 0.55f, 0.7f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fog", meta = (ClampMin = "0", ClampMax = "0.2"))
	float FogDensity = 0.f;

	/** Grading: exposure compensation (stops), saturation and contrast (1 = unchanged), and a tint on the whole image. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grade")
	float ExposureCompensation = -2.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grade", meta = (ClampMin = "0", ClampMax = "2"))
	float Saturation = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grade", meta = (ClampMin = "0", ClampMax = "2"))
	float Contrast = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grade")
	FLinearColor Tint = FLinearColor::White;
};

/** One place's mood. */
UCLASS(BlueprintType)
class PTGAMEPLAY_API UPTBiomeMood : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mood")
	FPTMoodValues Values;

	/** How long the world takes to turn into this mood when the player walks in (s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mood", meta = (ClampMin = "0"))
	float BlendSeconds = 2.f;
};

/**
 * A box of the map with a mood. The local player's body decides: inside several boxes the highest Priority wins; in
 * none, the map's own lighting stays. Placed in the map; nothing replicates (each client lights its own screen).
 */
UCLASS()
class PTGAMEPLAY_API APTMoodVolume : public AActor
{
	GENERATED_BODY()

public:
	APTMoodVolume();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mood")
	TSoftObjectPtr<UPTBiomeMood> Mood;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mood")
	int32 Priority = 0;

	/** Covers the whole map (its box is ignored): the map's default mood. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mood")
	bool bWholeMap = false;

	bool Contains(const FVector& Point) const;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mood")
	TObjectPtr<UBoxComponent> Box;
};

namespace PTMood
{
	/** Every number between A and B (pure). The sun's yaw takes the short way round. */
	PTGAMEPLAY_API FPTMoodValues Lerp(const FPTMoodValues& A, const FPTMoodValues& B, float Alpha);

	/** One candidate of Pick: is the point inside, and its priority. */
	struct FRegion
	{
		bool bInside = false;
		int32 Priority = 0;
	};

	/** The index of the region the point is in with the highest priority (ties: the first), or INDEX_NONE (pure). */
	PTGAMEPLAY_API int32 Pick(TConstArrayView<FRegion> Regions);
}

/**
 * Turns the map's sun, sky light, height fog and grading into the mood of the place the local player stands in
 * (clients only; cosmetic). It finds the map's own actors (the first directional light, sky light and height fog, and
 * the unbound post-process volume), remembers how the map was lit, and blends on a timer (no tick) whenever the
 * player's body changes region.
 */
UCLASS()
class PTGAMEPLAY_API UPTMoodSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** The mood on screen now (for tests and screenshots). */
	const FPTMoodValues& GetCurrent() const { return Current; }
	const UPTBiomeMood* GetTargetMood() const { return TargetMood.Get(); }

protected:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

private:
	void FindSceneActors();
	void CheckRegion();
	void StepBlend();
	void Apply(const FPTMoodValues& Values);
	FPTMoodValues ReadScene() const;

	TWeakObjectPtr<ADirectionalLight> Sun;
	TWeakObjectPtr<ASkyLight> Sky;
	TWeakObjectPtr<AExponentialHeightFog> Fog;
	TWeakObjectPtr<APostProcessVolume> Grade;
	TArray<TWeakObjectPtr<APTMoodVolume>> Volumes;

	/** How the map was lit before any mood (the look outside every volume). */
	FPTMoodValues MapDefault;
	FPTMoodValues Current;
	FPTMoodValues BlendFrom;
	FPTMoodValues BlendTo;
	TWeakObjectPtr<const UPTBiomeMood> TargetMood;
	TWeakObjectPtr<const APTMoodVolume> TargetVolume;
	bool bHasTarget = false;
	double BlendStart = 0.0;
	float BlendSeconds = 0.f;
	FTimerHandle RegionTimer;
	FTimerHandle BlendTimer;
	TSharedPtr<FStreamableHandle> MoodHandle;
};
