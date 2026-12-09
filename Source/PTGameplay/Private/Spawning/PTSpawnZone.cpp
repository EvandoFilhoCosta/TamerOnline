// Copyright TamerOnline. All Rights Reserved.

#include "Spawning/PTSpawnZone.h"
#include "Systems/PTRandomSubsystem.h"
#include "Spawning/PTSpawnTable.h"
#include "Characters/PTCreatureCharacter.h"
#include "Creatures/PTCreatureSettings.h"
#include "Events/PTGameplayEventSubsystem.h"
#include "PTGameplay.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "NavigationSystem.h"
#include "TimerManager.h"
#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#define LOCTEXT_NAMESPACE "PTSpawn"

// --- Table ---------------------------------------------------------------------------------------------------------

bool PTSpawn::RollLeader(float LeaderChance, int32 LeadersAlive, int32 MaxLeaders, FRandomStream& Stream)
{
	return LeadersAlive < MaxLeaders && LeaderChance > 0.f && Stream.GetFraction() < LeaderChance;
}

EPTCreatureVariant PTSpawn::PickCountVariant(const UPTSpawnTable& Table, int32 SpeciesKills, int32 ZoneKills, bool bMiniBossAlive, bool bCaptainAlive)
{
	if (Table.CaptainShadowKills > 0 && ZoneKills >= Table.CaptainShadowKills && !bCaptainAlive)
	{
		return EPTCreatureVariant::CaptainShadow;
	}
	if (Table.MiniBossKills > 0 && SpeciesKills >= Table.MiniBossKills && !bMiniBossAlive)
	{
		return EPTCreatureVariant::MiniBoss;
	}
	return EPTCreatureVariant::Normal;
}

FVector PTSpawn::FindFreeSpot(const FVector& Desired, const FVector& Center, TConstArrayView<FVector> Taken, float MinGap)
{
	FVector Location = Desired;
	for (int32 Try = 1; Try <= 8; ++Try)
	{
		const bool bTaken = Taken.ContainsByPredicate([&Location, MinGap](const FVector& Other) { return FVector::DistSquared2D(Other, Location) < FMath::Square(MinGap); });
		if (!bTaken)
		{
			break;
		}
		Location = Center + (Location - Center).RotateAngleAxis(40.f, FVector::UpVector);
	}
	return Location;
}

PTSpawn::EZoneChange PTSpawn::UpdateSleep(bool bPlayerNear, bool bAsleep, float SleepDelay, float& SecondsWithoutPlayers)
{
	if (bPlayerNear)
	{
		SecondsWithoutPlayers = 0.f;
		return bAsleep ? EZoneChange::Wake : EZoneChange::None;
	}
	SecondsWithoutPlayers += 1.f;
	return !bAsleep && SecondsWithoutPlayers >= SleepDelay ? EZoneChange::Sleep : EZoneChange::None;
}

int32 PTSpawn::PickNext(const UPTSpawnTable& Table, const TMap<int32, int32>& AliveBySpecies, int32 TotalAlive, FRandomStream& Stream)
{
	if (TotalAlive >= Table.MaxAlive)
	{
		return 0;
	}
	// Minimums first: the entry furthest below its MinAlive (ties: list order).
	int32 Best = 0;
	int32 BestMissing = 0;
	for (const FPTSpawnEntry& Entry : Table.Entries)
	{
		const int32 Missing = Entry.MinAlive - AliveBySpecies.FindRef(Entry.SpeciesId);
		if (Entry.SpeciesId > 0 && Missing > BestMissing)
		{
			Best = Entry.SpeciesId;
			BestMissing = Missing;
		}
	}
	if (Best != 0)
	{
		return Best;
	}
	// Then a weighted roll.
	float TotalWeight = 0.f;
	for (const FPTSpawnEntry& Entry : Table.Entries)
	{
		TotalWeight += Entry.SpeciesId > 0 ? FMath::Max(Entry.Weight, 0.f) : 0.f;
	}
	if (TotalWeight <= 0.f)
	{
		return 0;
	}
	float Roll = Stream.FRandRange(0.f, TotalWeight);
	for (const FPTSpawnEntry& Entry : Table.Entries)
	{
		const float Weight = Entry.SpeciesId > 0 ? FMath::Max(Entry.Weight, 0.f) : 0.f;
		if (Weight > 0.f && Roll < Weight)
		{
			return Entry.SpeciesId;
		}
		Roll -= Weight;
	}
	return 0; // only rounding gets here
}

