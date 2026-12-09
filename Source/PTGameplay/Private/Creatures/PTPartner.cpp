// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTPartner.h"
#include "Combat/PTStatus.h"
#include "Attributes/PTManaSet.h"
#include "Attributes/PTVitalSet.h"
#include "Characters/PTCreatureCharacter.h"
#include "Combat/PTCombatLibrary.h"
#include "Creatures/PTCreatureDataSubsystem.h"
#include "Creatures/PTCreatureInstance.h"
#include "Creatures/PTCreatureSettings.h"
#include "Framework/PTPlayerController.h"
#include "Creatures/PTCreatureStats.h"
#include "Combat/PTCombatResolution.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Creatures/PTSpeciesData.h"
#include "Framework/PTPlayerState.h"
#include "PTGameplay.h"
#include "PTGameplayTags.h"
#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "NavigationSystem.h"

EPTReleaseCheck PTPartner::CheckRelease(bool bHasTrainerBody, bool bTrainerDead, bool bAlreadyOut,
	const FPTCreatureInstance* Record, int32 SpeciesMinTrainerLevel, int32 TrainerLevel)
{
	if (!bHasTrainerBody)
	{
		return EPTReleaseCheck::NoTrainer;
	}
	if (bTrainerDead)
	{
		return EPTReleaseCheck::TrainerDead;
	}
	if (bAlreadyOut)
	{
		return EPTReleaseCheck::AlreadyOut;
	}
	if (!Record || Record->CurrentHP <= 0.f)
	{
		return EPTReleaseCheck::NoConsciousCreature;
	}
	// Vol. 2 ch. 12.2: a level 8 trainer with a traded Creature006 can't use it.
	return TrainerLevel < SpeciesMinTrainerLevel ? EPTReleaseCheck::LevelTooLow : EPTReleaseCheck::Ok;
}

const TCHAR* PTPartner::LexToString(EPTPartnerNotice Notice)
{
	switch (Notice)
	{
	case EPTPartnerNotice::LevelTooLow: return TEXT("LevelTooLow");
	case EPTPartnerNotice::Fainted: return TEXT("Fainted");
	case EPTPartnerNotice::NoConsciousCreature: return TEXT("NoConsciousCreature");
	case EPTPartnerNotice::Staying: return TEXT("Staying");
	case EPTPartnerNotice::Following: return TEXT("Following");
	case EPTPartnerNotice::NoPartnerOut: return TEXT("NoPartnerOut");
	case EPTPartnerNotice::NeedPartnerFirst: return TEXT("NeedPartnerFirst");
	case EPTPartnerNotice::StarterAlreadyHave: return TEXT("StarterAlreadyHave");
	case EPTPartnerNotice::NeedSurf: return TEXT("NeedSurf");
	case EPTPartnerNotice::NeedRide: return TEXT("NeedRide");
	case EPTPartnerNotice::RideForbidden: return TEXT("RideForbidden");
	case EPTPartnerNotice::RideBusy: return TEXT("RideBusy");
	case EPTPartnerNotice::Riding: return TEXT("Riding");
	case EPTPartnerNotice::Flying: return TEXT("Flying");
	case EPTPartnerNotice::OnFoot: return TEXT("OnFoot");
	case EPTPartnerNotice::FishCast: return TEXT("FishCast");
	case EPTPartnerNotice::FishBite: return TEXT("FishBite");
	case EPTPartnerNotice::FishCaught: return TEXT("FishCaught");
	case EPTPartnerNotice::FishEscaped: return TEXT("FishEscaped");
	case EPTPartnerNotice::NeedRod: return TEXT("NeedRod");
	case EPTPartnerNotice::FishSpotTaken: return TEXT("FishSpotTaken");
	case EPTPartnerNotice::HeadbuttNothing: return TEXT("HeadbuttNothing");
	case EPTPartnerNotice::HeadbuttFell: return TEXT("HeadbuttFell");
	case EPTPartnerNotice::CitizenBought: return TEXT("CitizenBought");
	case EPTPartnerNotice::CitizenNoMoney: return TEXT("CitizenNoMoney");
	default: return TEXT("SwapCooldown");
	}
}

