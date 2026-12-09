// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameFramework/Actor.h"
#include "Interaction/PTInteractionHandler.h"
#include "PTHeadbutt.generated.h"

class APlayerController;
class UPTInteractableComponent;
class UPTSpawnTable;
class UStaticMesh;
class UStaticMeshComponent;

/** Headbutt trees (night item 4). [/Script/PTGameplay.PTHeadbuttSettings]. PROVISIONAL numbers. */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "PT Headbutt"))
class PTGAMEPLAY_API UPTHeadbuttSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** The chance (0-1) that a shake brings a creature down (rolled on the server, logged). */
	UPROPERTY(config, EditAnywhere, Category = "Headbutt", meta = (ClampMin = "0", ClampMax = "1"))
	float EncounterChance = 0.6f;

	/** After a shake the tree rests this long for everyone (s). */
	UPROPERTY(config, EditAnywhere, Category = "Headbutt", meta = (ClampMin = "1"))
	float RestSeconds = 45.f;

	/** How far from the trunk a fallen creature lands (cm). */
	UPROPERTY(config, EditAnywhere, Category = "Headbutt", meta = (ClampMin = "50"))
	float FallDistance = 220.f;
};

/** What a shake request gets (pure; PT.Gameplay.World.Headbutt). */
enum class EPTHeadbuttCheck : uint8
{
	/** The tree rests after a shake. */
	Resting,
	/** No creature of the team can Headbutt (or the zone forbids it). */
	NeedCapability,
	/** Shaken. */
	Shake,
};

namespace PTHeadbutt
{
	PTGAMEPLAY_API EPTHeadbuttCheck Decide(bool bResting, bool bCapabilityAllowed);
}

/**
 * A tree that a creature with Capability.Headbutt shakes (night item 4): the one capability question, then the tree
 * shakes for everyone and, by chance, a wild creature of its table falls beside it. Then it rests. Replicated, always
 * relevant (few, and everyone sees it shake).
 */
UCLASS()
class PTGAMEPLAY_API APTHeadbuttTree : public AActor, public IPTInteractionHandler
{
	GENERATED_BODY()

public:
	APTHeadbuttTree();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// IPTInteractionHandler
	virtual EPTInteractionOutcome ServerInteract(APlayerController& Player, UPTInteractableComponent& Interactable) override;
	virtual bool IsInteractableFor(const APlayerController& Player, const UPTInteractableComponent& Interactable) const override;
	virtual FText GetResultMessage(const UPTInteractableComponent& Interactable, EPTInteractionOutcome Outcome) const override;

	bool IsResting() const { return bResting; }
	int32 GetShakeCount() const { return ShakeCount; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Headbutt")
	TObjectPtr<UStaticMeshComponent> Tree;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Headbutt")
	TObjectPtr<UPTInteractableComponent> Interactable;

	/** What lives in it (spawn_tables.csv). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Headbutt")
	TSoftObjectPtr<UPTSpawnTable> Table;

	/** Its look; none = an engine cone on a trunk-coloured cylinder's place. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Headbutt")
	TObjectPtr<UStaticMesh> TreeMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Headbutt", meta = (ClampMin = "0.05"))
	float TreeScale = 1.f;

private:
	UFUNCTION()
	void OnRep_ShakeCount();
	void ShakeStep();

	/** Bumped once per shake: every machine plays the shake when it changes. */
	UPROPERTY(ReplicatedUsing = OnRep_ShakeCount)
	int32 ShakeCount = 0;

	UPROPERTY(Replicated)
	bool bResting = false;

	FTimerHandle RestTimer;
	FTimerHandle ShakeTimer;
	int32 ShakeFrame = 0;
	FRotator TreeRotation = FRotator::ZeroRotator;
};
