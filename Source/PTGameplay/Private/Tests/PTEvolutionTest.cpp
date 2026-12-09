// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTEvolution.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Creatures/PTCreatureSettings.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Creatures/PTSpeciesData.h"
#include "Items/PTItemCatalog.h"
#include "Misc/AutomationTest.h"
#include "PTTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PTEvolutionTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter;

	UPTSpeciesData* MakeSpecies(int32 SpeciesId, float MaxHealth, float MaxMana, TConstArrayView<int32> StartingMoves)
	{
		UPTSpeciesData* Species = NewObject<UPTSpeciesData>(GetTransientPackage());
		Species->SpeciesId = SpeciesId;
		Species->BaseStats.MaxHealth = MaxHealth;
		Species->BaseStats.MaxMana = MaxMana;
		for (const int32 MoveId : StartingMoves)
		{
			FPTSpeciesMove Move;
			Move.MoveId = static_cast<uint16>(MoveId);
			Move.bStarting = true;
			Species->Moves.Add(Move);
		}
		return Species;
	}

	FPTEvolution MakeEvolution(int32 To, int32 ItemId, int32 MinLevel)
	{
		FPTEvolution Evolution;
		Evolution.ToSpeciesId = static_cast<uint16>(To);
		Evolution.RequiredItemId = ItemId;
		Evolution.MinTrainerLevel = MinLevel;
		return Evolution;
	}
}

