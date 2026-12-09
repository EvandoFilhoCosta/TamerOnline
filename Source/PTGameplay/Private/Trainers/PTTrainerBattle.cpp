// Copyright TamerOnline. All Rights Reserved.

#include "Trainers/PTTrainerBattle.h"
#include "Characters/PTCreatureCharacter.h"
#include "Combat/PTCombatLibrary.h"
#include "Creatures/PTCreatureDataSubsystem.h"
#include "Creatures/PTCreatureInstance.h"
#include "Creatures/PTCreatureSettings.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Creatures/PTWildAIController.h"
#include "Events/PTGameplayEventSubsystem.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "Items/PTInventoryComponent.h"
#include "PTGameplay.h"
#include "Engine/AssetManager.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "TimerManager.h"

// --- The data ------------------------------------------------------------------------------------------------------

const FPTTrainerDef* UPTTrainerSettings::Find(FName Id) const
{
	return Id.IsNone() ? nullptr : Trainers.FindByPredicate([Id](const FPTTrainerDef& Each) { return Each.Id == Id; });
}

TArray<FString> UPTTrainerSettings::Validate(TFunctionRef<bool(const FString&)> HasName, TFunctionRef<bool(int32)> HasSpecies, TFunctionRef<bool(int32)> HasItem) const
{
	TArray<FString> Problems;
	TSet<FName> Seen;
	for (const FPTTrainerDef& Trainer : Trainers)
	{
		const FString Name = Trainer.Id.ToString();
		if (Trainer.Id.IsNone())
		{
			Problems.Add(TEXT("a trainer with no id"));
			continue;
		}
		if (Seen.Contains(Trainer.Id))
		{
			Problems.Add(FString::Printf(TEXT("%s: the id is used twice"), *Name));
		}
		Seen.Add(Trainer.Id);
		if (Trainer.NameKey.IsEmpty() || !HasName(Trainer.NameKey))
		{
			Problems.Add(FString::Printf(TEXT("%s: no text for its name '%s'"), *Name, *Trainer.NameKey));
		}
		if (Trainer.Level < 1)
		{
			Problems.Add(FString::Printf(TEXT("%s: level %d"), *Name, Trainer.Level));
		}
		if (Trainer.Team.Num() == 0 && !Trainer.bLeadsWithRivalCreature)
		{
			Problems.Add(FString::Printf(TEXT("%s: nobody in its team"), *Name));
		}
		for (const int32 SpeciesId : Trainer.Team)
		{
			if (!HasSpecies(SpeciesId))
			{
				Problems.Add(FString::Printf(TEXT("%s: species %d does not exist"), *Name, SpeciesId));
			}
		}
		if (Trainer.RewardXp < 0 || Trainer.RewardItemCount < 0)
		{
			Problems.Add(FString::Printf(TEXT("%s: a negative reward"), *Name));
		}
		if (Trainer.RewardItemCount > 0 && !HasItem(Trainer.RewardItemId))
		{
			Problems.Add(FString::Printf(TEXT("%s: pays item %d, which does not exist"), *Name, Trainer.RewardItemId));
		}
	}
	return Problems;
}

// --- The rules -----------------------------------------------------------------------------------------------------

const FName PTTrainerBattle::AfterNode(TEXT("after"));

FName PTTrainerBattle::RecordName(FName TrainerId)
{
	return FName(*FString::Printf(TEXT("trainer.%s"), *TrainerId.ToString()));
}

TArray<int32> PTTrainerBattle::MakeTeam(const FPTTrainerDef& Trainer, int32 RivalSpeciesId)
{
	TArray<int32> Team;
	if (Trainer.bLeadsWithRivalCreature && RivalSpeciesId > 0)
	{
		Team.Add(RivalSpeciesId);
	}
	Team.Append(Trainer.Team);
	return Team;
}

EPTTrainerBattleCheck PTTrainerBattle::Check(const FPTTrainerDef* Trainer, int32 TeamSize, bool bAlreadyBeaten, bool bHasAbleCreature, bool bAlreadyFighting)
{
	if (!Trainer || TeamSize <= 0)
	{
		return EPTTrainerBattleCheck::UnknownTrainer;
	}
	if (bAlreadyBeaten)
	{
		return EPTTrainerBattleCheck::AlreadyBeaten;
	}
	if (bAlreadyFighting)
	{
		return EPTTrainerBattleCheck::AlreadyFighting;
	}
	return bHasAbleCreature ? EPTTrainerBattleCheck::Ok : EPTTrainerBattleCheck::NoCreature;
}

