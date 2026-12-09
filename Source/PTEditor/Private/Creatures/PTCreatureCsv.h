// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/**
 * The creature data spreadsheets (Tools/unreal/data/species.csv, species_moves.csv, moves.csv; ADR-012). Plain CSV:
 * a header row, then one row per entry; no quoted fields (names and keys never contain commas).
 */
namespace PTCreatureCsv
{
	/** One row: column name → value (trimmed). */
	using FRow = TMap<FString, FString>;

	/** Parses CSV text. False (and OutError) on a missing header, a quoted field or a row with the wrong column count. */
	bool Parse(const FString& Text, const TArray<FString>& RequiredColumns, TArray<FRow>& OutRows, FString& OutError);

	/** Reads and parses a file. */
	bool ParseFile(const FString& Path, const TArray<FString>& RequiredColumns, TArray<FRow>& OutRows, FString& OutError);

	/** The columns each file must have. */
	const TArray<FString>& SpeciesColumns();
	const TArray<FString>& SpeciesMoveColumns();
	const TArray<FString>& MoveColumns();

	/** Integer cell (0 if empty or not a number). */
	int32 GetInt(const FRow& Row, const TCHAR* Column);
	float GetFloat(const FRow& Row, const TCHAR* Column);
	FString GetString(const FRow& Row, const TCHAR* Column);
}
