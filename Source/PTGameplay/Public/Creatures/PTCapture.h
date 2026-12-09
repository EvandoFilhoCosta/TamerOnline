// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Creatures/PTCreatureInstance.h"
#include "Subsystems/WorldSubsystem.h"
#include "PTCapture.generated.h"

class APlayerController;
class APTCreatureCharacter;
class APTPlayerController;
class UPTCreatureSettings;
class UPTSpeciesData;

/** How a capture request ended (server). Only this enum and the species id go back to the player. */
UENUM()
enum class EPTCaptureResult : uint8
{
	/** Server only: the ball was consumed and thrown; the end comes when the sequence finishes. */
	Ok,
	/** The creature is the player's: it joined the team. */
	Captured,
	/** The team was full: it went to the creature depot. */
	CapturedToDepot,
	/** The ball broke: the creature got away and the body is removed (one chance, captura.md 8). */
	Failed,
	NoBall,
	/** No fainted wild body in reach (or it is gone). */
	NoBody,
	/** Somebody else owns the defeat and the owner's time has not passed. */
	NotYours,
	TooFar,
	/** Another capture of this body is running. */
	Busy,
	OnCooldown,
	/** The team and the creature depot are both full: nothing is thrown. */
	NoRoom,
	/** The species can't be caught at all (species data: not capturable, boss only, or no catch rate). Nothing is thrown. */
	NotCapturable,
	/** Something stands between the trainer and the body (the owner, 18/10: the ball needs a clear way). */
	NotInSight,
	/** The body is on another level (on top of a cliff, below it): go down or up to it first (the owner, 18/10). */
	OtherLevel,
	/** Server only: a request an honest client never sends (a living creature, a partner, an item that is no ball). */
	Invalid,
};

/** What the capture chance is made of (Vol. 2 ch. 11.2). */
struct FPTCaptureOdds
{
	/** UPTSpeciesData::CatchRate (0-1). */
	float SpeciesRate = 0.f;
	/** FPTItemDefinition::BallMultiplier. */
	float BallMultiplier = 1.f;
	bool bShiny = false;
	/** The body's Health / MaxHealth: 0 on a fainted body (the only thing a ball can be thrown at today). */
	float HealthFraction = 0.f;
	/** The body fainted with a status effect on it. */
	bool bHasStatus = false;
};

/** The facts of one capture request, gathered by the server from its own state. */
struct FPTCaptureRequest
{
	double SecondsSinceLastThrow = 1000.0;
	float Cooldown = 0.f;
	bool bBodyExists = false;
	/** A wild creature that has fainted. */
	bool bWildBody = false;
	bool bBeingCaptured = false;
	/** The owner's time: the owner of the defeat, or anyone once it has passed. */
	bool bOpenToPlayer = false;
	float Distance = 0.f;
	float Range = 0.f;
	/** How far above or below the trainer the body lies, and how much is still the same level (cm). */
	float HeightDelta = 0.f;
	float MaxHeightDelta = 0.f;
	/** Nothing blocks the way from the trainer to the body. */
	bool bInSight = true;
	/** The item exists, is with the player (bag or backpack) and is a ball. */
	bool bHasBall = false;
	/** The team or the creature depot has a free place. */
	bool bHasRoom = false;
	/** The body's species can be caught (UPTSpeciesData::CanBeCaught). */
	bool bCapturable = true;
};

namespace PTCapture
{
	/**
	 * Which kind of ball a throw uses (pure): the selected kind while the player still has one of it, else the first
	 * kind owned (lowest item id), else 0. OwnedKinds: the ball item ids the player carries, in ascending order.
	 */
	PTGAMEPLAY_API int32 PickBallKind(TConstArrayView<int32> OwnedKinds, int32 Selected);

	/** The kind after Current in OwnedKinds, wrapping (pure); the first one when Current isn't owned; 0 with none. */
	PTGAMEPLAY_API int32 NextBallKind(TConstArrayView<int32> OwnedKinds, int32 Current);

	/**
	 * The chance of one throw (pure; Vol. 2 ch. 11.2): species rate x ball x variant x trainer bonus, times the health
	 * and status modifiers, clamped to CaptureMinChance..CaptureMaxChance. Every number is data (UPTCreatureSettings).
	 */
	PTGAMEPLAY_API float Chance(const FPTCaptureOdds& Odds, const UPTCreatureSettings& Settings);

	/** The server's checks, cheapest first (pure). Ok = throw the ball. */
	PTGAMEPLAY_API EPTCaptureResult Check(const FPTCaptureRequest& Request);

	/**
	 * Who may capture a fainted body (pure; Vol. 2 ch. 10.1): its owner at once; everybody once OpenTime has
	 * passed; a body nobody owns (world damage only) is open to all.
	 */
	PTGAMEPLAY_API bool IsBodyOpenTo(bool bHasOwner, bool bIsOwner, double Now, double OpenTime);

	/** The tier a draw of Value in [0, 1) picks among the tier weights (pure); Regular if no weight is above 0. */
	PTGAMEPLAY_API EPTPotentialTier PickPotential(TConstArrayView<float> Weights, float Value);

	/** How long the throw takes on every machine: the flight, the absorb, then Shakes shakes (pure). */
	PTGAMEPLAY_API float SequenceSeconds(int32 Shakes, const UPTCreatureSettings& Settings);

	/**
	 * The record of a creature that was just caught: a new InstanceId, the rolled potential, the species' starting
	 * moves, full vitals, Origin Capture, the ball and the time. Shiny stays shiny.
	 */
	PTGAMEPLAY_API FPTCreatureInstance MakeRecord(const UPTSpeciesData& Species, TConstArrayView<EPTPotentialTier> Potential, int32 BallItemId, bool bShiny, const FDateTime& Now);
}

/**
 * Capture (M4, Vol. 2 ch. 11; server only). A ball is thrown at a **fainted wild body**, never at a standing creature:
 * the server checks the request, consumes the ball and decides at once (one roll through UPTRandomSubsystem: logged,
 * F15); the clients only play the sequence (GameplayCue.Capture.Throw: the ball flies, absorbs, shakes, then closes or
 * breaks). When the sequence ends the creature becomes a new FPTCreatureInstance in the team (or the creature depot if
 * the team is full) and the body is removed; on a failure the ball is gone and the body stays for another try.
 * One capture per body at a time.
 */
UCLASS()
class PTGAMEPLAY_API UPTCaptureSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UPTCaptureSubsystem* Get(const UObject* WorldContext);

	/**
	 * Server: Player throws the ball BallInstanceId at Body. Ok = thrown (the end goes to the player through
	 * APTPlayerController::ClientCaptureResult); anything else = nothing was consumed.
	 */
	EPTCaptureResult TryCapture(APTPlayerController& Player, APTCreatureCharacter* Body, const FGuid& BallInstanceId);

	/** Staff (PTForceCapture): 0 = roll as usual, 1 = this player's throws always succeed, 2 = always fail. */
	void SetForcedResult(const APlayerController& Player, int32 Forced);

	/** Captures that succeeded in this world (the battery reads it). */
	int32 GetCapturedCount() const { return CapturedCount; }

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void Finish(TWeakObjectPtr<APTPlayerController> Player, TWeakObjectPtr<APTCreatureCharacter> Body, const UPTSpeciesData* Species, int32 BallItemId, bool bShiny, bool bSuccess);

	TMap<TWeakObjectPtr<const APlayerController>, double> LastThrow;
	TMap<TWeakObjectPtr<const APlayerController>, int32> ForcedResults;
	int32 CapturedCount = 0;
};
