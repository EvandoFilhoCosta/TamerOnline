// Copyright TamerOnline. All Rights Reserved.

#include "Net/PTRateLimiter.h"

bool FPTTokenBucket::TryConsume(double Now, const FPTRateLimitRule& Rule)
{
	const double Capacity = FMath::Max(Rule.Burst, 1);

	if (Tokens < 0.0)
	{
		Tokens = Capacity;
		LastRefillTime = Now;
	}
	else if (Now > LastRefillTime)
	{
		Tokens += (Now - LastRefillTime) * FMath::Max(Rule.RefillPerSecond, 0.f);
		LastRefillTime = Now;
	}

	// Also applies when the rule shrank since the last call (config reload).
	Tokens = FMath::Min(Tokens, Capacity);

	if (Tokens >= 1.0)
	{
		Tokens -= 1.0;
		return true;
	}
	return false;
}

bool FPTRateLimiter::TryConsume(const FGameplayTag& Action, double Now, const FPTRateLimitRule& Rule)
{
	return Buckets.FindOrAdd(Action).TryConsume(Now, Rule);
}

bool FPTRpcRejectTracker::Record(const FGameplayTag& Action, EPTRpcRejectKind Kind, double Now, double LogInterval, int32& OutSuppressed)
{
	FActionRecord& Record = Records.FindOrAdd(Action);
	FLogThrottle* Throttle = nullptr;
	switch (Kind)
	{
	case EPTRpcRejectKind::RateLimited: ++Record.Stats.RateLimited; Throttle = &Record.RateLimitedLog; break;
	case EPTRpcRejectKind::Invalid:     ++Record.Stats.Invalid;     Throttle = &Record.InvalidLog; break;
	}
	check(Throttle);

	const bool bFirst = Throttle->LastLogTime < 0.0;
	if (bFirst || Now - Throttle->LastLogTime >= LogInterval)
	{
		OutSuppressed = Throttle->Suppressed;
		Throttle->Suppressed = 0;
		Throttle->LastLogTime = Now;
		return true;
	}

	++Throttle->Suppressed;
	OutSuppressed = 0;
	return false;
}

FPTRpcActionStats FPTRpcRejectTracker::GetStats(const FGameplayTag& Action) const
{
	const FActionRecord* Record = Records.Find(Action);
	return Record ? Record->Stats : FPTRpcActionStats();
}
