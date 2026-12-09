// Copyright TamerOnline. All Rights Reserved.

#include "Dungeons/PTDungeon.h"
#include "SeasonPass/PTSeasonPass.h"
#include "Characters/PTTrainerCharacter.h"
#include "Characters/PTCreatureCharacter.h"
#include "Combat/PTCombatLibrary.h"
#include "Creatures/PTCreatureDataSubsystem.h"
#include "Creatures/PTCreatureInstance.h"
#include "Creatures/PTCreatureSettings.h"
#include "Creatures/PTGrowth.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Creatures/PTPartner.h"
#include "Creatures/PTWildAIController.h"
#include "Events/PTGameplayEventSubsystem.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "Items/PTInventoryComponent.h"
#include "Social/PTSocial.h"
#include "Trainers/PTTrainerBattle.h"
#include "PTGameplay.h"
#include "Systems/PTRandomSubsystem.h"
#include "Engine/AssetManager.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "TimerManager.h"

// --- The data ------------------------------------------------------------------------------------------------------

const FPTDungeonDef* UPTDungeonSettings::Find(FName Id) const
{
	return Id.IsNone() ? nullptr : Dungeons.FindByPredicate([Id](const FPTDungeonDef& Each) { return Each.Id == Id; });
}

TArray<FName> UPTDungeonSettings::FindAtEntrance(FName EntranceId) const
{
	TArray<FName> Found;
	for (const FPTDungeonDef& Each : Dungeons)
	{
		if (!EntranceId.IsNone() && Each.GetEntrance() == EntranceId)
		{
			Found.Add(Each.Id);
		}
	}
	return Found;
}

bool FPTDungeonDef::GetTier(int32 Index, FPTDungeonTier& OutTier) const
{
	if (Tiers.Num() == 0)
	{
		OutTier = FPTDungeonTier();
		OutTier.Level = Level;
		OutTier.RewardXp = RewardXp;
		OutTier.RewardItemId = RewardItemId;
		OutTier.RewardItemCount = RewardItemCount;
		return Index == 0;
	}
	if (!Tiers.IsValidIndex(Index))
	{
		return false;
	}
	OutTier = Tiers[Index];
	return true;
}

TArray<FString> UPTDungeonSettings::Validate(TFunctionRef<bool(const FString&)> HasName, TFunctionRef<bool(int32)> HasSpecies, TFunctionRef<bool(int32)> HasItem) const
{
	TArray<FString> Problems;
	TSet<FName> Seen;
	for (const FPTDungeonDef& Dungeon : Dungeons)
	{
		const FString Name = Dungeon.Id.ToString();
		if (Dungeon.Id.IsNone())
		{
			Problems.Add(TEXT("a dungeon with no id"));
			continue;
		}
		if (Seen.Contains(Dungeon.Id))
		{
			Problems.Add(FString::Printf(TEXT("%s: the id is used twice"), *Name));
		}
		Seen.Add(Dungeon.Id);
		if (Dungeon.NameKey.IsEmpty() || !HasName(Dungeon.NameKey))
		{
			Problems.Add(FString::Printf(TEXT("%s: no text for its name '%s'"), *Name, *Dungeon.NameKey));
		}
		if (Dungeon.Level < 1)
		{
			Problems.Add(FString::Printf(TEXT("%s: level %d"), *Name, Dungeon.Level));
		}
		if (Dungeon.Waves.Num() == 0)
		{
			Problems.Add(FString::Printf(TEXT("%s: no wave"), *Name));
		}
		for (int32 Index = 0; Index < Dungeon.Waves.Num(); ++Index)
		{
			if (Dungeon.Waves[Index].Species.Num() == 0)
			{
				Problems.Add(FString::Printf(TEXT("%s: wave %d is empty"), *Name, Index + 1));
			}
			for (const int32 SpeciesId : Dungeon.Waves[Index].Species)
			{
				if (!HasSpecies(SpeciesId))
				{
					Problems.Add(FString::Printf(TEXT("%s: species %d does not exist"), *Name, SpeciesId));
				}
			}
		}
		for (int32 Index = 0; Index < Dungeon.Tiers.Num(); ++Index)
		{
			const FPTDungeonTier& Tier = Dungeon.Tiers[Index];
			if (Tier.NameKey.IsEmpty() || !HasName(Tier.NameKey))
			{
				Problems.Add(FString::Printf(TEXT("%s: difficulty %d has no text for its name '%s'"), *Name, Index + 1, *Tier.NameKey));
			}
			if (Tier.Level < 1 || Tier.RewardXp < 0 || Tier.RewardItemCount < 0 || (Index > 0 && Tier.Level < Dungeon.Tiers[Index - 1].Level))
			{
				Problems.Add(FString::Printf(TEXT("%s: difficulty %d has a bad level or reward (levels never go down)"), *Name, Index + 1));
			}
			if (Tier.RewardItemCount > 0 && !HasItem(Tier.RewardItemId))
			{
				Problems.Add(FString::Printf(TEXT("%s: difficulty %d pays item %d, which does not exist"), *Name, Index + 1, Tier.RewardItemId));
			}
		}
		if (Dungeon.RewardXp < 0 || Dungeon.RewardItemCount < 0)
		{
			Problems.Add(FString::Printf(TEXT("%s: a negative reward"), *Name));
		}
		if (Dungeon.RewardItemCount > 0 && !HasItem(Dungeon.RewardItemId))
		{
			Problems.Add(FString::Printf(TEXT("%s: pays item %d, which does not exist"), *Name, Dungeon.RewardItemId));
		}
	}
	return Problems;
}

