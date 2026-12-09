// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "Net/PTRateLimiter.h"
#include "PTNetSettings.generated.h"

/**
 * Server-side limits for player RPCs (ADR-003). Values live in DefaultGame.ini [/Script/PTCore.PTNetSettings].
 * Every action has a Net.Action.* tag; an action without its own rule uses DefaultRule.
 */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "TamerOnline Networking"))
class PTCORE_API UPTNetSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Used by any action that has no entry in ActionRules. */
	UPROPERTY(config, EditAnywhere, Category = "RPC Rate Limits")
	FPTRateLimitRule DefaultRule;

	/** Per-action limits, keyed by the action's Net.Action.* tag. */
	UPROPERTY(config, EditAnywhere, Category = "RPC Rate Limits", meta = (Categories = "Net.Action"))
	TMap<FGameplayTag, FPTRateLimitRule> ActionRules;

	/** Rejections of the same action and kind are logged at most once per interval (s); the rest are counted. */
	UPROPERTY(config, EditAnywhere, Category = "RPC Rate Limits", meta = (ClampMin = "0"))
	float ViolationLogInterval = 1.f;

	/** The rule for Action, or DefaultRule (logged once per action) if it has none. */
	const FPTRateLimitRule& GetRule(const FGameplayTag& Action) const;

	/** Action's own entry in ActionRules, or null. Does not log. */
	const FPTRateLimitRule* FindRule(const FGameplayTag& Action) const { return ActionRules.Find(Action); }
};
