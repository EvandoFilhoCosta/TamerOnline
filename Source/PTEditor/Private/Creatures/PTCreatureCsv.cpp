// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTCreatureCsv.h"
#include "Misc/FileHelper.h"

namespace PTCreatureCsv
{
	bool Parse(const FString& Text, const TArray<FString>& RequiredColumns, TArray<FRow>& OutRows, FString& OutError)
	{
		OutRows.Reset();
		TArray<FString> Lines;
		Text.ParseIntoArrayLines(Lines, /*bCullEmpty*/ true);
		if (Lines.IsEmpty())
		{
			OutError = TEXT("empty file (no header row)");
			return false;
		}
		if (Text.Contains(TEXT("\"")))
		{
			OutError = TEXT("quoted fields are not supported (keys and names never contain commas)");
			return false;
		}

		TArray<FString> Header;
		Lines[0].ParseIntoArray(Header, TEXT(","), /*bCullEmpty*/ false);
		for (FString& Column : Header)
		{
			Column.TrimStartAndEndInline();
		}
		for (const FString& Required : RequiredColumns)
		{
			if (!Header.Contains(Required))
			{
				OutError = FString::Printf(TEXT("missing column '%s'"), *Required);
				return false;
			}
		}

		for (int32 LineIndex = 1; LineIndex < Lines.Num(); ++LineIndex)
		{
			if (Lines[LineIndex].TrimStartAndEnd().IsEmpty())
			{
				continue;
			}
			TArray<FString> Cells;
			Lines[LineIndex].ParseIntoArray(Cells, TEXT(","), /*bCullEmpty*/ false);
			if (Cells.Num() != Header.Num())
			{
				OutError = FString::Printf(TEXT("line %d has %d cells, the header has %d"), LineIndex + 1, Cells.Num(), Header.Num());
				return false;
			}
			FRow& Row = OutRows.AddDefaulted_GetRef();
			for (int32 Column = 0; Column < Header.Num(); ++Column)
			{
				Row.Add(Header[Column], Cells[Column].TrimStartAndEnd());
			}
		}
		return true;
	}

	bool ParseFile(const FString& Path, const TArray<FString>& RequiredColumns, TArray<FRow>& OutRows, FString& OutError)
	{
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *Path))
		{
			OutError = FString::Printf(TEXT("can't read %s"), *Path);
			return false;
		}
		if (!Parse(Text, RequiredColumns, OutRows, OutError))
		{
			OutError = FString::Printf(TEXT("%s: %s"), *FPaths::GetCleanFilename(Path), *OutError);
			return false;
		}
		return true;
	}

	const TArray<FString>& SpeciesColumns()
	{
		static const TArray<FString> Columns = {
			TEXT("species_id"), TEXT("key"), TEXT("type1"), TEXT("type2"), TEXT("archetype"),
			TEXT("min_trainer_level"), TEXT("max_health"), TEXT("max_mana"), TEXT("mana_regen"), TEXT("attack"),
			TEXT("defense"), TEXT("sp_attack"), TEXT("sp_defense"), TEXT("speed"), TEXT("evasion"), TEXT("accuracy"),
			TEXT("move_speed"), TEXT("evolves_to"), TEXT("evolve_item"), TEXT("evolve_min_trainer_level"),
			TEXT("catch_rate"), TEXT("capabilities"), TEXT("ride_speed"), TEXT("capturable"), TEXT("boss_only") };
		return Columns;
	}

	const TArray<FString>& SpeciesMoveColumns()
	{
		static const TArray<FString> Columns = { TEXT("species_id"), TEXT("move_id"), TEXT("min_trainer_level"), TEXT("starting") };
		return Columns;
	}

	const TArray<FString>& MoveColumns()
	{
		static const TArray<FString> Columns = {
			TEXT("move_id"), TEXT("key"), TEXT("type"), TEXT("category"), TEXT("shape"), TEXT("power"), TEXT("mana_cost"),
			TEXT("cooldown"), TEXT("range"), TEXT("anim_slot"), TEXT("retired"), TEXT("anim_family") };
		return Columns;
	}

	int32 GetInt(const FRow& Row, const TCHAR* Column)
	{
		const FString* Value = Row.Find(Column);
		return Value && Value->IsNumeric() ? FCString::Atoi(**Value) : 0;
	}

	float GetFloat(const FRow& Row, const TCHAR* Column)
	{
		const FString* Value = Row.Find(Column);
		return Value && Value->IsNumeric() ? FCString::Atof(**Value) : 0.f;
	}

	FString GetString(const FRow& Row, const TCHAR* Column)
	{
		const FString* Value = Row.Find(Column);
		return Value ? *Value : FString();
	}
}