const TCHAR* PTPartner::LexToString(EPTReleaseCheck Check)
{
	switch (Check)
	{
	case EPTReleaseCheck::Ok: return TEXT("ok");
	case EPTReleaseCheck::NoTrainer: return TEXT("no trainer body");
	case EPTReleaseCheck::TrainerDead: return TEXT("the trainer is dead");
	case EPTReleaseCheck::AlreadyOut: return TEXT("a partner is already out");
	case EPTReleaseCheck::NoConsciousCreature: return TEXT("no conscious creature in the team");
	case EPTReleaseCheck::LevelTooLow: return TEXT("trainer level below the species' minimum");
	}
	return TEXT("?");
}

namespace
{
	/** The ball, the flash and the beam are cosmetic: a cue on the trainer's ASC (always relevant) to every client. */
	void ExecuteBallCue(APTPlayerState& Trainer, const FGameplayTag& Cue, const APTCreatureCharacter& Partner)
	{
		if (UAbilitySystemComponent* ASC = Trainer.GetAbilitySystemComponent())
		{
			FGameplayCueParameters Parameters;
			Parameters.Location = Partner.GetActorLocation();
			Parameters.RawMagnitude = Partner.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
			ASC->ExecuteGameplayCue(Cue, Parameters);
		}
	}
}

bool PTPartner::CanSwap(double Now, double LastSwapTime, float Cooldown, bool bFaintedSinceSwap)
{
	return bFaintedSinceSwap || Now - LastSwapTime >= Cooldown;
}

