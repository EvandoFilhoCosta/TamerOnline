// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Net/PTRateLimiter.h"
#include "PTServerRpcGuardComponent.generated.h"

/**
 * Server-side gate for one player's RPCs (ADR-003). Lives on the player controller; server only, not replicated.
 *
 * Every Server RPC implementation starts with CheckRateLimit(its Net.Action.* tag), then runs its own checks
 * (distance, state, cooldown, ownership) and calls Reject() for any that fail. A rejected call is dropped and logged;
 * the client is never disconnected from here (no WithValidation). Rate-limited and invalid calls are counted apart.
 */
UCLASS(ClassGroup = (TamerOnline))
class PTCORE_API UPTServerRpcGuardComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPTServerRpcGuardComponent();

	/** Takes one token for Action. False (counted and logged as RateLimited) if the player is over the limit. */
	bool CheckRateLimit(const FGameplayTag& Action);

	/** Records a call that failed validation (counted and logged as Invalid). The caller then drops it. */
	void Reject(const FGameplayTag& Action, const TCHAR* Reason);

	FPTRpcActionStats GetStats(const FGameplayTag& Action) const { return Rejections.GetStats(Action); }

private:
	bool IsServer() const;
	double GetNow() const;
	FString DescribePlayer() const;
	void LogRejection(const FGameplayTag& Action, EPTRpcRejectKind Kind, const TCHAR* Reason);

	FPTRateLimiter RateLimiter;
	FPTRpcRejectTracker Rejections;
};
