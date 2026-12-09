// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffectExecutionCalculation.h"
#include "PTDamageExecution.generated.h"

/**
 * Resolves one attack on the server (ADR-006), in this order:
 *  1. UPTHostility::CanDamage(attacker, victim) — always; the attacker is the effect causer (none = the world);
 *  2. a dead victim takes nothing;
 *  3. accuracy vs evasion, then power x attack/defense x type chart x same-type bonus x crit x variance
 *     (PTDamageMath, server-seeded stream, rolls logged at Verbose);
 *  4. a hit outputs IncomingDamage (the vital set applies it and calls PTCombat::ResolveHit);
 *     a miss or an immune victim outputs nothing and calls PTCombat::ResolveMiss here.
 */
UCLASS()
class PTGAMEPLAY_API UPTDamageExecution : public UGameplayEffectExecutionCalculation
{
	GENERATED_BODY()

public:
	UPTDamageExecution();

	virtual void Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams,
		FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const override;
};
