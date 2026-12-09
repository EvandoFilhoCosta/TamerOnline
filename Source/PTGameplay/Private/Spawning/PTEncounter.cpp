// Copyright TamerOnline. All Rights Reserved.

#include "Spawning/PTEncounter.h"
#include "Characters/PTCreatureCharacter.h"
#include "Creatures/PTCreatureSettings.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "PTGameplay.h"
#include "Spawning/PTSpawnTable.h"
#include "Systems/PTRandomSubsystem.h"

TArray<float> PTEncounter::Weights(const UPTSpawnTable& Table)
{
	TArray<float> Result;
	for (const FPTSpawnEntry& Entry : Table.Entries)
	{
		Result.Add(FMath::Max(Entry.Weight, 0.f));
	}
	return Result;
}

void PTEncounter::Spawn(UObject* WorldContext, const TSoftObjectPtr<UPTSpawnTable>& Table, const FVector& Location,
	const FRotator& Facing, FName Reason, TFunction<void(APTCreatureCharacter*)> OnDone)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const FSoftClassPath ClassPath = GetDefault<UPTCreatureSettings>()->WildCreatureClass;
	if (!World || Table.IsNull() || ClassPath.IsNull())
	{
		OnDone(nullptr);
		return;
	}
	TWeakObjectPtr<UWorld> WeakWorld = World;
	const TArray<FSoftObjectPath> Paths = { Table.ToSoftObjectPath(), ClassPath };
	// Asynchronous (rule 6): at once when both are already in memory.
	UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths, FStreamableDelegate::CreateLambda(
		[WeakWorld, Table, ClassPath, Location, Facing, Reason, OnDone]()
	{
		UWorld* LoadedWorld = WeakWorld.Get();
		const UPTSpawnTable* Loaded = Table.Get();
		UClass* CreatureClass = ClassPath.ResolveClass();
		UPTRandomSubsystem* Random = UPTRandomSubsystem::Get(LoadedWorld);
		if (!LoadedWorld || !Loaded || !Random || !CreatureClass || !CreatureClass->IsChildOf<APTCreatureCharacter>())
		{
			OnDone(nullptr);
			return;
		}
		const FString Subject = FString::Printf(TEXT("%s at %s"), *Loaded->GetName(), *Location.ToCompactString());
		const int32 Index = Random->RollWeighted(Reason, Weights(*Loaded), Subject);
		if (!Loaded->Entries.IsValidIndex(Index))
		{
			OnDone(nullptr);
			return;
		}
		const int32 SpeciesId = Loaded->Entries[Index].SpeciesId;
		const bool bShiny = Loaded->ShinyChance > 0.f && Random->RollChance(TEXT("Spawn.Shiny"), Loaded->ShinyChance, Subject);
		const FTransform Transform(Facing, Location);
		APTCreatureCharacter* Creature = LoadedWorld->SpawnActorDeferred<APTCreatureCharacter>(CreatureClass, Transform, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
		if (Creature)
		{
			Creature->SetWildSpecies(SpeciesId, EPTCreatureVariant::Normal, bShiny);
			Creature->FinishSpawning(Transform);
			UE_LOG(LogPTGameplay, Log, TEXT("Encounter (%s): species %d%s as %s at %s"), *Reason.ToString(), SpeciesId,
				bShiny ? TEXT(" (SHINY)") : TEXT(""), *Creature->GetName(), *Location.ToCompactString());
		}
		OnDone(Creature);
	}));
}