// --- The rules -----------------------------------------------------------------------------------------------------

EPTDungeonCheck PTDungeon::Check(const FPTDungeonDef* Dungeon, bool bHasAbleCreature, bool bBusy, int32 Tier)
{
	if (!Dungeon || Dungeon->Waves.Num() == 0)
	{
		return EPTDungeonCheck::UnknownDungeon;
	}
	if (Tier < 0 || Tier >= Dungeon->NumTiers())
	{
		return EPTDungeonCheck::UnknownTier;
	}
	if (bBusy)
	{
		return EPTDungeonCheck::Busy;
	}
	return bHasAbleCreature ? EPTDungeonCheck::Ok : EPTDungeonCheck::NoCreature;
}

FVector PTDungeon::SpawnPoint(const FVector& Middle, int32 Index, int32 Count, float Radius, float StartDegrees)
{
	const float Degrees = StartDegrees + 360.f * static_cast<float>(FMath::Max(Index, 0)) / static_cast<float>(FMath::Max(Count, 1));
	const float Radians = FMath::DegreesToRadians(Degrees);
	return Middle + FVector(FMath::Cos(Radians), FMath::Sin(Radians), 0.f) * Radius;
}

bool PTDungeon::HasLost(bool bHasAbleCreature, float DistanceFromMiddle, float LeashDistance)
{
	return !bHasAbleCreature || DistanceFromMiddle > LeashDistance;
}

FVector PTDungeon::RoomMiddle(const FVector& First, const FVector& Direction, int32 Room, float Spacing)
{
	return First + Direction.GetSafeNormal2D(UE_KINDA_SMALL_NUMBER, FVector::ForwardVector) * Spacing * FMath::Max(Room, 0);
}

bool PTDungeon::IsBoss(int32 Wave, int32 Waves, int32 IndexInWave)
{
	return Waves > 0 && Wave == Waves - 1 && IndexInWave == 0;
}

int32 PTDungeon::CreatureLevel(int32 TierLevel, int32 Wave, int32 Waves, int32 IndexInWave, int32 BossExtraLevels)
{
	return FMath::Max(TierLevel, 1) + (IsBoss(Wave, Waves, IndexInWave) ? FMath::Max(BossExtraLevels, 0) : 0);
}

const TCHAR* PTDungeon::LexToString(EPTDungeonCheck Check)
{
	switch (Check)
	{
	case EPTDungeonCheck::Ok: return TEXT("ok");
	case EPTDungeonCheck::UnknownDungeon: return TEXT("no such dungeon");
	case EPTDungeonCheck::NoCreature: return TEXT("no creature able to fight");
	case EPTDungeonCheck::Busy: return TEXT("already in a run or a fight");
	case EPTDungeonCheck::UnknownTier: return TEXT("no such difficulty");
	}
	return TEXT("?");
}

// --- The runs (server) -----------------------------------------------------------------------------------------------

namespace PTDungeonPrivate
{
	bool HasAbleCreature(const APTPlayerState& PS)
	{
		const UPTCreatureTeamComponent* Team = PS.GetCreatureTeam();
		const APTCreatureCharacter* Out = PS.GetActivePartner();
		return Team && PTTrainerBattle::HasAbleCreature(Team->GetRecords(), PS.GetActiveInstanceId(), Out && !UPTCombatLibrary::IsDead(Out));
	}
}

