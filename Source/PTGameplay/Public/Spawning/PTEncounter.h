// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

class APTCreatureCharacter;
class UPTSpawnTable;

/**
 * One wild creature out of a spawn table, for a field encounter (a fish on the line, a creature falling from a shaken
 * tree; night items 3 and 4). The species and shiny are rolled through UPTRandomSubsystem (logged, F15); the body is
 * the zones' wild creature (UPTCreatureSettings::WildCreatureClass), loaded asynchronously.
 */
namespace PTEncounter
{
	/** Pure: the weights the roll picks from (an entry of weight 0 never comes out of an encounter). */
	PTGAMEPLAY_API TArray<float> Weights(const UPTSpawnTable& Table);

	/** Server: spawns one creature of Table at Location facing Facing; OnDone gets it (null when nothing came). */
	PTGAMEPLAY_API void Spawn(UObject* WorldContext, const TSoftObjectPtr<UPTSpawnTable>& Table, const FVector& Location,
		const FRotator& Facing, FName Reason, TFunction<void(APTCreatureCharacter*)> OnDone);
}
