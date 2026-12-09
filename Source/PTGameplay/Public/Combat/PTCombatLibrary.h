// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PTCombatLibrary.generated.h"

/**
 * The single queries for combat states (F8, ADR-006). Work on any machine (the tags replicate to everyone) and with a
 * body or a PlayerState. Logout, teleport, the premium shop, mounts, click-to-move and the emote ask here.
 */
UCLASS()
class PTGAMEPLAY_API UPTCombatLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Dealt or took an attack within the last UPTCombatSettings::InCombatDuration seconds. */
	UFUNCTION(BlueprintPure, Category = "TamerOnline|Combat")
	static bool IsInCombat(const AActor* Actor);

	/** A trainer at 0 health waiting to respawn. */
	UFUNCTION(BlueprintPure, Category = "TamerOnline|Combat")
	static bool IsDead(const AActor* Actor);

private:
	static bool HasTag(const AActor* Actor, const struct FGameplayTag& Tag);
};
