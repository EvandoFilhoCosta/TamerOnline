// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "PTRateLimiter.generated.h"

/** Token bucket limits for one RPC action (ADR-003). Tuned per action in UPTNetSettings (DefaultGame.ini). */
USTRUCT(BlueprintType)
struct PTCORE_API FPTRateLimitRule
{
	GENERATED_BODY()

	/** Calls allowed back to back (bucket size). */
	UPROPERTY(EditAnywhere, Category = "Rate Limit", meta = (ClampMin = "1"))
	int32 Burst = 10;

	/** Calls regained per second once the burst is spent. */
	UPROPERTY(EditAnywhere, Category = "Rate Limit", meta = (ClampMin = "0"))
	float RefillPerSecond = 5.f;
};

/**
 * One token bucket. Starts full, refills lazily on use and never holds more than the rule's Burst.
 * Time is passed in (seconds, monotonic) so it can be tested without a world.
 */
struct PTCORE_API FPTTokenBucket
{
	/** Takes one token if there is one. Time going backwards gives no refill. */
	bool TryConsume(double Now, const FPTRateLimitRule& Rule);

	double GetTokens() const { return Tokens; }

private:
	/** Negative until first use, so a new bucket starts full. */
	double Tokens = -1.0;
	double LastRefillTime = 0.0;
};

/** One bucket per action tag, for one player. */
struct PTCORE_API FPTRateLimiter
{
	bool TryConsume(const FGameplayTag& Action, double Now, const FPTRateLimitRule& Rule);

private:
	TMap<FGameplayTag, FPTTokenBucket> Buckets;
};

/**
 * Why a Server RPC was dropped. Kept apart on purpose (ADR-003): RateLimited is what an honest player does when
 * mashing a key; Invalid (bad index, impossible state, not owned) is what a modified client does. Kick/ban logic (M10)
 * weighs them differently, and RateLimited alone must never lead to a kick.
 */
enum class EPTRpcRejectKind : uint8
{
	RateLimited,
	Invalid,
};

/** Rejection counters for one action. */
struct FPTRpcActionStats
{
	int32 RateLimited = 0;
	int32 Invalid = 0;
};

/**
 * Counts rejections per action and kind, and throttles their logging: the first rejection of a kind logs at once,
 * later ones within the interval are only counted and reported with the next log line.
 */
struct PTCORE_API FPTRpcRejectTracker
{
	/**
	 * Counts one rejection. Returns true if it should be logged now; OutSuppressed is then the number of rejections of
	 * this kind that were not logged since the previous line.
	 */
	bool Record(const FGameplayTag& Action, EPTRpcRejectKind Kind, double Now, double LogInterval, int32& OutSuppressed);

	FPTRpcActionStats GetStats(const FGameplayTag& Action) const;

private:
	struct FLogThrottle
	{
		double LastLogTime = -1.0;
		int32 Suppressed = 0;
	};

	struct FActionRecord
	{
		FPTRpcActionStats Stats;
		FLogThrottle RateLimitedLog;
		FLogThrottle InvalidLog;
	};

	TMap<FGameplayTag, FActionRecord> Records;
};
