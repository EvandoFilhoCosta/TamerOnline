// Copyright TamerOnline. All Rights Reserved.

#include "Framework/PTGameMode.h"
#include "SeasonPass/PTSeasonPass.h"
#include "Economy/PTMarket.h"
#include "Social/PTGuild.h"
#include "Interaction/PTNpcActor.h"
#include "Creatures/PTCreatureVariants.h"
#include "Trainers/PTTrainerBattle.h"
#include "Quests/PTQuests.h"
#include "Social/PTSocial.h"
#include "Creatures/PTMoveUpgrades.h"
#include "Attributes/PTVitalSet.h"
#include "Combat/PTKillCredit.h"
#include "Progression/PTProgression.h"
#include "Characters/PTCreatureCharacter.h"
#include "Characters/PTTrainerCharacter.h"
#include "Creatures/PTCreatureSettings.h"
#include "Creatures/PTCreatureDataSubsystem.h"
#include "Creatures/PTCreatureStats.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Creatures/PTPartner.h"
#include "Creatures/PTStarter.h"
#include "Creatures/PTSpeciesData.h"
#include "Combat/PTCombatResolution.h"
#include "Appearance/PTAppearanceSettings.h"
#include "Combat/PTCombatSettings.h"
#include "Emote/PTEmoteComponent.h"
#include "Events/PTGameplayEventSubsystem.h"
#include "PTGameplayTags.h"
#include "AbilitySystemComponent.h"
#include "TimerManager.h"
#include "Framework/PTGameState.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "Framework/PTPersistence.h"
#include "PTGameplay.h"
#include "Progression/PTProgressionSettings.h"
#include "Staff/PTStaff.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/Pawn.h"

APTGameMode::APTGameMode()
{
	PrimaryActorTick.bCanEverTick = false;

	GameStateClass = APTGameState::StaticClass();
	PlayerControllerClass = APTPlayerController::StaticClass();
	PlayerStateClass = APTPlayerState::StaticClass();
}

void APTGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	// Small assets, loaded once per process before anyone joins, so a join never waits for a load (the getters keep them).
	const UPTProgressionSettings* Progression = GetDefault<UPTProgressionSettings>();
	Progression->GetTrainerBaseStats();
	Progression->GetTrainerLevelCurve();
	GetDefault<UPTAppearanceSettings>()->GetCatalog();
}

void APTGameMode::BeginPlay()
{
	Super::BeginPlay();
	if (IPTPersistence* Store = IPTPersistence::Find(this); Store && GetNetMode() != NM_Standalone)
	{
		Store->ServerStarted(*GetWorld());
	}
	if (UPTGameplayEventSubsystem* Events = UPTGameplayEventSubsystem::Get(this))
	{
		DefeatedHandle = Events->OnDefeated().AddUObject(this, &ThisClass::HandleDefeated);
	}
}

void APTGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UPTGameplayEventSubsystem* Events = UPTGameplayEventSubsystem::Get(this))
	{
		Events->OnDefeated().Remove(DefeatedHandle);
	}
	Super::EndPlay(EndPlayReason);
}

