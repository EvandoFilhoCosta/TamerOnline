// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "Creatures/PTCreatureTypes.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "PTMoveData.generated.h"

class UGameplayAbility;

/**
 * One move (Vol. 2 ch. 4.2, ADR-012). Generated from Tools/unreal/data/moves.csv by Tools/unreal/m2s2_creature_data.py.
 * A few ability templates (Melee, Projectile, Cone...; M2 S6 and M4) run every move, configured by this data.
 */
UCLASS(BlueprintType)
class PTGAMEPLAY_API UPTMoveData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	static const FPrimaryAssetType PrimaryAssetType;

	/** Stable forever, never reused (a retired id stays in moves.csv with retired=1). Searchable. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, AssetRegistrySearchable, Category = "Identity")
	int32 MoveId = 0;

	/** The name key: the display name is PTCreatures "Move.<Key>". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	FName Key;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity", meta = (Categories = "Type"))
	FGameplayTag Type;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	EPTMoveCategory Category = EPTMoveCategory::Physical;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	EPTMoveShape Shape = EPTMoveShape::Single;

	/** Damage formula power (combate.md §1). 0 for status moves. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Numbers", meta = (ClampMin = "0"))
	float Power = 0.f;

	/** Paid with the creature's own MP (combate.md §7). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Numbers", meta = (ClampMin = "0"))
	float ManaCost = 0.f;

	/** Seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Numbers", meta = (ClampMin = "0"))
	float Cooldown = 0.f;

	/** cm, measured from the creature. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Numbers", meta = (ClampMin = "0"))
	float Range = 0.f;

	/** Which body animation the move plays: PhysicalMove or SpecialMove. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentation")
	EPTCreatureAnimSlot AnimSlot = EPTCreatureAnimSlot::PhysicalMove;

	/** The anatomy-specific attack family (ClawSwipe, BreathStream...); none keeps the broad AnimSlot fallback. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentation")
	FName AnimFamily;

	/** The move's own effect (efeitos-golpes.md: a line of UPTMoveVfxSettings::Looks, shared by moves alike); none draws
	 * the family's effect. Cosmetic only. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentation")
	FName VfxLook;

	/** M4: the status a hit of this move may cause (Status.Burn...; none = no status), and with what chance (0-1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Numbers", meta = (Categories = "Status"))
	FGameplayTag OnHitStatus;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Numbers", meta = (ClampMin = "0", ClampMax = "1"))
	float OnHitStatusChance = 0.f;

	/** Cone: the full angle (degrees). Line: the width (cm). Area: the radius (cm). Unused for Single and Self. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape", meta = (ClampMin = "0"))
	float ShapeSize = 0.f;

	/** A shaped move is marked on the ground for this long before it lands (s; Vol. 2 ch. 7.3). 0 = no mark. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape", meta = (ClampMin = "0"))
	float TelegraphSeconds = 0.f;

	/** A move held to charge (moves.csv charge_seconds; 0 = it fires on the press): full charge after this long (s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Charge", meta = (ClampMin = "0"))
	float ChargeSeconds = 0.f;

	/** Extra power at full charge (charge_bonus; 1 = twice as strong), in proportion to the time held. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Charge", meta = (ClampMin = "0"))
	float ChargePowerBonus = 0.f;

	/**
	 * The creature stands still while it uses this move (moves.csv cast_standing; night item 37): UPTCombatSettings::
	 * StandingCastHoldSeconds. Every other move is used walking (the legs keep the walk, the upper body plays it).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Numbers")
	bool bCastStanding = false;

	/** A move that misses gives this fraction of its cooldown back (0-1; Vol. 2 ch. 7.3). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Numbers", meta = (ClampMin = "0", ClampMax = "1"))
	float MissCooldownRefund = 0.f;

	/** A Self move restores this fraction of its user's MaxHealth (0 = none). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Numbers", meta = (ClampMin = "0", ClampMax = "1"))
	float SelfHealFraction = 0.f;

	/**
	 * A Self move multiplies this attribute of its user by SelfBuffMultiplier for SelfBuffSeconds (a buff; a shield is
	 * Defense). Invalid or 0 seconds = none. One of UPTGE_MoveBuff::GetBuffableAttributes.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Numbers")
	FGameplayAttribute SelfBuffAttribute;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Numbers", meta = (ClampMin = "0"))
	float SelfBuffMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Numbers", meta = (ClampMin = "0"))
	float SelfBuffSeconds = 0.f;

	/**
	 * A hit that lands multiplies this attribute of its target by TargetDebuffMultiplier (below 1) for
	 * TargetDebuffSeconds (Growl, Leer). Invalid or 0 seconds = none.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Numbers")
	FGameplayAttribute TargetDebuffAttribute;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Numbers", meta = (ClampMin = "0"))
	float TargetDebuffMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Numbers", meta = (ClampMin = "0"))
	float TargetDebuffSeconds = 0.f;

	/** The ability template that runs it (M2 S6). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Execution")
	TSoftClassPtr<UGameplayAbility> AbilityTemplate;

	/** The cosmetic cue played on every client (reserved: VFX, M2 S6). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentation", meta = (Categories = "GameplayCue"))
	FGameplayTag CueTag;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

	FText GetDisplayName() const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
