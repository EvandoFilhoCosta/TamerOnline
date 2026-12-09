// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PTBuildingActors.generated.h"

class UStaticMeshComponent;

/**
 * A door of a building that stands in the open world (the user's rule of 2026-10-18, mundo.md): one walks in and out,
 * nothing teleports. The door is only what is seen: it never blocks (the opening in the wall is always open to the
 * movement and to the navmesh) and it swings open on each machine while a character is near. Not replicated, no tick.
 */
UCLASS()
class PTGAMEPLAY_API APTAutoDoor : public AActor
{
	GENERATED_BODY()

public:
	APTAutoDoor();

	/** Pure: open while the nearest character is within OpenDistance (0 = always closed). */
	static bool ShouldOpen(float NearestDistance, float OpenDistance);

	bool IsOpen() const { return bOpen; }
	UStaticMeshComponent* GetPanel() const { return Panel; }

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** The leaf: hinged on the actor's origin, it spans Width along +X when closed. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door")
	TObjectPtr<UStaticMeshComponent> Panel;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door", meta = (ClampMin = "10"))
	float Width = 140.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door", meta = (ClampMin = "10"))
	float Height = 200.f;

	/** How near a character opens it (cm, from the middle of the doorway). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door", meta = (ClampMin = "0"))
	float OpenDistance = 280.f;

	/** How far the leaf swings (degrees). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door")
	float OpenYaw = -100.f;

private:
	void Check();
	void Apply();

	bool bOpen = false;
	FTimerHandle Timer;
};

/**
 * The roof of a building one can walk into: it is hidden on a machine while that machine's player stands inside the
 * building, so the camera from above sees the room. Not replicated, no tick.
 */
UCLASS()
class PTGAMEPLAY_API APTRoofActor : public AActor
{
	GENERATED_BODY()

public:
	APTRoofActor();

	/** Pure: is Point inside the footprint (Center plus or minus Extent, on the ground plane)? */
	static bool IsInside(const FVector& Point, const FVector& Center, const FVector2D& Extent);

	UStaticMeshComponent* GetMesh() const { return Mesh; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Roof")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** Half the building's footprint (cm), around the actor's place. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Roof")
	FVector2D InsideExtent = FVector2D(400.0, 300.0);

private:
	void Check();

	FTimerHandle Timer;
};
