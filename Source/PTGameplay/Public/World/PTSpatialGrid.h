// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Subsystems/WorldSubsystem.h"
#include "PTSpatialGrid.generated.h"

class APTCharacterBase;

/** The bodies' grid (night item 21, Vol. 2 ch. 13). [/Script/PTGameplay.PTSpatialGridSettings]. PROVISIONAL numbers. */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "PT Spatial Grid"))
class PTGAMEPLAY_API UPTSpatialGridSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** A cell's side (cm): about the reach of the widest move. */
	UPROPERTY(config, EditAnywhere, Category = "Grid", meta = (ClampMin = "100"))
	float CellSize = 1000.f;

	/** A query older than this rebuilds the grid first (s): bodies move, nothing ticks. */
	UPROPERTY(config, EditAnywhere, Category = "Grid", meta = (ClampMin = "0"))
	float MaxAgeSeconds = 0.1f;

	/** Added to every query's radius (cm): a body's width and how far it moved since the last build. */
	UPROPERTY(config, EditAnywhere, Category = "Grid", meta = (ClampMin = "0"))
	float QueryPadding = 250.f;
};

/** A uniform grid on the ground plane (pure; PT.Gameplay.World.SpatialGrid): items by cell, asked by circle. */
class PTGAMEPLAY_API FPTSpatialGrid
{
public:
	explicit FPTSpatialGrid(float InCellSize = 1000.f) : CellSize(FMath::Max(InCellSize, 1.f)) {}

	void Reset() { Cells.Reset(); }
	void Add(int32 Item, const FVector& Location);
	/** Every item of the cells the circle touches (a superset: the caller checks the exact shape). */
	void Query(const FVector& Center, float Radius, TArray<int32>& Out) const;
	int32 NumCells() const { return Cells.Num(); }

	static FIntPoint CellOf(const FVector& Location, float CellSize);

private:
	float CellSize;
	TMap<FIntPoint, TArray<int32>> Cells;
};

/**
 * Every APTCharacterBase of the world on a grid (they register at BeginPlay). Queries rebuild it when it is older than
 * MaxAgeSeconds, so it costs nothing while nobody asks. Used where a move looks for its victims.
 */
UCLASS()
class PTGAMEPLAY_API UPTBodyGridSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UPTBodyGridSubsystem* Get(const UObject* WorldContext);

	void Register(APTCharacterBase* Body);
	void Unregister(APTCharacterBase* Body);
	/** The bodies near Center (within Radius plus QueryPadding, by cell). */
	void Query(const FVector& Center, float Radius, TArray<APTCharacterBase*>& Out);

	int32 NumBodies() const { return Bodies.Num(); }

private:
	void Rebuild();

	TArray<TWeakObjectPtr<APTCharacterBase>> Bodies;
	FPTSpatialGrid Grid;
	double BuiltAt = -1.0;
	bool bDirty = true;
};