#if WITH_EDITOR
EDataValidationResult UPTSpawnTable::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);
	int32 Minimums = 0;
	for (const FPTSpawnEntry& Entry : Entries)
	{
		if (Entry.SpeciesId <= 0)
		{
			Context.AddError(LOCTEXT("SpawnSpecies", "An entry has no SpeciesId"));
			Result = EDataValidationResult::Invalid;
		}
		Minimums += Entry.MinAlive;
	}
	if (Minimums > MaxAlive)
	{
		Context.AddError(FText::Format(LOCTEXT("SpawnMinimums", "The minimums add up to {0}, above MaxAlive {1}"), Minimums, MaxAlive));
		Result = EDataValidationResult::Invalid;
	}
	return Result;
}
#endif

// --- Zone ----------------------------------------------------------------------------------------------------------

APTSpawnZone::APTSpawnZone()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false; // nothing to show: the creatures replicate themselves
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

int32 APTSpawnZone::GetAliveCount() const
{
	int32 Count = 0;
	for (const TPair<TWeakObjectPtr<APTCreatureCharacter>, int32>& Pair : Alive)
	{
		Count += Pair.Key.IsValid() ? 1 : 0;
	}
	return Count;
}

void APTSpawnZone::BeginPlay()
{
	Super::BeginPlay();
	if (!HasAuthority())
	{
		return;
	}
	// Rolls that matter are made on the server and logged (CLAUDE.md): the seed makes a run reproducible.
	Stream.Initialize(FMath::Rand());
	UE_LOG(LogPTGameplay, Log, TEXT("%s: spawn zone seed %d"), *GetName(), Stream.GetInitialSeed());

	if (UPTGameplayEventSubsystem* Events = UPTGameplayEventSubsystem::Get(this))
	{
		DefeatedHandle = Events->OnDefeated().AddUObject(this, &ThisClass::HandleDefeated);
	}
	if (Table.IsNull() || CreatureClass.IsNull())
	{
		UE_LOG(LogPTGameplay, Error, TEXT("%s: set Table and CreatureClass"), *GetName());
		return;
	}
	LoadHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(
		TArray<FSoftObjectPath>{ Table.ToSoftObjectPath(), CreatureClass.ToSoftObjectPath() },
		FStreamableDelegate::CreateUObject(this, &ThisClass::OnAssetsLoaded));
}

void APTSpawnZone::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UPTGameplayEventSubsystem* Events = UPTGameplayEventSubsystem::Get(this))
	{
		Events->OnDefeated().Remove(DefeatedHandle);
	}
	Super::EndPlay(EndPlayReason);
}

void APTSpawnZone::OnAssetsLoaded()
{
	LoadedTable = Table.Get();
	LoadedClass = CreatureClass.Get();
	if (!LoadedTable || !LoadedClass)
	{
		UE_LOG(LogPTGameplay, Error, TEXT("%s: the table or the creature class failed to load"), *GetName());
		return;
	}
	GetWorldTimerManager().SetTimer(WakeTimer, this, &ThisClass::CheckPlayersNear, 1.f, true);
	FillUp();
}

