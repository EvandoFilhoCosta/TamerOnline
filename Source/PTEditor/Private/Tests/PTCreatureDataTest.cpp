// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTCreatureCsv.h"
#include "Creatures/PTCreatureDataChecks.h"
#include "Creatures/PTMoveData.h"
#include "Creatures/PTSpeciesData.h"
#include "PTGameplayTags.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Misc/AutomationTest.h"
#include "Misc/DataValidation.h"
#include "Misc/Paths.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PTCreatureDataTestPrivate
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	FString DataDir()
	{
		return FPaths::ProjectDir() / TEXT("Tools/unreal/data");
	}

	EDataValidationResult RunIsDataValid(const UObject& Asset)
	{
		FDataValidationContext Context;
		return Asset.IsDataValid(Context);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTCreatureValidatorTest, "PT.Editor.Data.CreatureValidator", PTCreatureDataTestPrivate::Flags)

bool FPTCreatureValidatorTest::RunTest(const FString& Parameters)
{
	// Broken data must be caught (ADR-012). Transient assets and a hand-built index: nothing touches the project.
	UPTSpeciesData* Good = NewObject<UPTSpeciesData>(GetTransientPackage(), TEXT("PTTest_GoodSpecies"));
	Good->SpeciesId = 4;
	Good->Key = TEXT("Creature004"); // a key the PTCreatures string table has
	Good->Types.AddTag(PTTags::Type_Fire);
	Good->Archetype = TSoftObjectPtr<UPTCreatureArchetype>(FSoftObjectPath(TEXT("/Game/TamerOnline/Data/Creatures/Archetypes/DA_PT_Archetype_BipedSmall.DA_PT_Archetype_BipedSmall")));
	Good->BaseStats.MaxHealth = 80.f;
	Good->Moves.Add(FPTSpeciesMove{ 1, 1, true });

	FPTCreatureIdIndex Index;
	Index.Species.Add(4, FSoftObjectPath(Good));
	Index.Moves.Add(1, FSoftObjectPath(TEXT("/Game/PTTest/Move1.Move1")));

	TestEqual(TEXT("A good species has no cross-asset errors"), PTCreatureDataChecks::CheckSpecies(*Good, Index).Num(), 0);
	TestTrue(TEXT("...and passes its own IsDataValid"), PTCreatureDataTestPrivate::RunIsDataValid(*Good) != EDataValidationResult::Invalid);

	// A second asset with the same id.
	Index.Species.Add(4, FSoftObjectPath(TEXT("/Game/PTTest/Other.Other")));
	TestEqual(TEXT("A duplicate SpeciesId is flagged"), PTCreatureDataChecks::CheckSpecies(*Good, Index).Num(), 1);
	Index.Species.Remove(4);
	Index.Species.Add(4, FSoftObjectPath(Good));

	UPTSpeciesData* Broken = NewObject<UPTSpeciesData>(GetTransientPackage(), TEXT("PTTest_BrokenSpecies"));
	Broken->SpeciesId = 7;
	Broken->Key = TEXT("NoSuchName");
	Broken->Moves.Add(FPTSpeciesMove{ 99, 1, false });
	FPTEvolution Evolution;
	Evolution.ToSpeciesId = 500;
	Broken->Evolutions.Add(Evolution);
	// A missing move, a missing evolution target and a name not in the string table.
	TestEqual(TEXT("Missing move, evolution and name are flagged"), PTCreatureDataChecks::CheckSpecies(*Broken, Index).Num(), 3);
	// No type, no archetype, MaxHealth 1 is fine but MoveSpeed 450 default: IsDataValid flags the types and archetype.
	TestTrue(TEXT("A species without types or archetype fails IsDataValid"), PTCreatureDataTestPrivate::RunIsDataValid(*Broken) == EDataValidationResult::Invalid);

	UPTMoveData* Move = NewObject<UPTMoveData>(GetTransientPackage(), TEXT("PTTest_Move"));
	Move->MoveId = 1;
	Move->Key = TEXT("Scratch");
	Move->Type = PTTags::Type_Normal;
	Move->Power = 40.f;
	FPTCreatureIdIndex MoveIndex;
	MoveIndex.Moves.Add(1, FSoftObjectPath(Move));
	TestEqual(TEXT("A good move has no cross-asset errors"), PTCreatureDataChecks::CheckMove(*Move, MoveIndex).Num(), 0);
	MoveIndex.Moves.Add(1, FSoftObjectPath(TEXT("/Game/PTTest/OtherMove.OtherMove")));
	TestEqual(TEXT("A duplicate MoveId is flagged"), PTCreatureDataChecks::CheckMove(*Move, MoveIndex).Num(), 1);
	Move->Type = FGameplayTag();
	TestTrue(TEXT("A move without a type fails IsDataValid"), PTCreatureDataTestPrivate::RunIsDataValid(*Move) == EDataValidationResult::Invalid);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTCreatureContentTest, "PT.Editor.Content.CreatureData", PTCreatureDataTestPrivate::Flags)

