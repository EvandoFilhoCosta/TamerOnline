// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PTClickMarker.generated.h"

class UStaticMeshComponent;

/**
 * Placeholder marker at the click-to-move destination. Local and cosmetic only: spawned by the owning client's
 * UPTClickToMoveComponent, never replicated. The mesh is set in the Blueprint shell (BP_ClickMarker).
 */
UCLASS()
class PTGAMEPLAY_API APTClickMarker : public AActor
{
	GENERATED_BODY()

public:
	APTClickMarker();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Marker")
	TObjectPtr<UStaticMeshComponent> Mesh;
};