void APTSpawnZone::FillUp()
{
	if (!LoadedTable || !LoadedClass || bAsleep)
	{
		return;
	}
	for (int32 Guard = 0; Guard < LoadedTable->MaxAlive; ++Guard)
	{
		TMap<int32, int32> BySpecies;
		int32 Total = 0;
		for (const TPair<TWeakObjectPtr<APTCreatureCharacter>, int32>& Pair : Alive)
		{
			if (Pair.Key.IsValid())
			{
				++BySpecies.FindOrAdd(Pair.Value);
				++Total;
			}
		}
		const int32 SpeciesId = PTSpawn::PickNext(*LoadedTable, BySpecies, Total, Stream);
		const FPTSpawnEntry* Entry = LoadedTable->Entries.FindByPredicate([SpeciesId](const FPTSpawnEntry& E) { return E.SpeciesId == SpeciesId; });
		const bool bLeaderRolled = Entry && PTSpawn::RollLeader(Entry->LeaderChance, CountLeaders(), LoadedTable->MaxLeaders, Stream);
		const bool bLeader = bLeaderRolled && GetDefault<UPTCreatureSettings>()->bSpawnZoneLeaders;
		// Shiny: a small chance per spawn, set per zone; rolled through the logged rolls (F15: it can be explained later).
		UPTRandomSubsystem* Random = UPTRandomSubsystem::Get(this);
		const bool bShiny = SpeciesId != 0 && Random && LoadedTable->ShinyChance > 0.f
			&& Random->RollChance(TEXT("Spawn.Shiny"), LoadedTable->ShinyChance, FString::Printf(TEXT("%s, species %d"), *GetName(), SpeciesId));
		// The kill counts come before the Leader's chance (Vol. 2 ch. 9): a mini-boss of the species, or the Shadow captain.
		const bool bAggressiveVariants = GetDefault<UPTCreatureSettings>()->bSpawnZoneLeaders;
		const EPTCreatureVariant Counted = !bAggressiveVariants || SpeciesId == 0 ? EPTCreatureVariant::Normal
			: PTSpawn::PickCountVariant(*LoadedTable, KillsBySpecies.FindRef(SpeciesId), KillsInZone, CountVariant(EPTCreatureVariant::MiniBoss) > 0, CountVariant(EPTCreatureVariant::CaptainShadow) > 0);
		const EPTCreatureVariant Variant = Counted != EPTCreatureVariant::Normal ? Counted : bLeader ? EPTCreatureVariant::Leader : EPTCreatureVariant::Normal;
		if (SpeciesId == 0 || !SpawnOne(SpeciesId, Variant, bShiny))
		{
			return;
		}
		if (Counted == EPTCreatureVariant::CaptainShadow)
		{
			KillsInZone = 0;
		}
		else if (Counted == EPTCreatureVariant::MiniBoss)
		{
			KillsBySpecies.Remove(SpeciesId);
		}
	}
}