/** M4 (Vol. 2 ch. 12.3): which evolution an item triggers, and the server's checks. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTEvolutionRulesTest, "PT.Gameplay.Evolution.Rules", PTEvolutionTest::Flags)

bool FPTEvolutionRulesTest::RunTest(const FString& Parameters)
{
	using namespace PTEvolutionTest;
	UPTSpeciesData* Species = MakeSpecies(4, 90.f, 40.f, { 1, 2 });
	Species->Evolutions.Add(MakeEvolution(5, 20, 16)); // by stone
	Species->Evolutions.Add(MakeEvolution(7, 0, 30));  // by trainer level alone

	const FPTEvolution* ByStone = PTEvolution::FindEvolution(*Species, 20);
	TestTrue(TEXT("The stone the data names triggers its evolution"), ByStone && ByStone->ToSpeciesId == 5);
	const FPTEvolution* ByLevel = PTEvolution::FindEvolution(*Species, 0);
	TestTrue(TEXT("No item: the evolution that needs none (by trainer level)"), ByLevel && ByLevel->ToSpeciesId == 7);
	TestNull(TEXT("Another stone evolves nothing"), PTEvolution::FindEvolution(*Species, 21));
	TestNull(TEXT("A species with no evolution"), PTEvolution::FindEvolution(*MakeSpecies(6, 135.f, 75.f, { 1 }), 20));

	FPTEvolveRequest Request;
	Request.bHasRecord = true;
	Request.Evolution = ByStone;
	Request.bTargetKnown = true;
	Request.TrainerLevel = 16;
	TestTrue(TEXT("At the level the data asks: it evolves"), PTEvolution::Check(Request) == EPTEvolveResult::Evolved);
	Request.TrainerLevel = 15;
	TestTrue(TEXT("One level short: an honest no"), PTEvolution::Check(Request) == EPTEvolveResult::LevelTooLow);
	Request.TrainerLevel = 40;
	Request.bInCombat = true;
	TestTrue(TEXT("Not during a fight"), PTEvolution::Check(Request) == EPTEvolveResult::InCombat);
	Request.bInCombat = false;
	Request.Evolution = nullptr;
	TestTrue(TEXT("The species has no such evolution"), PTEvolution::Check(Request) == EPTEvolveResult::NothingToEvolve);
	Request.Evolution = ByStone;
	Request.bTargetKnown = false;
	TestTrue(TEXT("The species it would become doesn't exist"), PTEvolution::Check(Request) == EPTEvolveResult::NothingToEvolve);
	Request.bTargetKnown = true;
	Request.bHasRecord = false;
	TestTrue(TEXT("A creature the player doesn't have: never asked by an honest client"), PTEvolution::Check(Request) == EPTEvolveResult::Invalid);
	Request.bHasRecord = true;
	Request.Evolution = ByLevel;
	Request.TrainerLevel = 30;
	TestTrue(TEXT("By trainer level alone, when the data asks for no item"), PTEvolution::Check(Request) == EPTEvolveResult::Evolved);
	Request.bMeetsGrowth = false;
	TestTrue(TEXT("A creature below the target stage's growth threshold waits"), PTEvolution::Check(Request) == EPTEvolveResult::NeedsGrowth);
	return true;
}

/** M4 (Vol. 2 ch. 12.3): evolving changes SpeciesId inside the same instance; everything that makes it unique stays. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTEvolutionApplyTest, "PT.Gameplay.Evolution.SameInstance", PTEvolutionTest::Flags)

bool FPTEvolutionApplyTest::RunTest(const FString& Parameters)
{
	using namespace PTEvolutionTest;
	const UPTSpeciesData* From = MakeSpecies(4, 90.f, 40.f, { 1, 2, 9 });
	const UPTSpeciesData* To = MakeSpecies(5, 105.f, 55.f, { 4, 3, 2, 1 }); // it doesn't know move 9

	FPTCreatureInstance Record;
	Record.InstanceId = FGuid::NewGuid();
	Record.SpeciesId = 4;
	Record.Nickname = TEXT("Blaze");
	Record.bShiny = true;
	Record.Potential[static_cast<int32>(EPTPotentialStat::Attack)] = EPTPotentialTier::Perfect;
	Record.Enhancement[0] = 2;
	Record.GrowthStep = 10;
	Record.EquippedMoves[0] = 1;
	Record.EquippedMoves[1] = 9;
	Record.EquippedMoves[2] = 2;
	Record.MoveProgress.Add({ 2, 3 });
	Record.HeldItemId = 77;
	Record.Origin = EPTCreatureOrigin::Capture;
	Record.BallType = 11;
	Record.Binding = EPTBinding::Character;
	Record.CaughtAt = FDateTime(2026, 10, 6);
	Record.CurrentHP = 45.f; // half of 90
	Record.CurrentMP = 10.f; // a quarter of 40
	const FPTCreatureInstance Before = Record;

	PTEvolution::Apply(Record, *From, *To);
	TestTrue(TEXT("The same instance"), Record.InstanceId == Before.InstanceId);
	TestEqual(TEXT("...of the new species"), static_cast<int32>(Record.SpeciesId), 5);
	TestTrue(TEXT("Potential, enhancement, growth and shiny stay"), Record.GetPotential(EPTPotentialStat::Attack) == EPTPotentialTier::Perfect
		&& Record.Enhancement[0] == 2 && Record.GrowthStep == 10 && Record.bShiny);
	TestTrue(TEXT("Nickname, held item, origin, ball, binding and date stay"), Record.Nickname == Before.Nickname && Record.HeldItemId == 77
		&& Record.Origin == Before.Origin && Record.BallType == 11 && Record.Binding == EPTBinding::Character && Record.CaughtAt == Before.CaughtAt);
	TestTrue(TEXT("Move upgrades stay"), Record.MoveProgress == Before.MoveProgress);
	TestEqual(TEXT("A move it keeps stays in its slot (slot 1)"), static_cast<int32>(Record.EquippedMoves[0]), 1);
	TestEqual(TEXT("A move it keeps stays in its slot (slot 3)"), static_cast<int32>(Record.EquippedMoves[2]), 2);
	TestEqual(TEXT("A move the new species doesn't know leaves; its slot takes the first new move"), static_cast<int32>(Record.EquippedMoves[1]), 4);
	TestEqual(TEXT("The next empty slot takes the next new move"), static_cast<int32>(Record.EquippedMoves[3]), 3);
	TestEqual(TEXT("No move is equipped twice and nothing is invented"), static_cast<int32>(Record.EquippedMoves[4]), 0);
	TestEqual(TEXT("Health keeps its fraction of the new maximum"), Record.CurrentHP, 52.5f, 0.01f);
	TestEqual(TEXT("Mana keeps its fraction of the new maximum"), Record.CurrentMP, 13.75f, 0.01f);

	FPTCreatureInstance Fainted = Before;
	Fainted.CurrentHP = 0.f;
	PTEvolution::Apply(Fainted, *From, *To);
	TestEqual(TEXT("A fainted creature evolves fainted"), Fainted.CurrentHP, 0.f);

	// The team stores it over the old record: same id, new species.
	FPTTestWorld TestWorld;
	AActor* Owner = TestWorld.World->SpawnActor<AActor>();
	UPTCreatureTeamComponent* Team = NewObject<UPTCreatureTeamComponent>(Owner);
	Team->RegisterComponent();
	Team->AddCreature(Before);
	TestTrue(TEXT("The evolved record replaces the stored one"), Team->ReplaceRecord(Record));
	const FPTCreatureInstance* Stored = Team->FindRecord(Before.InstanceId);
	TestTrue(TEXT("...under the same InstanceId"), Stored && Stored->SpeciesId == 5 && Team->Num() == 1);
	FPTCreatureInstance Stranger = Record;
	Stranger.InstanceId = FGuid::NewGuid();
	TestFalse(TEXT("A record that isn't in the team replaces nothing"), Team->ReplaceRecord(Stranger));
	return true;
}

/** M4: the evolution data of the species is whole: the species it becomes exists, and so does the stone it needs. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTEvolutionDataTest, "PT.Gameplay.Evolution.Data", PTEvolutionTest::Flags)

bool FPTEvolutionDataTest::RunTest(const FString& Parameters)
{
	const UPTItemCatalog* Items = GetDefault<UPTItemSettings>()->Catalog.LoadSynchronous();
	IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
	Registry.ScanPathsSynchronous({ TEXT("/Game/TamerOnline/Data/Creatures") }, /*bForceRescan*/ false);
	TArray<FAssetData> Assets;
	Registry.GetAssetsByClass(UPTSpeciesData::StaticClass()->GetClassPathName(), Assets, /*bSearchSubClasses*/ true);
	TMap<int32, const UPTSpeciesData*> ById;
	for (const FAssetData& Asset : Assets)
	{
		if (const UPTSpeciesData* Species = Cast<UPTSpeciesData>(Asset.GetAsset()))
		{
			ById.Add(Species->SpeciesId, Species);
		}
	}
	if (!TestNotNull(TEXT("The item catalog"), Items) || !TestTrue(TEXT("There are species"), ById.Num() > 0))
	{
		return false;
	}
	int32 Evolutions = 0;
	for (const TPair<int32, const UPTSpeciesData*>& Pair : ById)
	{
		for (const FPTEvolution& Evolution : Pair.Value->Evolutions)
		{
			++Evolutions;
			const UPTSpeciesData* To = ById.FindRef(Evolution.ToSpeciesId);
			if (!TestNotNull(*FString::Printf(TEXT("Species %d evolves into species %d, which exists"), Pair.Key, static_cast<int32>(Evolution.ToSpeciesId)), To))
			{
				continue;
			}
			TestTrue(*FString::Printf(TEXT("Species %d: the trainer who may evolve it may also use what it becomes"), Pair.Key), Evolution.MinTrainerLevel >= To->MinTrainerLevel);
			if (Evolution.RequiredItemId != 0)
			{
				const FPTItemDefinition* Stone = Items->Find(Evolution.RequiredItemId);
				TestTrue(*FString::Printf(TEXT("Species %d: its evolution item %d is an evolution stone of the catalog"), Pair.Key, Evolution.RequiredItemId),
					Stone && Stone->Category == EPTItemCategory::EvolutionStone);
			}
			// The moves grow: the evolved species has at least as many starting moves, and every starting move it had.
			const TArray<uint16> Old = Pair.Value->GetStartingMoves();
			const TArray<uint16> New = To->GetStartingMoves();
			// The Attack (the first move) is the exception: the evolved species may have its own (ADR-025).
			const uint16 OldAttack = Old.Num() > 0 ? Old[0] : 0;
			TestTrue(*FString::Printf(TEXT("Species %d: evolving never loses moves (but the Attack may change)"), Pair.Key), New.Num() >= Old.Num()
				&& !Old.ContainsByPredicate([To, OldAttack](uint16 MoveId)
				{
					return MoveId != OldAttack && !To->Moves.ContainsByPredicate([MoveId](const FPTSpeciesMove& Move) { return Move.MoveId == MoveId; });
				}));
		}
	}
	TestTrue(TEXT("At least one evolution in the data"), Evolutions > 0);
	return true;
}

#endif