void APTGameMode::HandleDefeated(const FPTDefeatedEvent& Event)
{
	if (APTCreatureCharacter* Creature = Cast<APTCreatureCharacter>(Event.Victim.Get()))
	{
		HandleCreatureFainted(*Creature, Event);
		return;
	}
	APTTrainerCharacter* Trainer = Cast<APTTrainerCharacter>(Event.Victim.Get());
	AController* Controller = Trainer ? Trainer->GetController() : nullptr;
	UAbilitySystemComponent* ASC = Trainer ? Trainer->GetAbilitySystemComponent() : nullptr;
	if (!Controller || !ASC || ASC->HasMatchingGameplayTag(PTTags::State_Dead))
	{
		return;
	}

	// Replicated to everyone (owner included): every machine stops the body and plays the death pose (APTCharacterBase).
	ASC->AddLooseGameplayTag(PTTags::State_Dead, 1, EGameplayTagReplicationState::TagOnly);
	if (UPTEmoteComponent* Emote = Trainer->GetEmote())
	{
		Emote->ServerStopEmote();
	}
	UE_LOG(LogPTGameplay, Log, TEXT("%s died (attacker %s); respawn in %.1f s"), *GetNameSafe(Controller->PlayerState),
		Event.Attacker.IsValid() ? *Event.Attacker->GetName() : TEXT("world"), GetDefault<UPTCombatSettings>()->RespawnDelay);

	// What a faint costs: a part of the experience inside the level. Never the level, an item, money or a creature.
	int64 XpLost = 0;
	if (APTPlayerState* PS = Controller->GetPlayerState<APTPlayerState>())
	{
		const int64 Before = PS->GetTrainerXp();
		const int64 After = PTProgression::XpAfterFaint(Before, GetDefault<UPTProgressionSettings>()->FaintXpLossFraction);
		XpLost = Before - After;
		if (XpLost > 0)
		{
			PS->SetTrainerXp(After);
			UE_LOG(LogPTGameplay, Log, TEXT("%s lost %lld experience by fainting (%lld left in the level)"), *GetNameSafe(PS), XpLost, After);
		}
	}
	if (APTPlayerController* Player = Cast<APTPlayerController>(Controller))
	{
		Player->ClientTrainerFainted(XpLost, GetDefault<UPTCombatSettings>()->RespawnDelay);
	}

	FTimerHandle Timer;
	GetWorldTimerManager().SetTimer(Timer, FTimerDelegate::CreateUObject(this, &ThisClass::RespawnTrainer, TWeakObjectPtr<AController>(Controller)),
		FMath::Max(GetDefault<UPTCombatSettings>()->RespawnDelay, UE_KINDA_SMALL_NUMBER), false);
}

void APTGameMode::RespawnTrainer(TWeakObjectPtr<AController> WeakController)
{
	AController* Controller = WeakController.Get();
	APTPlayerState* PS = Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
	UAbilitySystemComponent* ASC = PS ? PS->GetAbilitySystemComponent() : nullptr;
	if (!ASC)
	{
		return; // logged out while dead
	}

	// The old body goes first; the record (PlayerState, ASC) stays.
	if (APawn* OldBody = Controller->GetPawn())
	{
		OldBody->Destroy();
	}
	ASC->RemoveLooseGameplayTag(PTTags::State_Dead, 1, EGameplayTagReplicationState::TagOnly);
	ASC->RemoveActiveEffectsWithGrantedTags(FGameplayTagContainer(PTTags::State_InCombat));
	PTCombat::RestoreVitals(*ASC);

	if (const AActor* Center = FindRespawnCenter(Controller))
	{
		// In front of who healed it, a little above the floor (the body settles on it).
		const float Distance = GetDefault<UPTCombatSettings>()->RespawnCenterDistance;
		const FVector Spot = Center->GetActorLocation() + Center->GetActorForwardVector().GetSafeNormal2D() * Distance + FVector(0.0, 0.0, 100.0);
		RestartPlayerAtTransform(Controller, FTransform(FRotator(0.0, (Center->GetActorLocation() - Spot).Rotation().Yaw, 0.0), Spot));
		UE_LOG(LogPTGameplay, Log, TEXT("%s respawned at %s (its last healing place)"), *GetNameSafe(PS), *Center->GetName());
		return;
	}
	RestartPlayerAtPlayerStart(Controller, FindRespawnPoint(Controller));
	UE_LOG(LogPTGameplay, Log, TEXT("%s respawned"), *GetNameSafe(PS));
}

const TCHAR* const APTGameMode::CenterFlagPrefix = TEXT("center.");

FName APTGameMode::MakeCenterFlag(const FString& MapName, FName ActorName)
{
	return FName(*FString::Printf(TEXT("%s%s.%s"), CenterFlagPrefix, *MapName, *ActorName.ToString()));
}

FName APTGameMode::FindCenterActor(const TSet<FName>& Flags, const FString& MapName)
{
	const FString Wanted = FString::Printf(TEXT("%s%s."), CenterFlagPrefix, *MapName);
	for (const FName Flag : Flags)
	{
		const FString Text = Flag.ToString();
		if (Text.StartsWith(Wanted) && Text.Len() > Wanted.Len())
		{
			return FName(*Text.RightChop(Wanted.Len()));
		}
	}
	return NAME_None;
}

TSet<FName> APTGameMode::WithCenter(const TSet<FName>& Flags, FName NewCenter)
{
	TSet<FName> Result;
	for (const FName Flag : Flags)
	{
		if (!Flag.ToString().StartsWith(CenterFlagPrefix))
		{
			Result.Add(Flag);
		}
	}
	Result.Add(NewCenter);
	return Result;
}

