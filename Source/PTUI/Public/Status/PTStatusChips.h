// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"

class UAbilitySystemComponent;

/** One status chip in the fixed order used by every health display. */
struct PTUI_API FPTStatusChip
{
	FGameplayTag Tag;
	FText Code;
	FLinearColor Color = FLinearColor::White;
	TOptional<int32> SecondsLeft;
};

/** Pure presentation rules for the six replicated Status.* tags. */
namespace PTStatusChips
{
	/** All six chip definitions, in display order, without body state. */
	PTUI_API TArray<FPTStatusChip> Definitions();
	/** The body's owned statuses in display order. Duration is absent when the active effect is not replicated here. */
	PTUI_API TArray<FPTStatusChip> List(const UAbilitySystemComponent& Body);
	/** Whole seconds, rounded up and never zero while a status is present. */
	PTUI_API int32 WholeSeconds(float SecondsLeft);
	/** The localized seconds suffix. */
	PTUI_API FText SecondsText(int32 SecondsLeft);
	/** Code alone when time is unknown, otherwise code and seconds. */
	PTUI_API FText ChipText(const FPTStatusChip& Chip);
}