bool FPTCreatureContentTest::RunTest(const FString& Parameters)
{
	// The committed creature data is complete and valid (Tools/unreal/m2s2_creature_data.py generates it).
	IAssetRegistry::GetChecked().WaitForCompletion();
	const FPTCreatureIdIndex Index = FPTCreatureIdIndex::FromAssetRegistry();
	for (const int32 SpeciesId : { 4, 5, 6 })
	{
		TestEqual(FString::Printf(TEXT("Exactly one species %d"), SpeciesId), Index.Species.Num(SpeciesId), 1);
	}
	for (const int32 MoveId : { 1, 2 })
	{
		TestEqual(FString::Printf(TEXT("Exactly one move %d"), MoveId), Index.Moves.Num(MoveId), 1);
	}

	for (const TPair<int32, FSoftObjectPath>& Pair : Index.Species)
	{
		const UPTSpeciesData* Species = Cast<UPTSpeciesData>(Pair.Value.TryLoad());
		if (!TestNotNull(FString::Printf(TEXT("Species %d loads"), Pair.Key), Species))
		{
			continue;
		}
		for (const FText& Error : PTCreatureDataChecks::CheckSpecies(*Species, Index))
		{
			AddError(FString::Printf(TEXT("%s: %s"), *Species->GetName(), *Error.ToString()));
		}
		TestTrue(FString::Printf(TEXT("%s passes IsDataValid"), *Species->GetName()), PTCreatureDataTestPrivate::RunIsDataValid(*Species) != EDataValidationResult::Invalid);
		TestTrue(FString::Printf(TEXT("%s has starting moves"), *Species->GetName()), Species->GetStartingMoves().Num() > 0);
		TestFalse(FString::Printf(TEXT("%s has a display name"), *Species->GetName()), Species->GetDisplayName().IsEmpty());
		TestTrue(FString::Printf(TEXT("%s has no committed visuals (placeholders are local only)"), *Species->GetName()),
			Species->Visual.Mesh.IsNull() && Species->Visual.AnimClass.IsNull());
	}
	for (const TPair<int32, FSoftObjectPath>& Pair : Index.Moves)
	{
		const UPTMoveData* Move = Cast<UPTMoveData>(Pair.Value.TryLoad());
		if (!TestNotNull(FString::Printf(TEXT("Move %d loads"), Pair.Key), Move))
		{
			continue;
		}
		for (const FText& Error : PTCreatureDataChecks::CheckMove(*Move, Index))
		{
			AddError(FString::Printf(TEXT("%s: %s"), *Move->GetName(), *Error.ToString()));
		}
		TestTrue(FString::Printf(TEXT("%s passes IsDataValid"), *Move->GetName()), PTCreatureDataTestPrivate::RunIsDataValid(*Move) != EDataValidationResult::Invalid);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTCreatureCsvTest, "PT.Editor.Data.CreatureCsv", PTCreatureDataTestPrivate::Flags)

bool FPTCreatureCsvTest::RunTest(const FString& Parameters)
{
	using namespace PTCreatureCsv;
	FString Error;

	// The parser itself.
	TArray<FRow> Rows;
	TestTrue(TEXT("A simple CSV parses"), Parse(TEXT("a,b\n1,2\n\n3,4\n"), { TEXT("a"), TEXT("b") }, Rows, Error) && Rows.Num() == 2);
	TestFalse(TEXT("A quoted field is refused"), Parse(TEXT("a,b\n\"1\",2\n"), { TEXT("a") }, Rows, Error));
	TestFalse(TEXT("A short row is refused"), Parse(TEXT("a,b\n1\n"), { TEXT("a") }, Rows, Error));
	TestFalse(TEXT("A missing column is refused"), Parse(TEXT("a\n1\n"), { TEXT("b") }, Rows, Error));

	// The project's spreadsheets.
	TArray<FRow> Species;
	TArray<FRow> SpeciesMoves;
	TArray<FRow> Moves;
	const FString Dir = PTCreatureDataTestPrivate::DataDir();
	if (!TestTrue(TEXT("species.csv parses"), ParseFile(Dir / TEXT("species.csv"), SpeciesColumns(), Species, Error))
		|| !TestTrue(TEXT("species_moves.csv parses"), ParseFile(Dir / TEXT("species_moves.csv"), SpeciesMoveColumns(), SpeciesMoves, Error))
		|| !TestTrue(TEXT("moves.csv parses"), ParseFile(Dir / TEXT("moves.csv"), MoveColumns(), Moves, Error)))
	{
		AddError(Error);
		return false;
	}

	TSet<int32> SpeciesIds;
	TSet<FString> SpeciesKeys;
	for (const FRow& Row : Species)
	{
		const int32 Id = GetInt(Row, TEXT("species_id"));
		bool bDuplicate = false;
		SpeciesIds.Add(Id, &bDuplicate);
		TestFalse(FString::Printf(TEXT("species_id %d is unique"), Id), bDuplicate);
		TestTrue(FString::Printf(TEXT("species_id %d is in 1..65535"), Id), Id > 0 && Id <= MAX_uint16);
		SpeciesKeys.Add(GetString(Row, TEXT("key")), &bDuplicate);
		TestFalse(TEXT("species keys are unique"), bDuplicate);
		TestTrue(FString::Printf(TEXT("species %d has its name"), Id), PTCreatureDataChecks::HasNameKey(TEXT("Species.") + GetString(Row, TEXT("key"))));
	}
	// Retired moves stay in the file, so a move id can never be reused: every id appears once.
	TSet<int32> MoveIds;
	for (const FRow& Row : Moves)
	{
		const int32 Id = GetInt(Row, TEXT("move_id"));
		bool bDuplicate = false;
		MoveIds.Add(Id, &bDuplicate);
		TestFalse(FString::Printf(TEXT("move_id %d is unique (retired ids included)"), Id), bDuplicate);
		TestTrue(FString::Printf(TEXT("move %d has its name"), Id), PTCreatureDataChecks::HasNameKey(TEXT("Move.") + GetString(Row, TEXT("key"))));
		TestFalse(FString::Printf(TEXT("move %d has an animation family"), Id), GetString(Row, TEXT("anim_family")).IsEmpty());
	}
	for (const FRow& Row : SpeciesMoves)
	{
		TestTrue(TEXT("species_moves.csv names a known species"), SpeciesIds.Contains(GetInt(Row, TEXT("species_id"))));
		TestTrue(TEXT("species_moves.csv names a known move"), MoveIds.Contains(GetInt(Row, TEXT("move_id"))));
	}
	for (const FRow& Row : Species)
	{
		const int32 EvolvesTo = GetInt(Row, TEXT("evolves_to"));
		TestTrue(TEXT("evolutions point to a known species"), EvolvesTo == 0 || SpeciesIds.Contains(EvolvesTo));
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
