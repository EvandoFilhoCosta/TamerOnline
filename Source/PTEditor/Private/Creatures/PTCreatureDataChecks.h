// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

class UPTMoveData;
class UPTSpeciesData;

/** Which assets hold each id (from the Asset Registry, or built by hand in tests). */
struct FPTCreatureIdIndex
{
	TMultiMap<int32, FSoftObjectPath> Species;
	TMultiMap<int32, FSoftObjectPath> Moves;

	/** Reads the searchable SpeciesId / MoveId tags of every species and move asset (loads nothing). */
	static FPTCreatureIdIndex FromAssetRegistry();
};

/**
 * The checks that need more than one asset (ADR-012): unique ids, moves and evolutions that exist, names in the string
 * table. Per-asset checks live in each class's IsDataValid. Used by UPTCreatureDataValidator and the tests.
 */
namespace PTCreatureDataChecks
{
	TArray<FText> CheckSpecies(const UPTSpeciesData& Species, const FPTCreatureIdIndex& Index);
	TArray<FText> CheckMove(const UPTMoveData& Move, const FPTCreatureIdIndex& Index);

	/** True if the PTCreatures string table has this key. */
	bool HasNameKey(const FString& Key);
}