UPTDungeonSubsystem* UPTDungeonSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UPTDungeonSubsystem>() : nullptr;
}

bool UPTDungeonSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPTDungeonSubsystem::OnWorldBeginPlay(UWorld& InWorld)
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

void UPTDungeonSubsystem::Deinitialize()
{
	if (UPTGameplayEventSubsystem* Events = UPTGameplayEventSubsystem::Get(this))
	{
		Events->OnDefeated().Remove(DefeatedHandle);
	}
	Runs.Reset();
	Super::Deinitialize();
}

UPTDungeonSubsystem::FRun* UPTDungeonSubsystem::FindRun(const APTPlayerController* Player)
{
	return Player ? Runs.FindByPredicate([Player](const FRun& Each)
	{
		return Each.Player.Get() == Player || Each.Members.ContainsByPredicate([Player](const FRunMember& Member) { return Member.Player.Get() == Player; });
	}) : nullptr;
}

TArray<APTPlayerController*> UPTDungeonSubsystem::Everyone(const FRun& Run)
{
	TArray<APTPlayerController*> Players;
	if (APTPlayerController* Leader = Run.Player.Get())
	{
		Players.Add(Leader);
	}
	for (const FRunMember& Member : Run.Members)
	{
		if (APTPlayerController* Player = Member.Player.Get())
		{
			Players.Add(Player);
		}
	}
	return Players;
}

TArray<APTPlayerController*> UPTDungeonSubsystem::GetRunners(const APTPlayerController* Player) const
{
	const FRun* Run = const_cast<ThisClass*>(this)->FindRun(Player);
	return Run ? Everyone(*Run) : TArray<APTPlayerController*>();
}

bool UPTDungeonSubsystem::StaysIn(const APTPlayerController* Player, const FVector& Room) const
{
	const APTPlayerState* PS = Player ? Player->GetPlayerState<APTPlayerState>() : nullptr;
	const APawn* Body = Player ? Player->GetPawn() : nullptr;
	return PS && Body && !PTDungeon::HasLost(PTDungeonPrivate::HasAbleCreature(*PS), FVector::Dist2D(Body->GetActorLocation(), Room),
		GetDefault<UPTDungeonSettings>()->LeashDistance);
}

bool UPTDungeonSubsystem::IsRunning(const APTPlayerController* Player) const
{
	return const_cast<ThisClass*>(this)->FindRun(Player) != nullptr;
}

int32 UPTDungeonSubsystem::GetWave(const APTPlayerController* Player) const
{
	const FRun* Run = const_cast<ThisClass*>(this)->FindRun(Player);
	return Run ? Run->Wave + 1 : 0;
}

TArray<APTCreatureCharacter*> UPTDungeonSubsystem::GetAlive(const APTPlayerController* Player) const
{
	TArray<APTCreatureCharacter*> Result;
	if (const FRun* Run = const_cast<ThisClass*>(this)->FindRun(Player))
	{
		for (const TWeakObjectPtr<APTCreatureCharacter>& Each : Run->Alive)
		{
			if (Each.IsValid())
			{
				Result.Add(Each.Get());
			}
		}
	}
	return Result;
}

