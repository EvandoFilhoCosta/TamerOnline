// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameFramework/Actor.h"
#include "Interaction/PTInteractionHandler.h"
#include "PTFishing.generated.h"

class APlayerController;
class UPTInteractableComponent;
class UPTSpawnTable;
class UStaticMesh;
class UStaticMeshComponent;

/** Fishing (night item 3, docs/gdd/capacidades.md). [/Script/PTGameplay.PTFishingSettings]. PROVISIONAL numbers. */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "PT Fishing"))
class PTGAMEPLAY_API UPTFishingSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** The rod (items.csv): a character fishes only with one in the bag. */
	UPROPERTY(config, EditAnywhere, Category = "Fishing", meta = (ClampMin = "1"))
	int32 RodItemId = 41;

	/** The wait before the bite, rolled on the server between these (ms). */
	UPROPERTY(config, EditAnywhere, Category = "Fishing", meta = (ClampMin = "0"))
	int32 BiteMinMs = 2000;

	UPROPERTY(config, EditAnywhere, Category = "Fishing", meta = (ClampMin = "0"))
	int32 BiteMaxMs = 6000;

	/** How long the bite lasts: the press must come inside it (s). */
	UPROPERTY(config, EditAnywhere, Category = "Fishing", meta = (ClampMin = "0.2"))
	float ReactSeconds = 1.2f;

	/** Added to ReactSeconds for the press's trip to the server (s). */
	UPROPERTY(config, EditAnywhere, Category = "Fishing", meta = (ClampMin = "0"))
	float LatencyGraceSeconds = 0.35f;

	/** How far from the spot (on the water) the trainer may stand (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Fishing", meta = (ClampMin = "100"))
	float Range = 350.f;
};

/** What a press on the spot is during a session (pure; PT.Gameplay.World.Fishing). */
enum class EPTFishPress : uint8
{
	/** Before the bite: the fish is scared away. */
	TooEarly,
	/** Inside the bite: caught. */
	Caught,
	/** After it: gone. */
	TooLate,
};

namespace PTFishing
{
	/** BiteAt < 0 = no bite yet. Times in seconds of the server's clock. */
	PTGAMEPLAY_API EPTFishPress Judge(double Now, double BiteAt, float WindowSeconds);
}

/**
 * A place on the water where one fishes (night item 3). Interact with the rod in the bag casts the line; after a
 * random wait (the server's, logged) the float dips and the player has ReactSeconds to press Interact again: a
 * creature of the spot's table comes out on the shore (LandOffset), wild, to fight and catch as any other. Too early or
 * too late and it gets away. One player at a time per spot. Every step is told (ClientPartnerNotice), never a Reject.
 */
UCLASS()
class PTGAMEPLAY_API APTFishingSpot : public AActor, public IPTInteractionHandler
{
	GENERATED_BODY()

public:
	APTFishingSpot();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// IPTInteractionHandler
	virtual EPTInteractionOutcome ServerInteract(APlayerController& Player, UPTInteractableComponent& Interactable) override;
	virtual FText GetResultMessage(const UPTInteractableComponent& Interactable, EPTInteractionOutcome Outcome) const override;

	/** 0 nobody fishes, 1 the line waits, 2 a bite. */
	uint8 GetLineState() const { return LineState; }
	FVector GetLandPoint() const { return GetActorTransform().TransformPosition(LandOffset); }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fishing")
	TObjectPtr<UStaticMeshComponent> Marker;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fishing")
	TObjectPtr<UStaticMeshComponent> Float;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fishing")
	TObjectPtr<UPTInteractableComponent> Interactable;

	/** What bites here (spawn_tables.csv). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fishing")
	TSoftObjectPtr<UPTSpawnTable> Table;

	/** Where a caught creature comes out, on land (relative to the spot). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fishing", meta = (MakeEditWidget))
	FVector LandOffset = FVector(250.f, 0.f, 0.f);

	/** The look of the spot (reeds and pads); none = a flat engine disc. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fishing")
	TObjectPtr<UStaticMesh> MarkerMesh;

	/** The float that shows the line (none = a small engine sphere). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fishing")
	TObjectPtr<UStaticMesh> FloatMesh;

private:
	UFUNCTION()
	void OnRep_LineState();
	void SetLineState(uint8 NewState);
	void Bite();
	void EndSession(uint8 Notice);

	UPROPERTY(ReplicatedUsing = OnRep_LineState)
	uint8 LineState = 0;

	TWeakObjectPtr<APlayerController> Fisher;
	double BiteAt = -1.0;
	FTimerHandle BiteTimer;
	FTimerHandle GoneTimer;
};