void APTGameMode::NoteHealedAt(APlayerController& Player, const AActor& Healer)
{
	APTPlayerState* PS = Player.GetPlayerState<APTPlayerState>();
	if (!PS || !HasAuthority())
	{
		return;
	}
	const FString MapName = FPackageName::GetShortName(UWorld::RemovePIEPrefix(GetWorld()->GetOutermost()->GetName()));
	const FName Flag = MakeCenterFlag(MapName, Healer.GetFName());
	if (PS->HasCharacterFlag(Flag))
	{
		return;
	}
	for (const FName Old : PS->GetCharacterFlags().Array())
	{
		if (Old.ToString().StartsWith(CenterFlagPrefix))
		{
			PS->ClearCharacterFlag(Old);
		}
	}
	PS->SetCharacterFlag(Flag);
	UE_LOG(LogPTGameplay, Log, TEXT("%s now comes back at %s after a faint"), *PS->GetPlayerName(), *Flag.ToString());
}

AActor* APTGameMode::FindRespawnCenter(const AController* Player) const
{
	const APTPlayerState* PS = Player ? Player->GetPlayerState<APTPlayerState>() : nullptr;
	if (!PS)
	{
		return nullptr;
	}
	const FString MapName = FPackageName::GetShortName(UWorld::RemovePIEPrefix(GetWorld()->GetOutermost()->GetName()));
	const FName ActorName = FindCenterActor(PS->GetCharacterFlags(), MapName);
	for (TActorIterator<APTNpcActor> It(GetWorld()); !ActorName.IsNone() && It; ++It)
	{
		if (It->GetFName() == ActorName)
		{
			return *It;
		}
	}
	return nullptr; // none on this map, or the healer is gone: the map's own start
}

AActor* APTGameMode::FindRespawnPoint(AController* Player)
{
	return ChoosePlayerStart(Player);
}

void APTGameMode::PreLoginAsync(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, const FOnPreLoginCompleteDelegate& OnComplete)
{
	IPTPersistence* Store = IPTPersistence::Find(this);
	if (!Store)
	{
		Super::PreLoginAsync(Options, Address, UniqueId, OnComplete);
		return;
	}
	Store->AdmitPlayer(Options, [WeakThis = TWeakObjectPtr<ThisClass>(this), Options, Address, UniqueId, OnComplete](const FString& Error)
	{
		if (ThisClass* Self = WeakThis.Get())
		{
			Self->FinishPreLogin(Error, Options, Address, UniqueId, OnComplete);
		}
	});
}

void APTGameMode::FinishPreLogin(const FString& Error, FString Options, FString Address, FUniqueNetIdRepl UniqueId, FOnPreLoginCompleteDelegate OnComplete)
{
	if (!Error.IsEmpty())
	{
		UE_LOG(LogPTGameplay, Warning, TEXT("A player from %s was refused: %s"), *Address, *Error);
		OnComplete.ExecuteIfBound(Error);
		return;
	}
	Super::PreLoginAsync(Options, Address, UniqueId, OnComplete);
}

FString APTGameMode::InitNewPlayer(APlayerController* NewPlayerController, const FUniqueNetIdRepl& UniqueId, const FString& Options, const FString& Portal)
{
	const FString Error = Super::InitNewPlayer(NewPlayerController, UniqueId, Options, Portal);
	if (IPTPersistence* Store = IPTPersistence::Find(this); Store && NewPlayerController && Error.IsEmpty())
	{
		Store->PlayerJoined(*NewPlayerController, Options);
	}
	return Error;
}

void APTGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	APTPlayerState* PS = NewPlayer ? NewPlayer->GetPlayerState<APTPlayerState>() : nullptr;
	if (!PS)
	{
		return;
	}
	// The Market: unconfirmed escrows of a stored character are settled with the record, then what is owed comes.
	if (UPTMarketSubsystem* Market = UPTMarketSubsystem::Get(this); Market && Cast<APTPlayerController>(NewPlayer))
	{
		Market->PlayerJoined(*Cast<APTPlayerController>(NewPlayer));
	}
	if (UPTExchangeSubsystem* Exchange = UPTExchangeSubsystem::Get(this); Exchange && Cast<APTPlayerController>(NewPlayer))
	{
		Exchange->PlayerJoined(*Cast<APTPlayerController>(NewPlayer));
	}
	// Development only (always None in Shipping): the dev role wins; a stored character otherwise keeps its account's role.
	const EPTStaffRole DevRole = GetDefault<UPTStaffSettings>()->GetDevStaffRole();
	const bool bStored = PS->GetCharacterId().IsValid();
	if (!bStored || DevRole != EPTStaffRole::None)
	{
		PS->SetStaffRole(DevRole);
	}
	if (DevRole != EPTStaffRole::None)
	{
		UE_LOG(LogPTGameplay, Log, TEXT("%s logged in with dev staff role %s"), *PS->GetPlayerName(), *UEnum::GetValueAsString(DevRole));
	}
	if (bStored)
	{
		// The body this character left behind in combat (a dropped connection) goes: there is only one of it.
		const FName LingerTag = APTPlayerController::MakeLingerTag(PS->GetCharacterId());
		for (TActorIterator<APTTrainerCharacter> It(GetWorld()); It; ++It)
		{
			if (It->ActorHasTag(LingerTag))
			{
				It->Destroy();
			}
		}
		// A stored character is what the backend says, even with no creature at all (it picks its first one in the game).
		// It comes back where it was saved, when that was on this map.
		if (APawn* Body = NewPlayer->GetPawn(); Body && PS->GetSavedSpot().IsSet())
		{
			// Only where there still is ground: a map that was rebuilt (a room that no longer exists) must not drop the
			// character into nothing. Without ground it stays at the start it was given.
			const FVector Spot = PS->GetSavedSpot().GetValue();
			FHitResult Ground;
			if (GetWorld()->LineTraceSingleByChannel(Ground, Spot + FVector(0.0, 0.0, 100.0), Spot - FVector(0.0, 0.0, 1000.0), ECC_WorldStatic))
			{
				Body->TeleportTo(Spot, Body->GetActorRotation(), /*bIsATest*/ false, /*bNoCheck*/ false);
			}
			else
			{
				UE_LOG(LogPTGameplay, Warning, TEXT("%s: no ground at the saved place %s; it starts at the map's start"), *PS->GetPlayerName(), *Spot.ToCompactString());
			}
		}
		return;
	}
	GiveDevStarter(*PS);
}

AActor* APTGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	TArray<APlayerStart*> Starts;
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		Starts.Add(*It);
	}
	if (Starts.IsEmpty())
	{
		return Super::ChoosePlayerStart_Implementation(Player);
	}

	const UClass* PawnClass = GetDefaultPawnClassForController(Player);
	const APawn* PawnToFit = PawnClass ? PawnClass->GetDefaultObject<APawn>() : nullptr;

	// Walk the list from the cursor and take the first start with no pawn standing on it.
	for (int32 Offset = 0; Offset < Starts.Num(); ++Offset)
	{
		APlayerStart* Start = Starts[(NextPlayerStartIndex + Offset) % Starts.Num()];
		const bool bBlocked = PawnToFit && GetWorld()->EncroachingBlockingGeometry(PawnToFit, Start->GetActorLocation(), Start->GetActorRotation());
		if (!bBlocked)
		{
			NextPlayerStartIndex = (NextPlayerStartIndex + Offset + 1) % Starts.Num();
			return Start;
		}
	}

	APlayerStart* Fallback = Starts[NextPlayerStartIndex % Starts.Num()];
	NextPlayerStartIndex = (NextPlayerStartIndex + 1) % Starts.Num();
	UE_LOG(LogPTGameplay, Warning, TEXT("All %d PlayerStarts are occupied; spawning on %s anyway"), Starts.Num(), *Fallback->GetName());
	return Fallback;
}