EPTDungeonCheck UPTDungeonSubsystem::TryStart(APTPlayerController& Player, const FVector& Middle, FName DungeonId, int32 Tier)
{
	const UPTDungeonSettings* Settings = GetDefault<UPTDungeonSettings>();
	const FPTDungeonDef* Dungeon = Settings->Find(DungeonId);
	const APTPlayerState* PS = Player.GetPlayerState<APTPlayerState>();
	const UPTTrainerBattleSubsystem* Fights = UPTTrainerBattleSubsystem::Get(this);
	if (!PS || !Player.HasAuthority())
	{
		return EPTDungeonCheck::UnknownDungeon;
	}
	const EPTDungeonCheck Result = PTDungeon::Check(Dungeon, PTDungeonPrivate::HasAbleCreature(*PS), IsRunning(&Player) || (Fights && Fights->IsFighting(&Player)), Tier);
	UE_LOG(LogPTGameplay, Log, TEXT("Dungeon: %s asked for %s (difficulty %d): %s"), *PS->GetPlayerName(), *DungeonId.ToString(), Tier + 1, PTDungeon::LexToString(Result));
	if (Result == EPTDungeonCheck::NoCreature)
	{
		Player.ClientDungeonNotice(static_cast<uint8>(EPTDungeonNotice::NoCreature), DungeonId, 0, 0, 0, 0);
	}
	if (Result != EPTDungeonCheck::Ok)
	{
		return Result;
	}
	FRun& Run = Runs.AddDefaulted_GetRef();
	Run.Player = &Player;
	Run.Middle = Middle;
	Run.Dungeon = *Dungeon;
	Dungeon->GetTier(Tier, Run.Tier);
	Run.TierIndex = Tier;
	// The trainer is taken to the room (its creature goes back to the ball first: it comes out again inside), and
	// there the player is its creature: the trainer hides in it.
	APawn* Body = Player.GetTrainerBody();
	Run.Return = Body ? Body->GetActorLocation() : Middle;
	Run.Room = Middle;
	const FVector WayIn = (Middle - Run.Return).GetSafeNormal2D();
	Run.Direction = !WayIn.IsNearlyZero() ? WayIn : (Body ? Body->GetActorForwardVector().GetSafeNormal2D(UE_KINDA_SMALL_NUMBER, FVector::ForwardVector) : FVector::ForwardVector);
	if (APTPlayerState* State = Player.GetPlayerState<APTPlayerState>(); State && State->GetActivePartner())
	{
		Player.SetDirectControl(false);
		PTPartner::Recall(*State);
	}
	if (Body && FVector::DistSquared2D(Body->GetActorLocation(), Middle) > FMath::Square(50.0))
	{
		Body->TeleportTo(FVector(Middle.X, Middle.Y, Body->GetActorLocation().Z), Body->GetActorRotation(), /*bIsATest*/ false, /*bNoCheck*/ false);
	}
	Player.SetDirectControl(true);
	// The party comes too (the owner, 19/10): the members in the same region who can go, each told why not otherwise.
	const UPTSocialSubsystem* Social = GetWorld()->GetSubsystem<UPTSocialSubsystem>();
	const FString Region = Social ? Social->RegionAt(Run.Return) : FString();
	int32 Place = 1;
	for (APTPlayerController* Member : Social ? Social->GetPartyOf(Player) : TArray<APTPlayerController*>())
	{
		APTPlayerState* MemberState = Member ? Member->GetPlayerState<APTPlayerState>() : nullptr;
		APawn* MemberBody = Member ? Member->GetTrainerBody() : nullptr;
		if (Member == &Player || !MemberState || !MemberBody || UPTCombatLibrary::IsDead(MemberBody) || Social->RegionAt(MemberBody->GetActorLocation()) != Region)
		{
			continue; // somewhere else: it stays out
		}
		const EPTDungeonCheck MemberCheck = PTDungeon::Check(Dungeon, PTDungeonPrivate::HasAbleCreature(*MemberState),
			IsRunning(Member) || (Fights && Fights->IsFighting(Member)), Tier);
		if (MemberCheck == EPTDungeonCheck::NoCreature)
		{
			Member->ClientDungeonNotice(static_cast<uint8>(EPTDungeonNotice::NoCreature), DungeonId, 0, 0, 0, 0);
		}
		if (MemberCheck != EPTDungeonCheck::Ok)
		{
			continue;
		}
		if (const int32 Have = MemberState->GetEnergy(); Have < Run.Tier.EnergyCost)
		{
			Member->ClientDungeonNotice(static_cast<uint8>(EPTDungeonNotice::NoEnergy), DungeonId, Run.Tier.EnergyCost, Have, 0, 0);
			continue;
		}
		FRunMember& Joined = Run.Members.AddDefaulted_GetRef();
		Joined.Player = Member;
		Joined.Return = MemberBody->GetActorLocation();
		if (MemberState->GetActivePartner())
		{
			Member->SetDirectControl(false);
			PTPartner::Recall(*MemberState);
		}
		const FVector Spot = PTDungeon::SpawnPoint(Middle, Place++, 4, 150.f, 45.f);
		MemberBody->TeleportTo(FVector(Spot.X, Spot.Y, MemberBody->GetActorLocation().Z), MemberBody->GetActorRotation(), /*bIsATest*/ false, /*bNoCheck*/ false);
		Member->SetDirectControl(true);
		UE_LOG(LogPTGameplay, Log, TEXT("Dungeon: %s comes in with %s"), *MemberState->GetPlayerName(), *PS->GetPlayerName());
	}
	SpawnWave(&Player);
	if (!GetWorld()->GetTimerManager().IsTimerActive(CheckTimer))
	{
		GetWorld()->GetTimerManager().SetTimer(CheckTimer, this, &ThisClass::CheckRuns, FMath::Max(Settings->CheckSeconds, 0.2f), true);
	}
	return Result;
}

