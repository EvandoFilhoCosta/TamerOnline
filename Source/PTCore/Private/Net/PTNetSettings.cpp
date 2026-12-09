// Copyright TamerOnline. All Rights Reserved.

#include "Net/PTNetSettings.h"
#include "PTCore.h"

const FPTRateLimitRule& UPTNetSettings::GetRule(const FGameplayTag& Action) const
{
	if (const FPTRateLimitRule* Rule = FindRule(Action))
	{
		return *Rule;
	}

	// A missing rule is a config gap, not an error: warn once per action so it gets a rule of its own.
	static TSet<FGameplayTag> Reported;
	if (!Reported.Contains(Action))
	{
		Reported.Add(Action);
		UE_LOG(LogPTCore, Warning, TEXT("No RPC rate limit rule for %s; using DefaultRule (add it to [/Script/PTCore.PTNetSettings])"), *Action.ToString());
	}
	return DefaultRule;
}