bool PTTrainerBattle::HasAbleCreature(const TArray<FPTCreatureInstance>& Team, const FGuid& OutInstanceId, bool bOutCreatureAlive)
{
	if (OutInstanceId.IsValid() && bOutCreatureAlive)
	{
		return true;
	}
	return Team.ContainsByPredicate([&OutInstanceId](const FPTCreatureInstance& Record)
	{
		return Record.InstanceId != OutInstanceId && Record.CurrentHP > 0.f;
	});
}

bool PTTrainerBattle::HasLost(bool bTrainerBodyAlive, bool bHasAbleCreature, float DistanceToTrainer, float LeashDistance)
{
	return !bTrainerBodyAlive || !bHasAbleCreature || DistanceToTrainer > LeashDistance;
}

const TCHAR* PTTrainerBattle::LexToString(EPTTrainerBattleCheck Check)
{
	switch (Check)
	{
	case EPTTrainerBattleCheck::Ok: return TEXT("ok");
	case EPTTrainerBattleCheck::UnknownTrainer: return TEXT("no such trainer");
	case EPTTrainerBattleCheck::AlreadyBeaten: return TEXT("already beaten");
	case EPTTrainerBattleCheck::NoCreature: return TEXT("no creature able to fight");
	case EPTTrainerBattleCheck::AlreadyFighting: return TEXT("already in a trainer fight");
	}
	return TEXT("?");
}

// --- The running fights (server) -------------------------------------------------------------------------------------

namespace PTTrainerBattlePrivate
{
	bool HasAbleCreature(const APTPlayerState& PS)
	{
		const UPTCreatureTeamComponent* Team = PS.GetCreatureTeam();
		const APTCreatureCharacter* Out = PS.GetActivePartner();
		return Team && PTTrainerBattle::HasAbleCreature(Team->GetRecords(), PS.GetActiveInstanceId(), Out && !UPTCombatLibrary::IsDead(Out));
	}
}

UPTTrainerBattleSubsystem* UPTTrainerBattleSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UPTTrainerBattleSubsystem>() : nullptr;
}

bool UPTTrainerBattleSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPTTrainerBattleSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (InWorld.GetNetMode() == NM_Client)
	{
		return;
	}
	if (UPTGameplayEventSubsystem* Events = UPTGameplayEventSubsystem::Get(this))
	{
		DefeatedHandle = Events->OnDefeated().AddUObject(this, &ThisClass::HandleDefeated);
	}
}

void UPTTrainerBattleSubsystem::Deinitialize()
{
	if (UPTGameplayEventSubsystem* Events = UPTGameplayEventSubsystem::Get(this))
	{
		Events->OnDefeated().Remove(DefeatedHandle);
	}
	Encounters.Reset();
	Super::Deinitialize();
}

UPTTrainerBattleSubsystem::FEncounter* UPTTrainerBattleSubsystem::FindEncounter(const APTPlayerController* Player)
{
	return Player ? Encounters.FindByPredicate([Player](const FEncounter& Each) { return Each.Player.Get() == Player; }) : nullptr;
}

bool UPTTrainerBattleSubsystem::IsFighting(const APTPlayerController* Player) const
{
	return const_cast<ThisClass*>(this)->FindEncounter(Player) != nullptr;
}

APTCreatureCharacter* UPTTrainerBattleSubsystem::GetCurrentCreature(const APTPlayerController* Player) const
{
	const FEncounter* Encounter = const_cast<ThisClass*>(this)->FindEncounter(Player);
	return Encounter ? Encounter->Current.Get() : nullptr;
}

