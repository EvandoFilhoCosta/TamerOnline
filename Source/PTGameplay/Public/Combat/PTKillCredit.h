// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PTKillCredit.generated.h"

class APlayerState;
struct FPTDamagedEvent;

/**
 * Who hurt one body, and how much (foundation F10; pure, PT.Gameplay.Combat.KillCredit). Damage is recorded per side
 * (a player: its trainer and its creatures count together) and per group (a party, M8: GroupId, 0 = none).
 */
struct PTGAMEPLAY_API FPTContributionLedger
{
	struct FEntry
	{
		TWeakObjectPtr<const UObject> Side;
		int32 GroupId = 0;
		float Damage = 0.f;
		/** When this side first hurt the body: the tie-break (who came first). */
		double FirstHitTime = 0.0;
	};

	TArray<FEntry> Entries;

	void Add(const UObject* Side, int32 GroupId, float Damage, double Time);
	float GetDamage(const UObject* Side) const;
	/** The damage of everyone in a group; a side without a group counts alone. */
	float GetShare(const FEntry& Entry) const;
	float GetTotal() const;
	bool HasContributed(const UObject* Side) const { return GetDamage(Side) > 0.f; }

	/**
	 * The owner of the kill (Vol. 2 ch. 10.1): the side whose group did the most damage, and inside that group the
	 * side that did the most. Ties go to who hit first. Null if nobody still valid contributed.
	 */
	const UObject* GetOwner() const;

	/** Same group as the owner (or the owner itself): they share the loot window when parties exist (M8). */
	bool IsOwnerOrGroup(const UObject* Side) const;
};

/**
 * Kill credit for every body in the world (foundation F10, server only): listens to the Damaged event (it is never
 * called by the damage code, CLAUDE.md) and keeps one ledger per victim. Loot, capture priority and quest credit ask it
 * who owns a defeated body. World damage (no attacker) and wild attackers (no side) are not recorded.
 */
UCLASS()
class PTGAMEPLAY_API UPTKillCreditSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UPTKillCreditSubsystem* Get(const UObject* WorldContext);

	/** The player who owns Victim's defeat (the top contributor), or null (world damage only, or nobody left). */
	APlayerState* GetOwner(const AActor* Victim) const;

	const FPTContributionLedger* FindLedger(const AActor* Victim) const;

	/** The body healed (a wild creature back home) or is gone: its credit starts again from zero. */
	void Forget(const AActor* Victim);

	/** Server: records a hit. Public for the tests; in game the Damaged event calls it. */
	void Record(const AActor* Victim, const AActor* Attacker, float Damage);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

private:
	void HandleDamaged(const FPTDamagedEvent& Event);

	TMap<TWeakObjectPtr<const AActor>, FPTContributionLedger> Ledgers;
	FDelegateHandle DamagedHandle;
};