FVector APTSpawnZone::PickSpawnPoint()
{
	const FVector Center = GetActorLocation();
	FNavLocation Point;
	if (const UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
	{
		if (Nav->GetRandomPointInNavigableRadius(Center, Radius, Point))
		{
			return Point.Location;
		}
	}
	// No navmesh: a point on the circle's disc, at the zone's height.
	const FVector2D Offset = FVector2D(Stream.FRandRange(-1.f, 1.f), Stream.FRandRange(-1.f, 1.f)).GetSafeNormal() * Stream.FRandRange(0.f, Radius);
	return Center + FVector(Offset, 0.f);
}

int32 APTSpawnZone::CountLeaders() const
{
	return CountVariant(EPTCreatureVariant::Leader);
}

int32 APTSpawnZone::CountVariant(EPTCreatureVariant Variant) const
{
	int32 Count = 0;
	for (const TPair<TWeakObjectPtr<APTCreatureCharacter>, int32>& Pair : Alive)
	{
		Count += Pair.Key.IsValid() && Pair.Key->GetVariant() == Variant ? 1 : 0;
	}
	return Count;
}

bool APTSpawnZone::SpawnOne(int32 SpeciesId, EPTCreatureVariant Variant, bool bShiny)
{
	const APTCreatureCharacter* Defaults = LoadedClass->GetDefaultObject<APTCreatureCharacter>();
	const float HalfHeight = Defaults ? Defaults->GetDefaultHalfHeight() : 90.f;
	const FVector Location = PickSpawnPoint() + FVector(0.f, 0.f, HalfHeight + 5.f);
	const FRotator Facing(0.f, Stream.FRandRange(0.f, 360.f), 0.f);

	APTCreatureCharacter* Creature = GetWorld()->SpawnActorDeferred<APTCreatureCharacter>(LoadedClass, FTransform(Facing, Location),
		nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Creature)
	{
		UE_LOG(LogPTGameplay, Warning, TEXT("%s: could not spawn species %d"), *GetName(), SpeciesId);
		return false;
	}
	Creature->SetWildSpecies(SpeciesId, Variant, bShiny);
	Creature->FinishSpawning(FTransform(Facing, Location));
	Alive.Add(Creature, SpeciesId);
	// The rolls are logged (randomness that matters, CLAUDE.md): species, variant, place.
	UE_LOG(LogPTGameplay, Log, TEXT("%s: spawned species %d%s%s as %s at %s"), *GetName(), SpeciesId,
		Variant == EPTCreatureVariant::Leader ? TEXT(" (Leader)") : Variant == EPTCreatureVariant::MiniBoss ? TEXT(" (MINI-BOSS)")
			: Variant == EPTCreatureVariant::CaptainShadow ? TEXT(" (SHADOW CAPTAIN)") : TEXT(""), bShiny ? TEXT(" (SHINY)") : TEXT(""), *Creature->GetName(), *Location.ToCompactString());
	return true;
}

void APTSpawnZone::HandleDefeated(const FPTDefeatedEvent& Event)
{
	APTCreatureCharacter* Creature = Cast<APTCreatureCharacter>(Event.Victim.Get());
	if (!Creature || !Alive.Contains(Creature) || !LoadedTable)
	{
		return; // not ours
	}
	// The game mode removes the fainted body (ADR-013); the zone only counts and replaces it.
	const int32 DefeatedSpecies = Alive.FindRef(Creature);
	Alive.Remove(Creature);
	// The kill counts that bring the mini-boss and the Shadow captain (they don't count toward themselves).
	if (Creature->GetVariant() == EPTCreatureVariant::Normal || Creature->GetVariant() == EPTCreatureVariant::Leader)
	{
		++KillsInZone;
		++KillsBySpecies.FindOrAdd(DefeatedSpecies);
	}
	FTimerHandle Timer;
	GetWorldTimerManager().SetTimer(Timer, FTimerDelegate::CreateUObject(this, &ThisClass::FillUp),
		FMath::Max(LoadedTable->RespawnDelay, UE_KINDA_SMALL_NUMBER), false);
}

#undef LOCTEXT_NAMESPACE

void APTSpawnZone::CheckPlayersNear()
{
	if (!LoadedTable)
	{
		return;
	}
	// Players are few: a direct check of each one's body against WakeDistance (book 8.1: empty zones cost nothing).
	bool bPlayerNear = false;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It && !bPlayerNear; ++It)
	{
		const APawn* Body = It->IsValid() ? (*It)->GetPawn() : nullptr;
		bPlayerNear = Body && FVector::Dist2D(Body->GetActorLocation(), GetActorLocation()) <= LoadedTable->WakeDistance;
	}
	switch (PTSpawn::UpdateSleep(bPlayerNear, bAsleep, LoadedTable->SleepDelay, SecondsWithoutPlayers))
	{
	case PTSpawn::EZoneChange::Wake:
		bAsleep = false;
		UE_LOG(LogPTGameplay, Log, TEXT("%s wakes up"), *GetName());
		FillUp();
		break;
	case PTSpawn::EZoneChange::Sleep:
		Sleep();
		break;
	default:
		break;
	}
}

void APTSpawnZone::Sleep()
{
	bAsleep = true;
	int32 Removed = 0;
	for (const TPair<TWeakObjectPtr<APTCreatureCharacter>, int32>& Pair : Alive)
	{
		if (APTCreatureCharacter* Creature = Pair.Key.Get())
		{
			Creature->Destroy();
			++Removed;
		}
	}
	Alive.Reset();
	UE_LOG(LogPTGameplay, Log, TEXT("%s sleeps: no player within %.0f cm, %d creature(s) removed"), *GetName(), LoadedTable->WakeDistance, Removed);
}