EPTTrainerBattleCheck UPTTrainerBattleSubsystem::TryStart(APTPlayerController& Player, AActor& Npc, FName TrainerId)
{
	const UPTTrainerSettings* Settings = GetDefault<UPTTrainerSettings>();
	const FPTTrainerDef* Trainer = Settings->Find(TrainerId);
	const APTPlayerState* PS = Player.GetPlayerState<APTPlayerState>();
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	if (!PS || !Catalog || !Player.HasAuthority())
	{
		return EPTTrainerBattleCheck::UnknownTrainer;
	}
	TArray<int32> Team = Trainer ? PTTrainerBattle::MakeTeam(*Trainer, APTPlayerController::RivalSpeciesOf(PS->GetCharacterFlags())) : TArray<int32>();
	Team.RemoveAll([this, Catalog, TrainerId](int32 SpeciesId)
	{
		const bool bMissing = !Catalog->HasSpecies(SpeciesId);
		UE_CLOG(bMissing, LogPTGameplay, Error, TEXT("Trainer %s: species %d does not exist"), *TrainerId.ToString(), SpeciesId);
		return bMissing;
	});
	const EPTTrainerBattleCheck Result = PTTrainerBattle::Check(Trainer, Team.Num(), Trainer && PS->HasRecord(PTTrainerBattle::RecordName(TrainerId)),
		PTTrainerBattlePrivate::HasAbleCreature(*PS), IsFighting(&Player));
	UE_LOG(LogPTGameplay, Log, TEXT("Trainer: %s asked %s for a fight: %s"), *PS->GetPlayerName(), *TrainerId.ToString(), PTTrainerBattle::LexToString(Result));
	switch (Result)
	{
	case EPTTrainerBattleCheck::AlreadyBeaten:
		Player.ClientTrainerNotice(static_cast<uint8>(EPTTrainerNotice::AlreadyBeaten), TrainerId, 0, 0, 0);
		return Result;
	case EPTTrainerBattleCheck::NoCreature:
		Player.ClientTrainerNotice(static_cast<uint8>(EPTTrainerNotice::NoCreature), TrainerId, 0, 0, 0);
		return Result;
	case EPTTrainerBattleCheck::Ok:
		break;
	default:
		return Result;
	}

	FEncounter& Encounter = Encounters.AddDefaulted_GetRef();
	Encounter.Player = &Player;
	Encounter.Npc = &Npc;
	Encounter.Trainer = *Trainer;
	Encounter.Team = MoveTemp(Team);
	Player.ClientTrainerNotice(static_cast<uint8>(EPTTrainerNotice::Started), TrainerId, 0, 0, 0);
	SpawnNext(&Player);
	if (!GetWorld()->GetTimerManager().IsTimerActive(CheckTimer))
	{
		GetWorld()->GetTimerManager().SetTimer(CheckTimer, this, &ThisClass::CheckEncounters, FMath::Max(Settings->CheckSeconds, 0.2f), true);
	}
	return Result;
}

