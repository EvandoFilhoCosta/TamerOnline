// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Combat/PTMoveShapes.h"
#include "PTGA_Move.generated.h"

class UPTMoveData;

/** Why a move can't be used now (server; the controller turns it into a rejection, the move bar greys it). */
enum class EPTMoveCheck : uint8
{
	Ok,
	NoPartner,
	PartnerFainted,
	NoMoveInSlot,
	NoTarget,
	TargetFainted,
	CannotHurtTarget,
	NotEnoughMana,
	CoolingDown,
};

/** What one hit of a move did. */
enum class EPTMoveHit : uint8
{
	/** No hit happened: the target fainted or left, the hostility rule refused it, or the user's move failed. */
	Nothing,
	/** The accuracy roll failed ("Miss"). */
	Missed,
	Landed,
};

namespace PTMoves
{
	/** How charged a move held for Held seconds is (0..1); a move with no charge time is never charged. */
	PTGAMEPLAY_API float ChargeFraction(float Held, float ChargeSeconds);
	/** The power of a move charged to Charge (0..1) with ChargePowerBonus at full charge. */
	PTGAMEPLAY_API float ChargedPower(float Power, float Charge, float ChargePowerBonus);
	/** The checks before a move is used (pure; PT.Gameplay.Move.UseChecks). */
	PTGAMEPLAY_API EPTMoveCheck CheckUse(bool bHasPartner, bool bPartnerFainted, bool bHasMove, bool bHasTarget,
		bool bTargetFainted, bool bCanHurtTarget, float Mana, float ManaCost, bool bCoolingDown);

	PTGAMEPLAY_API const TCHAR* LexToString(EPTMoveCheck Check);

	/**
	 * The ability class for a move: its AbilityTemplate; else by shape (Cone, Line: beam, Area, Self); else, for a
	 * single target, melee up to MeleeRangeMax and projectile beyond.
	 */
	PTGAMEPLAY_API TSubclassOf<UGameplayAbility> GetAbilityClass(const UPTMoveData& Move);
}

/**
 * A creature's move as a GAS ability (M2 S6, ADR-016). Server only (no client prediction, M2 decision 4). The spec's
 * source object is the UPTMoveData; its InputID is the equipped slot (0-5). Activated with a gameplay event whose
 * Target is the selected target.
 * - Cost: UPTGE_MoveCost (the move's ManaCost). Cooldown: UPTGE_MoveCooldown granting Cooldown.Move.Slot<N>.
 * - The clip plays on clients through GameplayCue.Move.Use; damage only through PTCombat::MakeAttackSpec (ADR-006).
 * Subclasses decide when the hit lands: melee after an impact delay, projectile after its flight.
 */
UCLASS(Abstract)
class PTGAMEPLAY_API UPTGA_Move : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UPTGA_Move();

	virtual bool CheckCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayTagContainer* OptionalRelevantTags) const override;
	virtual void ApplyCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const override;
	virtual bool CheckCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayTagContainer* OptionalRelevantTags) const override;
	virtual void ApplyCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	/** The move and slot of a granted spec. */
	static const UPTMoveData* GetMoveOf(const FGameplayAbilitySpec& Spec);

protected:
	/** Starts the move toward Target; call LandHit when it lands, then EndAbility. */
	virtual void Launch(AActor* Target) PURE_VIRTUAL(UPTGA_Move::Launch, );

	/** The hit: an attack spec from this creature on Target, if Target is still alive. */
	EPTMoveHit LandHit(AActor* Target);

	/** How charged this use is (0..1): the trigger's EventMagnitude, worked out by the server (PTMoves::ChargeFraction). */
	float Charge = 0.f;

	/** A move that missed gives part of its cooldown back (UPTMoveData::MissCooldownRefund; Vol. 2 ch. 7.3). */
	void RefundCooldownOnMiss();

	const UPTMoveData* GetMove() const;

	/** The move's numbers for the creature that uses it (its upgrades, M4); the plain data for any other body. */
	struct FPTMoveStats GetStats(const UPTMoveData& Move, const FGameplayAbilityActorInfo* ActorInfo) const;
	void Finish(bool bCancelled = false);

	const UPTMoveData* FindMove(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, int32& OutSlot) const;

	/** Waits Seconds, then lands the hit on PendingTarget and ends (melee impact, projectile flight). */
	void HitAfter(AActor* Target, float Seconds);

	UFUNCTION()
	void OnImpact();

	TWeakObjectPtr<AActor> PendingTarget;
};

/** A melee move: the hit lands UPTCreatureSettings::MeleeImpactDelay into the clip. */
UCLASS()
class PTGAMEPLAY_API UPTGA_MoveMelee : public UPTGA_Move
{
	GENERATED_BODY()

protected:
	virtual void Launch(AActor* Target) override;
};

/**
 * A projectile move: the hit lands after distance / ProjectileSpeed. No projectile actor travels on the network (Vol. 2
 * ch. 3.4): clients draw the family's local cosmetic effect from GameplayCue.Move.Use.
 */
UCLASS()
class PTGAMEPLAY_API UPTGA_MoveProjectile : public UPTGA_Move
{
	GENERATED_BODY()

protected:
	virtual void Launch(AActor* Target) override;
};

/**
 * A move with an area (Vol. 2 ch. 7.1): a cone, a beam (line) or a circle, frozen when it is cast. The area is marked
 * on the ground for the move's TelegraphSeconds (GameplayCue.Move.Telegraph, cosmetic); when the time is up the server
 * hits every body standing in it that the caster may target and damage (PTMoveShapes::CollectVictims), each with its
 * own accuracy roll. Stepping out of the mark dodges it.
 */
UCLASS()
class PTGAMEPLAY_API UPTGA_MoveShaped : public UPTGA_Move
{
	GENERATED_BODY()

protected:
	virtual void Launch(AActor* Target) override;

	UFUNCTION()
	void OnAreaImpact();

	FPTMoveArea PendingArea;
};

/** GA_Move_Cone (Flamethrower, Water Gun): everything in an angle in front of the creature. */
UCLASS()
class PTGAMEPLAY_API UPTGA_MoveCone : public UPTGA_MoveShaped
{
	GENERATED_BODY()
};

/** GA_Move_Beam (Solar Beam, Hyper Beam): everything on a line from the creature, usually after a charge. */
UCLASS()
class PTGAMEPLAY_API UPTGA_MoveBeam : public UPTGA_MoveShaped
{
	GENERATED_BODY()
};

/** GA_Move_Area (Earthquake, Surf): everything in a circle on the target, or around the creature. */
UCLASS()
class PTGAMEPLAY_API UPTGA_MoveArea : public UPTGA_MoveShaped
{
	GENERATED_BODY()
};

/** GA_Move_Self (Rest, Protect): no target; today it restores a fraction of the user's Health (SelfHealFraction). */
UCLASS()
class PTGAMEPLAY_API UPTGA_MoveSelf : public UPTGA_Move
{
	GENERATED_BODY()

protected:
	virtual void Launch(AActor* Target) override;

	UFUNCTION()
	void OnSelfImpact();
};