void APTGameMode::HandleCreatureFainted(APTCreatureCharacter& Creature, const FPTDefeatedEvent& Event)
{
	UAbilitySystemComponent* ASC = Creature.GetAbilitySystemComponent();
	if (!ASC || ASC->HasMatchingGameplayTag(PTTags::State_Dead))
	{
		return;
	}
	if (Creature.IsPartner())
	{
		// Book 6.1: the partner faints, then goes back to its ball by itself; its record keeps HP 0 until healed.
		ASC->AddLooseGameplayTag(PTTags::State_Dead, 1, EGameplayTagReplicationState::TagOnly);
		const AController* TrainerController = Cast<AController>(Creature.GetOwner());
		APTPlayerState* Trainer = TrainerController ? TrainerController->GetPlayerState<APTPlayerState>() : nullptr;
		if (Trainer)
		{
			Trainer->NotePartnerFainted(); // the next swap needs no cooldown (equipe.md §2)
		}
		const float RecallDelay = GetDefault<UPTCreatureSettings>()->PartnerFaintRecallDelay;
		UE_LOG(LogPTGameplay, Log, TEXT("%s's partner %s fainted; back to its ball in %.1f s"), *GetNameSafe(Trainer), *Creature.GetName(), RecallDelay);
		FTimerHandle RecallTimer;
		GetWorldTimerManager().SetTimer(RecallTimer, FTimerDelegate::CreateWeakLambda(this, [WeakTrainer = TWeakObjectPtr<APTPlayerState>(Trainer), WeakPartner = TWeakObjectPtr<APTCreatureCharacter>(&Creature)]()
		{
			APTPlayerState* State = WeakTrainer.Get();
			if (State && State->GetActivePartner() == WeakPartner.Get())
			{
				PTPartner::Recall(*State);
			}
		}), FMath::Max(RecallDelay, UE_KINDA_SMALL_NUMBER), false);
		return;
	}
	// Replicated to everyone: every client plays Faint, then FaintLoop, and the glow that follows HP dims (§10).
	ASC->AddLooseGameplayTag(PTTags::State_Dead, 1, EGameplayTagReplicationState::TagOnly);
	const float Delay = GetDefault<UPTCreatureSettings>()->FaintDespawnDelay;
	UE_LOG(LogPTGameplay, Log, TEXT("%s (species %d) fainted (attacker %s); removed in %.1f s"), *Creature.GetName(), Creature.GetSpeciesId(),
		Event.Attacker.IsValid() ? *Event.Attacker->GetName() : TEXT("world"), Delay);

	if (PTCreatureVariants::IsTrainerTeam(Creature.GetVariant()))
	{
		// A trainer's creature: what the fight pays is the trainer's reward (PTTrainerBattle), and the body just leaves.
		RemoveBodyAfter(Creature, GetDefault<UPTTrainerSettings>()->BodySeconds);
		return;
	}
	GrantKillXp(Creature);
	// Quests: who owns the defeat (F10) defeated one of this species.
	if (const UPTKillCreditSubsystem* Credit = UPTKillCreditSubsystem::Get(this))
	{
		const APTPlayerState* Winner = Cast<APTPlayerState>(Credit->GetOwner(&Creature));
		if (Winner && Winner->GetQuests())
		{
			Winner->GetQuests()->Notify(EPTQuestGoal::Defeat, FName(*FString::FromInt(Creature.GetSpeciesId())));
			Winner->GetSeasonPass()->Notify(TEXT("Defeat"), PTSeasonPass::DefeatId(Creature));
		}
	}

	// The body stays to be looted and captured (Vol. 2 ch. 10), then goes; a spawn zone (if it owns this creature)
	// replaces it on its own clock (APTSpawnZone).
	RemoveBodyAfter(Creature, Delay);
}

void APTGameMode::GrantKillXp(APTCreatureCharacter& Victim)
{
	const UPTProgressionSettings* Settings = GetDefault<UPTProgressionSettings>();
	const UPTKillCreditSubsystem* Credit = UPTKillCreditSubsystem::Get(this);
	APTPlayerState* Winner = Settings->bKillXp && Credit ? Cast<APTPlayerState>(Credit->GetOwner(&Victim)) : nullptr;
	const UAbilitySystemComponent* ASC = Victim.GetAbilitySystemComponent();
	if (!Winner || !ASC)
	{
		return; // nobody owns the defeat (the world did it), or experience is off
	}
	// The owner of the defeat (F10) gets the experience; so does the creature it has out, in its own record.
	// In a party the experience is split among the members who are near the defeat (social.md §3); far ones take none.
	const int64 FullXp = PTProgression::KillXp(ASC->GetNumericAttribute(UPTVitalSet::GetMaxHealthAttribute()), Settings->KillXpPerMaxHealth);
	TArray<APTPlayerState*> Sharers = {Winner};
	if (const UPTSocialSubsystem* Social = GetWorld()->GetSubsystem<UPTSocialSubsystem>())
	{
		Sharers = Social->GetXpSharers(*Winner, Victim.GetActorLocation());
	}
	const int64 Xp = PTSocial::ShareXp(FullXp, Sharers.Num(), GetDefault<UPTSocialSettings>()->ShareBonusPerMember);
	for (APTPlayerState* Mate : Sharers)
	{
		if (Mate != Winner)
		{
			Mate->AddTrainerXp(Xp, TEXT("party defeat"));
		}
	}
	Winner->AddTrainerXp(Xp, TEXT("defeat"));
	UPTCreatureTeamComponent* Team = Winner->GetCreatureTeam();
	const FPTCreatureInstance* Out = Team ? Team->FindRecord(Winner->GetActiveInstanceId()) : nullptr;
	if (Out)
	{
		FPTCreatureInstance Record = *Out;
		const int32 Points = PTProgression::MovePointsEarned(Record.Xp, Record.Xp + Xp, Settings->CreatureXpPerMovePoint);
		Record.Xp += Xp;
		Record.BonusMovePoints = static_cast<uint16>(FMath::Min<int32>(Record.BonusMovePoints + Points, GetDefault<UPTMoveUpgradeSettings>()->MaxBonusPoints));
		Team->ReplaceRecord(Record);
	}
}

