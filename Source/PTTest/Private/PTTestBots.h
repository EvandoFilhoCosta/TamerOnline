// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Net/PTRateLimiter.h"

class APTPlayerController;
class APTPlayerState;
class APTTrainerCharacter;
class UAbilitySystemComponent;
class UPTInteractableComponent;
class UWorld;
struct FGameplayAttribute;
struct FPTAppearance;

/** World queries shared by the server and the bots. Bots are found by player name (PTBot1..3, set by the server). */
namespace PTTestBots
{
	FString BotName(int32 Bot);

	/** The bot's PlayerState as this machine sees it, or null. */
	APTPlayerState* FindState(const UWorld* World, int32 Bot);

	/** The bot's body as this machine sees it (null while it isn't relevant or between death and respawn). */
	APTTrainerCharacter* FindBody(const UWorld* World, int32 Bot);

	/** An attribute of the bot's ability system (on its PlayerState), or -1 without one. */
	float GetAttribute(const APTPlayerState* State, const FGameplayAttribute& Attribute);

	/** The replicated appearance of a body (its appearance component), or null. */
	const FPTAppearance* GetBodyAppearance(const APTTrainerCharacter* Body);

	/** The interactable on the map actor with this editor label (uncooked runs), or null. */
	UPTInteractableComponent* FindInteractable(const UWorld* World, const FString& Label);

	/** Server: the rate-limit and rejection counters of one player's action. */
	FPTRpcActionStats GetStats(const APTPlayerController* Controller, const FGameplayTag& Action);

	/** "Body=40 Skin=3 Worn=[4] ..." for failure messages. */
	FString Describe(const FPTAppearance& Appearance);
}