void UPTDungeonSubsystem::SpawnWave(TWeakObjectPtr<APTPlayerController> WeakPlayer)
{
	const FSoftClassPath& ClassPath = GetDefault<UPTCreatureSettings>()->WildCreatureClass;
	if (ClassPath.IsNull())
	{
		UE_LOG(LogPTGameplay, Error, TEXT("Dungeon: no WildCreatureClass in UPTCreatureSettings"));
		Finish(WeakPlayer.Get(), false);
		return;
	}
	// Asynchronous (rule 6): at once if the class is already in memory.
	UAssetManager::GetStreamableManager().RequestAsyncLoad(ClassPath, FStreamableDelegate::CreateWeakLambda(this, [this, WeakPlayer, ClassPath]()
	{
		FRun* Run = FindRun(WeakPlayer.Get());
		UClass* CreatureClass = ClassPath.ResolveClass();
		UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
		if (!Run || !Catalog || !CreatureClass || !CreatureClass->IsChildOf<APTCreatureCharacter>() || !Run->Dungeon.Waves.IsValidIndex(Run->Wave))
		{
			Finish(WeakPlayer.Get(), false);
			return;
		}
		const UPTDungeonSettings* Settings = GetDefault<UPTDungeonSettings>();
		const TArray<int32>& Species = Run->Dungeon.Waves[Run->Wave].Species;
		APlayerState* Challenger = Run->Player->GetPlayerState<APlayerState>();
		TArray<APlayerState*> Allies;
		for (const APTPlayerController* Runner : Everyone(*Run))
		{
			Allies.Add(Runner->GetPlayerState<APlayerState>());
		}
		Run->Alive.Reset();
		Run->bBetweenWaves = false;
		for (int32 Index = 0; Index < Species.Num(); ++Index)
		{
			if (!Catalog->HasSpecies(Species[Index]))
			{
				UE_LOG(LogPTGameplay, Error, TEXT("Dungeon %s: species %d does not exist"), *Run->Dungeon.Id.ToString(), Species[Index]);
				continue;
			}
			// A ring around the room's middle, turned a little each wave, every creature facing the middle.
			const FVector Location = PTDungeon::SpawnPoint(Run->Room, Index, Species.Num(), Settings->SpawnRadius, 37.f * Run->Wave);
			const FTransform Transform((Run->Room - Location).GetSafeNormal2D().Rotation(), Location);
			APTCreatureCharacter* Creature = GetWorld()->SpawnActorDeferred<APTCreatureCharacter>(CreatureClass, Transform, nullptr, nullptr,
				ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
			if (!Creature)
			{
				continue;
			}
			const int32 Waves = Run->Dungeon.Waves.Num();
			Creature->SetTrainerTeamCreature(Species[Index], Challenger,
				PTDungeon::CreatureLevel(Run->Tier.Level, Run->Wave, Waves, Index, Settings->BossExtraLevels),
				PTDungeon::IsBoss(Run->Wave, Waves, Index));
			Creature->SetDuelAllies(Allies);
			Creature->FinishSpawning(Transform);
			if (APTWildAIController* Brain = Cast<APTWildAIController>(Creature->GetController()))
			{
				Brain->Provoke(Run->Player.Get());
			}
			Run->Alive.Add(Creature);
		}
		UE_LOG(LogPTGameplay, Log, TEXT("Dungeon: %s, wave %d of %d (%d creatures, level %d) for %s"), *Run->Dungeon.Id.ToString(), Run->Wave + 1,
			Run->Dungeon.Waves.Num(), Run->Alive.Num(), Run->Tier.Level, *GetNameSafe(Challenger));
		if (Run->Alive.Num() == 0)
		{
			Finish(WeakPlayer.Get(), false); // a wave of nothing: a data error, logged above
			return;
		}
		for (APTPlayerController* Runner : Everyone(*Run))
		{
			Runner->ClientDungeonNotice(static_cast<uint8>(EPTDungeonNotice::Wave), Run->Dungeon.Id, Run->Wave + 1, Run->Dungeon.Waves.Num(), 0, 0);
		}
	}));
}

void UPTDungeonSubsystem::HandleDefeated(const FPTDefeatedEvent& Event)
{
	const AActor* Victim = Event.Victim.Get();
	FRun* Run = Victim ? Runs.FindByPredicate([Victim](const FRun& Each) { return Each.Alive.ContainsByPredicate([Victim](const TWeakObjectPtr<APTCreatureCharacter>& Body) { return Body.Get() == Victim; }); }) : nullptr;
	if (!Run)
	{
		return;
	}
	Run->Alive.RemoveAll([Victim](const TWeakObjectPtr<APTCreatureCharacter>& Body) { return !Body.IsValid() || Body.Get() == Victim; });
	if (Run->Alive.Num() > 0)
	{
		return;
	}
	++Run->Wave;
	Run->bBetweenWaves = true;
	if (!Run->Dungeon.Waves.IsValidIndex(Run->Wave))
	{
		Finish(Run->Player.Get(), true);
		return;
	}
	// The next wave waits in the next room: the player walks there (CheckRuns starts it), and sees where it is.
	const UPTDungeonSettings* Settings = GetDefault<UPTDungeonSettings>();
	Run->Room = PTDungeon::RoomMiddle(Run->Middle, Run->Direction, Run->Wave, Settings->RoomSpacing);
	Run->bWaitingForPlayer = true;
	Run->ReadyAt = GetWorld()->GetTimeSeconds() + FMath::Max(Settings->NextWaveDelay, 0.f);
	for (APTPlayerController* Owner : Everyone(*Run))
	{
		Owner->ClientDungeonRoom(Run->Room, true);
		Owner->ClientDungeonNotice(static_cast<uint8>(EPTDungeonNotice::NextRoom), Run->Dungeon.Id, Run->Wave + 1, Run->Dungeon.Waves.Num(), 0, 0);
	}
}

void UPTDungeonSubsystem::CheckRuns()
{
	const UPTDungeonSettings* Settings = GetDefault<UPTDungeonSettings>();
	for (int32 Index = Runs.Num() - 1; Index >= 0; --Index)
	{
		// A member with no creature able to fight (or gone, or too far) leaves the run alone; the run goes on.
		for (int32 Member = Runs[Index].Members.Num() - 1; Member >= 0; --Member)
		{
			if (!StaysIn(Runs[Index].Members[Member].Player.Get(), Runs[Index].Room))
			{
				const FRunMember Out = Runs[Index].Members[Member];
				Runs[Index].Members.RemoveAt(Member);
				EndFor(Out.Player.Get(), Out.Return, Runs[Index].Dungeon, Runs[Index].Tier, Runs[Index].TierIndex, false);
			}
		}
		if (!StaysIn(Runs[Index].Player.Get(), Runs[Index].Room))
		{
			if (Runs[Index].Members.IsEmpty())
			{
				FinishRun(Index, false);
				continue;
			}
			// The leader is out; the next member leads the run (its creatures still fight everyone left).
			EndFor(Runs[Index].Player.Get(), Runs[Index].Return, Runs[Index].Dungeon, Runs[Index].Tier, Runs[Index].TierIndex, false);
			Runs[Index].Player = Runs[Index].Members[0].Player;
			Runs[Index].Return = Runs[Index].Members[0].Return;
			Runs[Index].Members.RemoveAt(0);
		}
		FRun& Run = Runs[Index];
		bool bSomeoneInRoom = false;
		for (APTPlayerController* Player : Everyone(Run))
		{
			APTPlayerState* PS = Player->GetPlayerState<APTPlayerState>();
			const APawn* Steered = Player->GetSteeredCreature();
			const APawn* Body = Player->GetPawn();
			bSomeoneInRoom |= FVector::Dist2D((Steered ? Steered : Body)->GetActorLocation(), Run.Room) <= Settings->RoomEnterRadius;
			// The creature that was out fainted (or went back): the next one of the team comes, and the player is it.
			const APTCreatureCharacter* Out = PS ? PS->GetActivePartner() : nullptr;
			if (PS && (!Out || UPTCombatLibrary::IsDead(Out) || !Steered))
			{
				if (Out && UPTCombatLibrary::IsDead(Out))
				{
					PTPartner::Recall(*PS);
				}
				Player->SetDirectControl(true);
			}
		}
		// Someone walked into the next room: its wave comes.
		if (Run.bWaitingForPlayer && GetWorld()->GetTimeSeconds() >= Run.ReadyAt && bSomeoneInRoom)
		{
			Run.bWaitingForPlayer = false;
			for (APTPlayerController* Player : Everyone(Run))
			{
				Player->ClientDungeonRoom(Run.Room, false);
			}
			SpawnWave(Run.Player);
		}
	}
	if (Runs.Num() == 0)
	{
		GetWorld()->GetTimerManager().ClearTimer(CheckTimer);
	}
}

void UPTDungeonSubsystem::Abandon(APTPlayerController& Player)
{
	Finish(&Player, false);
}

void UPTDungeonSubsystem::Finish(const APTPlayerController* Player, bool bWon)
{
	const int32 Index = Runs.IndexOfByPredicate([Player](const FRun& Each) { return Each.Player.Get() == Player; });
	if (Index != INDEX_NONE)
	{
		FinishRun(Index, bWon);
		return;
	}
	for (FRun& Run : Runs)
	{
		const int32 Member = Run.Members.IndexOfByPredicate([Player](const FRunMember& Each) { return Each.Player.Get() == Player; });
		if (Member != INDEX_NONE)
		{
			// A member who leaves goes out alone; the others go on.
			const FRunMember Out = Run.Members[Member];
			Run.Members.RemoveAt(Member);
			EndFor(Out.Player.Get(), Out.Return, Run.Dungeon, Run.Tier, Run.TierIndex, false);
			return;
		}
	}
	Runs.RemoveAll([](const FRun& Each) { return !Each.Player.IsValid() && Each.Members.IsEmpty(); });
}

void UPTDungeonSubsystem::FinishRun(int32 Index, bool bWon)
{
	if (!Runs.IsValidIndex(Index))
	{
		return;
	}
	const FRun Run = Runs[Index];
	for (const TWeakObjectPtr<APTCreatureCharacter>& Each : Run.Alive)
	{
		if (APTCreatureCharacter* Creature = Each.Get())
		{
			Creature->Destroy();
		}
	}
	Runs.RemoveAt(Index);
	const auto NotifyPass = [&Run, bWon](APTPlayerController* Owner)
	{
		APTPlayerState* Player = Owner ? Owner->GetPlayerState<APTPlayerState>() : nullptr;
		if (bWon && Player)
		{
			Player->GetSeasonPass()->Notify(TEXT("Dungeon"), FName(*Run.EventId.ToString(EGuidFormats::Digits)));
		}
	};
	NotifyPass(Run.Player.Get());
	EndFor(Run.Player.Get(), Run.Return, Run.Dungeon, Run.Tier, Run.TierIndex, bWon);
	for (const FRunMember& Member : Run.Members)
	{
		NotifyPass(Member.Player.Get());
		EndFor(Member.Player.Get(), Member.Return, Run.Dungeon, Run.Tier, Run.TierIndex, bWon);
	}
}

void UPTDungeonSubsystem::EndFor(APTPlayerController* Owner, const FVector& Return, const FPTDungeonDef& Dungeon, const FPTDungeonTier& Tier, int32 TierIndex, bool bWon)
{
	if (Owner)
	{
		Owner->ClientDungeonRoom(FVector::ZeroVector, false);
	}
	APTPlayerState* PS = Owner ? Owner->GetPlayerState<APTPlayerState>() : nullptr;
	if (!PS)
	{
		return;
	}
	// Out of the room: the creature goes back to its ball, the trainer is itself again and stands where it went in.
	Owner->SetDirectControl(false);
	PTPartner::Recall(*PS);
	if (APawn* Body = Owner->GetPawn(); Body && FVector::DistSquared2D(Body->GetActorLocation(), Return) > FMath::Square(50.0))
	{
		Body->TeleportTo(Return, Body->GetActorRotation(), /*bIsATest*/ false, /*bNoCheck*/ false);
	}
	if (!bWon)
	{
		UE_LOG(LogPTGameplay, Log, TEXT("Dungeon: %s lost %s"), *PS->GetPlayerName(), *Dungeon.Id.ToString());
		Owner->ClientDungeonNotice(static_cast<uint8>(EPTDungeonNotice::Lost), Dungeon.Id, 0, Dungeon.Waves.Num(), 0, 0);
		return;
	}
	const FString Reason = FString::Printf(TEXT("dungeon %s"), *Dungeon.Id.ToString());
	if (Tier.RewardXp > 0)
	{
		PS->AddTrainerXp(Tier.RewardXp, *Reason);
	}
	// The energy is charged here, at the win: a lost run costs time, not energy (ADR-033).
	if (Tier.EnergyCost > 0 && !PS->SpendEnergy(Tier.EnergyCost))
	{
		PS->SpendEnergy(PS->GetEnergy()); // a staff run with less than the cost: what is left
	}
	int32 Mailed = 0;
	if (Tier.RewardItemCount > 0 && PS->GetInventory())
	{
		PS->GetInventory()->GrantItem(Tier.RewardItemId, Tier.RewardItemCount, FName(*Reason), &Mailed);
	}
	const UPTDungeonSettings* Settings = GetDefault<UPTDungeonSettings>();
	const UPTGrowthSettings* Growth = GetDefault<UPTGrowthSettings>();
	UPTRandomSubsystem* Random = UPTRandomSubsystem::Get(this);
	UPTInventoryComponent* Inventory = PS->GetInventory();
	const int32 ElementIndex = Growth->ElementOrder.IndexOfByKey(FName(*Dungeon.Element));
	const FString Subject = FString::Printf(TEXT("%s in %s difficulty %d"), *PS->GetPlayerName(), *Dungeon.Id.ToString(), TierIndex + 1);
	if (!Dungeon.Element.IsEmpty() && ElementIndex != INDEX_NONE && Inventory)
	{
		if (Tier.CubeCount > 0)
		{
			const bool bExtra = Random && Random->RollChance(TEXT("DungeonCubeExtra"), Tier.CubeExtraChance, Subject);
			const int32 CubeCount = Tier.CubeCount + (bExtra ? 1 : 0);
			const int32 CubeItemId = PTGrowth::CubeItemId(ElementIndex, TierIndex, Growth->FirstCubeItemId);
			Inventory->GrantItem(CubeItemId, CubeCount, FName(*Reason));
		}
		if (Random && Settings->StoneItemIds.Num() > 0 && Random->RollChance(TEXT("DungeonStone"), Tier.StoneChance, Subject))
		{
			const int32 StoneIndex = Random->RollRange(TEXT("DungeonStoneKind"), 0, Settings->StoneItemIds.Num() - 1, Subject);
			Inventory->GrantItem(Settings->StoneItemIds[StoneIndex], 1, FName(*Reason));
		}
	}
	UE_LOG(LogPTGameplay, Log, TEXT("Dungeon: %s cleared %s (xp %lld, item %d x%d, %d to the mail)"), *PS->GetPlayerName(), *Dungeon.Id.ToString(),
		Tier.RewardXp, Tier.RewardItemId, Tier.RewardItemCount, Mailed);
	Owner->ClientDungeonNotice(static_cast<uint8>(EPTDungeonNotice::Won), Dungeon.Id, Dungeon.Waves.Num(), Dungeon.Waves.Num(), Tier.RewardXp, Tier.RewardItemCount);
}

int32 PTEnergy::Current(int32 Stored, int32 StoredAtMinute, int32 NowMinute, int32 Max, int32 MinutesPerPoint)
{
	if (StoredAtMinute <= 0)
	{
		return Max;
	}
	const int32 Back = FMath::Max(NowMinute - StoredAtMinute, 0) / FMath::Max(MinutesPerPoint, 1);
	return FMath::Clamp(Stored + Back, 0, Max);
}

bool PTEnergy::Spend(int32& Stored, int32& StoredAtMinute, int32 Cost, int32 NowMinute, int32 Max, int32 MinutesPerPoint)
{
	const int32 Have = Current(Stored, StoredAtMinute, NowMinute, Max, MinutesPerPoint);
	if (Cost < 0 || Have < Cost)
	{
		return false;
	}
	// From full the clock starts now; otherwise the minutes already waited toward the next point still count.
	const int32 Step = FMath::Max(MinutesPerPoint, 1);
	const bool bWasFull = StoredAtMinute <= 0 || Have >= Max;
	StoredAtMinute = bWasFull ? NowMinute : NowMinute - (FMath::Max(NowMinute - StoredAtMinute, 0) % Step);
	Stored = Have - Cost;
	return true;
}

int32 PTEnergy::NowMinute()
{
	return static_cast<int32>(FDateTime::UtcNow().ToUnixTimestamp() / 60);
}