void APTGameMode::RemoveBodyAfter(APTCreatureCharacter& Creature, float Delay)
{
	FTimerHandle Timer;
	GetWorldTimerManager().SetTimer(Timer, FTimerDelegate::CreateWeakLambda(&Creature, [this, &Creature]()
	{
		if (Creature.IsBeingCaptured())
		{
			RemoveBodyAfter(Creature, 1.f); // a ball is on it: the capture decides what happens to the body
			return;
		}
		Creature.Destroy();
	}), FMath::Max(Delay, UE_KINDA_SMALL_NUMBER), false);
}

void APTGameMode::GiveDevStarter(APTPlayerState& Player)
{
#if !UE_BUILD_SHIPPING
	// M2 decision 3: before capture exists, a trainer with an empty team gets one creature (never in Shipping).
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	const int32 SpeciesId = Settings->DevStarterSpecies;
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(this);
	const UPTCreatureTeamComponent* Team = Player.GetCreatureTeam();
	const FString MapName = FPackageName::GetShortName(UWorld::RemovePIEPrefix(GetWorld()->GetOutermost()->GetName()));
	if (!PTStarter::ShouldGiveDevStarter(Settings->StartingCreatureMode, Settings->DevStarterMaps, MapName, Player.GetCharacterId().IsValid())
		|| SpeciesId <= 0 || !Catalog || !Team || Team->Num() > 0 || !Catalog->HasSpecies(SpeciesId))
	{
		return;
	}
	Catalog->RequestSpecies({ SpeciesId }, [WeakPlayer = TWeakObjectPtr<APTPlayerState>(&Player), SpeciesId, WeakThis = TWeakObjectPtr<ThisClass>(this)]()
	{
		APTPlayerState* State = WeakPlayer.Get();
		UPTCreatureDataSubsystem* LoadedCatalog = WeakThis.IsValid() ? UPTCreatureDataSubsystem::Get(WeakThis.Get()) : nullptr;
		const UPTSpeciesData* Species = LoadedCatalog ? LoadedCatalog->FindLoadedSpecies(SpeciesId) : nullptr;
		UPTCreatureTeamComponent* TargetTeam = State ? State->GetCreatureTeam() : nullptr;
		if (Species && TargetTeam && TargetTeam->Num() == 0)
		{
			const FPTCreatureInstance Record = PTCreatureStats::MakeNewRecord(*Species, EPTPotentialTier::Regular, EPTCreatureOrigin::Debug);
			TargetTeam->AddCreature(Record);
			UE_LOG(LogPTGameplay, Log, TEXT("%s got the dev starter %s"), *State->GetPlayerName(), *Record.Describe());
		}
	});
#endif
}

void APTGameMode::Logout(AController* Exiting)
{
	// A partner never outlives its trainer's session (its record is written back first).
	if (APTPlayerState* PS = Exiting ? Exiting->GetPlayerState<APTPlayerState>() : nullptr)
	{
		PTPartner::Recall(*PS);
		if (IPTPersistence* Store = IPTPersistence::Find(this))
		{
			Store->PlayerLeaving(*Exiting);
		}
	}
	Super::Logout(Exiting);
}