void UPTTrainerBattleSubsystem::SpawnNext(TWeakObjectPtr<APTPlayerController> WeakPlayer)
{
	const FSoftClassPath& ClassPath = GetDefault<UPTCreatureSettings>()->WildCreatureClass;
	if (ClassPath.IsNull())
	{
		UE_LOG(LogPTGameplay, Error, TEXT("Trainer: no WildCreatureClass in UPTCreatureSettings"));
		End(WeakPlayer.Get());
		return;
	}
	// Asynchronous (rule 6): at once if the class is already in memory.
	UAssetManager::GetStreamableManager().RequestAsyncLoad(ClassPath, FStreamableDelegate::CreateWeakLambda(this, [this, WeakPlayer, ClassPath]()
	{
		FEncounter* Encounter = FindEncounter(WeakPlayer.Get());
		const APawn* Challenger = Encounter ? Encounter->Player->GetPawn() : nullptr;
		const AActor* Npc = Encounter ? Encounter->Npc.Get() : nullptr;
		UClass* CreatureClass = ClassPath.ResolveClass();
		if (!Encounter || !Challenger || !Npc || !CreatureClass || !CreatureClass->IsChildOf<APTCreatureCharacter>()
			|| !Encounter->Team.IsValidIndex(Encounter->Next))
		{
			End(WeakPlayer.Get());
			return;
		}
		// Between the trainer and the challenger, at the challenger's height (the NPC's origin may be its feet), facing it.
		const UPTTrainerSettings* Settings = GetDefault<UPTTrainerSettings>();
		const FVector From(Npc->GetActorLocation().X, Npc->GetActorLocation().Y, Challenger->GetActorLocation().Z);
		const FVector Toward = Challenger->GetActorLocation() - From;
		const FVector Direction = Toward.GetSafeNormal2D();
		const FVector Location = From + Direction * FMath::Min(Settings->SpawnDistance, Toward.Size2D() * 0.5f);
		const FTransform Transform(Direction.IsNearlyZero() ? FRotator::ZeroRotator : Direction.Rotation(), Location);
		APTCreatureCharacter* Creature = GetWorld()->SpawnActorDeferred<APTCreatureCharacter>(CreatureClass, Transform, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
		if (!Creature)
		{
			End(WeakPlayer.Get());
			return;
		}
		const int32 SpeciesId = Encounter->Team[Encounter->Next];
		Creature->SetTrainerTeamCreature(SpeciesId, Encounter->Player->GetPlayerState<APlayerState>(), Encounter->Trainer.Level);
		Creature->FinishSpawning(Transform);
		Encounter->Current = Creature;
		if (APTWildAIController* Brain = Cast<APTWildAIController>(Creature->GetController()))
		{
			Brain->Provoke(Encounter->Player.Get());
		}
		UE_LOG(LogPTGameplay, Log, TEXT("Trainer: %s sends out species %d (%d of %d, level %d) against %s"), *Encounter->Trainer.Id.ToString(), SpeciesId,
			Encounter->Next + 1, Encounter->Team.Num(), Encounter->Trainer.Level, *GetNameSafe(Encounter->Player->PlayerState));
	}));
}

void UPTTrainerBattleSubsystem::HandleDefeated(const FPTDefeatedEvent& Event)
{
	const AActor* Victim = Event.Victim.Get();
	FEncounter* Encounter = Victim ? Encounters.FindByPredicate([Victim](const FEncounter& Each) { return Each.Current.Get() == Victim; }) : nullptr;
	if (!Encounter)
	{
		return;
	}
	Encounter->Current = nullptr;
	++Encounter->Next;
	if (!Encounter->Team.IsValidIndex(Encounter->Next))
	{
		Win(*Encounter);
		return;
	}
	FTimerHandle Timer;
	GetWorld()->GetTimerManager().SetTimer(Timer, FTimerDelegate::CreateUObject(this, &ThisClass::SpawnNext, Encounter->Player),
		FMath::Max(GetDefault<UPTTrainerSettings>()->NextCreatureDelay, UE_KINDA_SMALL_NUMBER), false);
}

void UPTTrainerBattleSubsystem::Win(FEncounter& Encounter)
{
	APTPlayerController* Player = Encounter.Player.Get();
	APTPlayerState* PS = Player ? Player->GetPlayerState<APTPlayerState>() : nullptr;
	const FPTTrainerDef Trainer = Encounter.Trainer;
	End(Player); // Encounter is gone from here on
	if (!PS)
	{
		return;
	}
	// Once per character: the record first, then what it pays.
	PS->AddRecord(PTTrainerBattle::RecordName(Trainer.Id));
	const FString Reason = FString::Printf(TEXT("trainer %s"), *Trainer.Id.ToString());
	if (Trainer.RewardXp > 0)
	{
		PS->AddTrainerXp(Trainer.RewardXp, *Reason);
	}
	int32 Mailed = 0;
	if (Trainer.RewardItemCount > 0 && PS->GetInventory())
	{
		PS->GetInventory()->GrantItem(Trainer.RewardItemId, Trainer.RewardItemCount, FName(*Reason), &Mailed);
	}
	UE_LOG(LogPTGameplay, Log, TEXT("Trainer: %s beat %s (xp %lld, item %d x%d, %d to the mail)"), *PS->GetPlayerName(), *Trainer.Id.ToString(),
		Trainer.RewardXp, Trainer.RewardItemId, Trainer.RewardItemCount, Mailed);
	Player->ClientTrainerNotice(static_cast<uint8>(EPTTrainerNotice::Won), Trainer.Id, Trainer.RewardXp, Trainer.RewardItemId, Trainer.RewardItemCount);
}

void UPTTrainerBattleSubsystem::CheckEncounters()
{
	const UPTTrainerSettings* Settings = GetDefault<UPTTrainerSettings>();
	for (int32 Index = Encounters.Num() - 1; Index >= 0; --Index)
	{
		const FEncounter& Encounter = Encounters[Index];
		APTPlayerController* Player = Encounter.Player.Get();
		const APTPlayerState* PS = Player ? Player->GetPlayerState<APTPlayerState>() : nullptr;
		const APawn* Body = Player ? Player->GetPawn() : nullptr;
		const AActor* Npc = Encounter.Npc.Get();
		const bool bLost = !PS || !Npc || PTTrainerBattle::HasLost(Body && !UPTCombatLibrary::IsDead(Body), PTTrainerBattlePrivate::HasAbleCreature(*PS),
			Body ? FVector::Dist2D(Body->GetActorLocation(), Npc->GetActorLocation()) : 0.f, Settings->LeashDistance);
		if (!bLost)
		{
			continue;
		}
		// Nothing is recorded: the character may try again.
		UE_LOG(LogPTGameplay, Log, TEXT("Trainer: %s lost to %s"), *GetNameSafe(PS), *Encounter.Trainer.Id.ToString());
		const FName TrainerId = Encounter.Trainer.Id;
		if (APTCreatureCharacter* Creature = Encounter.Current.Get())
		{
			Creature->Destroy();
		}
		Encounters.RemoveAt(Index);
		if (Player && PS)
		{
			Player->ClientTrainerNotice(static_cast<uint8>(EPTTrainerNotice::Lost), TrainerId, 0, 0, 0);
		}
	}
	if (Encounters.Num() == 0)
	{
		GetWorld()->GetTimerManager().ClearTimer(CheckTimer);
	}
}

void UPTTrainerBattleSubsystem::End(const APTPlayerController* Player)
{
	Encounters.RemoveAll([Player](const FEncounter& Each)
	{
		if (Each.Player.Get() != Player && Each.Player.IsValid())
		{
			return false;
		}
		if (APTCreatureCharacter* Creature = Each.Current.Get())
		{
			Creature->Destroy();
		}
		return true;
	});
}
