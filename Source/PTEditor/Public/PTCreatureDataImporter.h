// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PTCreatureDataImporter.generated.h"

/**
 * Builds the creature data assets from the spreadsheets (ADR-012, Vol. 2 ch. 4.5): the CSVs are the source, the assets
 * are generated. Called by Tools/unreal/m2s2_creature_data.py (editor or headless -run=pythonscript).
 *
 * Creates or updates, under /Game/TamerOnline/Data/Creatures:
 * - Archetypes/DA_PT_Archetype_<Key>: one per archetype named in species.csv (created empty; their clips are not data
 *   from the CSV and are never overwritten);
 * - Moves/DA_PT_Move_<Key> from moves.csv (retired rows are skipped, their ids stay reserved);
 * - Species/DA_PT_Species_<Key> from species.csv and species_moves.csv.
 * The visual fields of a species are never touched (placeholder art is local only, M2 S3).
 */
UCLASS()
class PTEDITOR_API UPTCreatureDataImporter : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Reads DataDirectory/{species,species_moves,moves}.csv and writes the assets. Returns the report: every asset written
	 * and every problem, one per line; a line starting with "ERROR" means the import failed. (A plain string, because
	 * Unreal Python turns a bool return with out parameters into "outputs or None".)
	 */
	UFUNCTION(BlueprintCallable, Category = "TamerOnline|Creatures")
	static FString ImportCreatureData(const FString& DataDirectory);

	/** The package folders the importer writes to. */
	static const TCHAR* SpeciesFolder;
	static const TCHAR* MovesFolder;
	static const TCHAR* ArchetypesFolder;
};