void PTPartner::Release(APlayerController& Player, TFunction<void(EPTReleaseCheck)> OnDone, const FGuid& InstanceId)
{
	APTPlayerState* PS = Player.GetPlayerState<APTPlayerState>();
	const UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(&Player);
	const FPTCreatureInstance* Lead = !Team ? nullptr : (InstanceId.IsValid() ? Team->FindRecord(InstanceId) : Team->FindFirstConscious());
	const APawn* Trainer = Player.GetPawn();
	// What can be decided before loading anything.
	const EPTReleaseCheck Early = CheckRelease(Trainer != nullptr, UPTCombatLibrary::IsDead(Trainer), PS && PS->GetActivePartner(), Lead, 0, 1);
	if (Early != EPTReleaseCheck::Ok || !Catalog || !PS)
	{
		OnDone(Early != EPTReleaseCheck::Ok ? Early : EPTReleaseCheck::NoTrainer);
		return;
	}
	const FPTCreatureInstance Record = *Lead;
	const FSoftClassPath BodyClass = GetDefault<UPTCreatureSettings>()->WildCreatureClass;

	// Asynchronous (rule 6): the species (for its minimum level) and the body class; at once if already loaded.
	Catalog->RequestSpecies({ Record.SpeciesId }, [WeakPlayer = TWeakObjectPtr<APlayerController>(&Player), Record, BodyClass, OnDone]()
	{
		UAssetManager::GetStreamableManager().RequestAsyncLoad(BodyClass, FStreamableDelegate::CreateLambda([WeakPlayer, Record, BodyClass, OnDone]()
		{
			APlayerController* PC = WeakPlayer.Get();
			APTPlayerState* State = PC ? PC->GetPlayerState<APTPlayerState>() : nullptr;
			UPTCreatureDataSubsystem* LoadedCatalog = PC ? UPTCreatureDataSubsystem::Get(PC) : nullptr;
			const UPTSpeciesData* Species = LoadedCatalog ? LoadedCatalog->FindLoadedSpecies(Record.SpeciesId) : nullptr;
			APawn* Trainer = PC ? PC->GetPawn() : nullptr;
			UClass* Class = BodyClass.ResolveClass();
			if (!State || !Species || !Class || !Class->IsChildOf<APTCreatureCharacter>())
			{
				OnDone(EPTReleaseCheck::NoTrainer);
				return;
			}
			// Again now that everything is loaded: the world may have moved on (a second press, a death).
			const UPTCreatureTeamComponent* CurrentTeam = State->GetCreatureTeam();
			const FPTCreatureInstance* Current = CurrentTeam ? CurrentTeam->FindRecord(Record.InstanceId) : nullptr;
			const EPTReleaseCheck Check = CheckRelease(Trainer != nullptr, UPTCombatLibrary::IsDead(Trainer), State->GetActivePartner() != nullptr,
				Current, Species->MinTrainerLevel, State->GetTrainerLevel());
			if (Check != EPTReleaseCheck::Ok)
			{
				OnDone(Check);
				return;
			}
			// Beside the trainer, on the navmesh.
			FVector Location = Trainer->GetActorLocation() + Trainer->GetActorRightVector() * GetDefault<UPTCreatureSettings>()->PartnerReleaseOffset;
			FNavLocation OnNav;
			const UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(PC->GetWorld());
			const float HalfHeight = Class->GetDefaultObject<APTCreatureCharacter>()->GetDefaultHalfHeight();
			if (Nav && Nav->ProjectPointToNavigation(Location, OnNav, FVector(200.f, 200.f, 300.f)))
			{
				Location = OnNav.Location + FVector(0.f, 0.f, HalfHeight + 5.f);
			}
			const FTransform Transform(Trainer->GetActorRotation(), Location);
			APTCreatureCharacter* Partner = PC->GetWorld()->SpawnActorDeferred<APTCreatureCharacter>(Class, Transform, nullptr, nullptr,
				ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
			if (!Partner)
			{
				OnDone(EPTReleaseCheck::NoTrainer);
				return;
			}
			Partner->SetPartnerOf(PC);
			Partner->InitFromRecord(*Current);
			Partner->FinishSpawning(Transform);
			State->SetActivePartner(Partner);
			if (APTPlayerController* Steering = Cast<APTPlayerController>(PC))
			{
				Steering->HandlePartnerReleased();
			}
			ExecuteBallCue(*State, PTTags::GameplayCue_Partner_Release, *Partner);
			UE_LOG(LogPTGameplay, Log, TEXT("%s released %s (%s)"), *State->GetPlayerName(), *Partner->GetName(), *Current->Describe());
			OnDone(EPTReleaseCheck::Ok);
		}));
	});
}

int32 PTPartner::HealRecords(UPTCreatureTeamComponent& Team, TFunctionRef<const UPTSpeciesData*(int32)> FindSpecies)
{
	int32 Healed = 0;
	// A copy: UpdateRecordVitals edits the replicated array.
	const TArray<FPTCreatureInstance> Records = Team.GetRecords();
	for (const FPTCreatureInstance& Record : Records)
	{
		if (const UPTSpeciesData* Species = FindSpecies(Record.SpeciesId))
		{
			float MaxHealth = 0.f;
			float MaxMana = 0.f;
			PTCreatureStats::ComputeMaxVitals(*Species, Record, MaxHealth, MaxMana);
			Healed += Team.UpdateRecordVitals(Record.InstanceId, MaxHealth, MaxMana) ? 1 : 0;
			Team.UpdateRecordStatuses(Record.InstanceId, {}); // a full heal ends what it carried in the ball
		}
	}
	return Healed;
}

bool PTPartner::HealTrainer(UAbilitySystemComponent* TrainerASC, bool bDead)
{
	if (!TrainerASC || bDead)
	{
		return false;
	}
	PTCombat::RestoreVitals(*TrainerASC);
	return true;
}

void PTPartner::HealTeam(APlayerController& Player)
{
	const APTPlayerState* PS = Player.GetPlayerState<APTPlayerState>();
	const UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(&Player);
	if (!Team || !Catalog || !Player.HasAuthority())
	{
		return;
	}
	TArray<int32> SpeciesIds;
	for (const FPTCreatureInstance& Record : Team->GetRecords())
	{
		SpeciesIds.AddUnique(Record.SpeciesId);
	}
	// Full vitals come from data (species x record layers): load the species first (at once if already in memory).
	Catalog->RequestSpecies(SpeciesIds, [WeakPlayer = TWeakObjectPtr<APlayerController>(&Player)]()
	{
		APlayerController* PC = WeakPlayer.Get();
		const APTPlayerState* State = PC ? PC->GetPlayerState<APTPlayerState>() : nullptr;
		UPTCreatureTeamComponent* TargetTeam = State ? State->GetCreatureTeam() : nullptr;
		UPTCreatureDataSubsystem* LoadedCatalog = PC ? UPTCreatureDataSubsystem::Get(PC) : nullptr;
		if (!TargetTeam || !LoadedCatalog)
		{
			return;
		}
		const int32 Healed = HealRecords(*TargetTeam, [LoadedCatalog](int32 SpeciesId) { return LoadedCatalog->FindLoadedSpecies(SpeciesId); });
		// The partner that is out and conscious: its body too (a fainted one is on its way back; its record is healed).
		APTCreatureCharacter* Partner = State->GetActivePartner();
		UAbilitySystemComponent* ASC = Partner && !UPTCombatLibrary::IsDead(Partner) ? Partner->GetAbilitySystemComponent() : nullptr;
		if (ASC)
		{
			PTCombat::RestoreVitals(*ASC);
		}
		// The trainer too: full HP through the same service. A dead trainer is not revived by it.
		const bool bTrainerHealed = HealTrainer(State->GetAbilitySystemComponent(), UPTCombatLibrary::IsDead(PC->GetPawn()) || !PC->GetPawn());
		UE_LOG(LogPTGameplay, Log, TEXT("%s: team healed (%d records%s%s)"), *State->GetPlayerName(), Healed, ASC ? TEXT(", the partner's body too") : TEXT(""),
			bTrainerHealed ? TEXT(", the trainer too") : TEXT(""));
	});
}

bool PTPartner::Recall(APTPlayerState& Trainer)
{
	APTCreatureCharacter* Partner = Trainer.GetActivePartner();
	if (!Partner)
	{
		return false;
	}
	// Book 6.1: the server writes the current HP back into the record before removing the body.
	const UAbilitySystemComponent* ASC = Partner->GetAbilitySystemComponent();
	const FPTCreatureInstance* Record = Partner->GetRecord();
	if (ASC && Record)
	{
		const float BodyHealth = UPTCombatLibrary::IsDead(Partner) ? 0.f : ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute());
		// On the record's own scale: the body's MaxHealth has the trainer's level in it, the record doesn't.
		const float Health = Partner->GetSpecies()
			? PTCreatureStats::ToRecordHealth(BodyHealth, ASC->GetNumericAttribute(UPTVitalSet::GetMaxHealthAttribute()), *Partner->GetSpecies(), *Record)
			: BodyHealth;
		if (UPTCreatureTeamComponent* Team = Trainer.GetCreatureTeam())
		{
			Team->UpdateRecordVitals(Record->InstanceId, Health, ASC->GetNumericAttribute(UPTManaSet::GetManaAttribute()));
			// Its statuses go into the ball with it, their clocks stopped (the owner, 18/10).
			Team->UpdateRecordStatuses(Record->InstanceId, PTStatus::CaptureStored(*ASC));
		}
		UE_LOG(LogPTGameplay, Log, TEXT("%s recalled %s (HP %.0f written back)"), *Trainer.GetPlayerName(), *Partner->GetName(), Health);
	}
	// Direct control ends with the creature: the trainer comes back where it stood (masmorras.md).
	if (APTPlayerController* Owner = Cast<APTPlayerController>(Trainer.GetOwner()); Owner && Owner->GetSteeredCreature() == Partner)
	{
		// The trainer comes out of it; the wish stays, so the next creature released is steered (a swap, a faint).
		const bool bWanted = Owner->WantsDirectControl();
		Owner->SetDirectControl(false);
		if (bWanted)
		{
			Owner->KeepDirectControlWish();
		}
	}
	ExecuteBallCue(Trainer, PTTags::GameplayCue_Partner_Recall, *Partner);
	Trainer.SetActivePartner(nullptr);
	Partner->Destroy();
	return true;
}
