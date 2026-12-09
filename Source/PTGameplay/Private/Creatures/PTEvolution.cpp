// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTEvolution.h"
#include "Creatures/PTCreatureSettings.h"
#include "AbilitySystemComponent.h"
#include "Characters/PTCreatureCharacter.h"
#include "Combat/PTCombatLibrary.h"
#include "Components/CapsuleComponent.h"
#include "Creatures/PTCreatureDataSubsystem.h"
#include "Creatures/PTDexComponent.h"
#include "Creatures/PTGrowth.h"
#include "Creatures/PTCreatureStats.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Creatures/PTPartner.h"
#include "Creatures/PTSpeciesData.h"
#include "Events/PTGameplayEventSubsystem.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "Items/PTInventoryComponent.h"
#include "Items/PTItemCatalog.h"
#include "PTGameplay.h"
#include "PTGameplayTags.h"

const FPTEvolution* PTEvolution::FindEvolution(const UPTSpeciesData& Species, int32 ItemId)
{
	return Species.Evolutions.FindByPredicate([ItemId](const FPTEvolution& Evolution)
	{
		return Evolution.ToSpeciesId != 0 && Evolution.RequiredItemId == ItemId;
	});
}

EPTEvolveResult PTEvolution::Check(const FPTEvolveRequest& Request)
{
	if (!Request.bHasRecord)
	{
		return EPTEvolveResult::Invalid;
	}
	if (!Request.Evolution || !Request.bTargetKnown)
	{
		return EPTEvolveResult::NothingToEvolve;
	}
	if (Request.bInCombat)
	{
		return EPTEvolveResult::InCombat;
	}
	if (Request.TrainerLevel < Request.Evolution->MinTrainerLevel)
	{
		return EPTEvolveResult::LevelTooLow;
	}
	return Request.bMeetsGrowth ? EPTEvolveResult::Evolved : EPTEvolveResult::NeedsGrowth;
}

void PTEvolution::Apply(FPTCreatureInstance& Record, const UPTSpeciesData& From, const UPTSpeciesData& To)
{
	float OldHealth = 0.f;
	float OldMana = 0.f;
	PTCreatureStats::ComputeMaxVitals(From, Record, OldHealth, OldMana);
	Record.SpeciesId = static_cast<uint16>(To.SpeciesId);

	// The moves it had stay where they were if the new species knows them; the new species' starting moves fill the rest.
	const auto Knows = [&To](uint16 MoveId) { return To.Moves.ContainsByPredicate([MoveId](const FPTSpeciesMove& Move) { return Move.MoveId == MoveId; }); };
	for (uint16& MoveId : Record.EquippedMoves)
	{
		MoveId = MoveId != 0 && Knows(MoveId) ? MoveId : 0;
	}
	for (const uint16 Starting : To.GetStartingMoves())
	{
		bool bEquipped = false;
		uint16* Empty = nullptr;
		for (uint16& MoveId : Record.EquippedMoves)
		{
			bEquipped |= MoveId == Starting;
			Empty = !Empty && MoveId == 0 ? &MoveId : Empty;
		}
		if (!bEquipped && Empty)
		{
			*Empty = Starting;
		}
	}

	// The bars keep their fill: the same fraction of the new maximums.
	float NewHealth = 0.f;
	float NewMana = 0.f;
	PTCreatureStats::ComputeMaxVitals(To, Record, NewHealth, NewMana);
	Record.CurrentHP = OldHealth > 0.f ? FMath::Clamp(Record.CurrentHP / OldHealth, 0.f, 1.f) * NewHealth : NewHealth;
	Record.CurrentMP = OldMana > 0.f ? FMath::Clamp(Record.CurrentMP / OldMana, 0.f, 1.f) * NewMana : NewMana;
}

namespace
{
	/** The second half of TryEvolve: every species involved is loaded. */
	void Finish(APTPlayerController& Player, const FGuid& ItemInstanceId, const FGuid& CreatureId, int32 ItemId,
		const TFunction<void(EPTEvolveResult, int32, int32)>& OnDone)
	{
		APTPlayerState* PS = Player.GetPlayerState<APTPlayerState>();
		// The record is in the team or, since 2026-10-14, in the creature depot (it evolves there, never comes out).
		UPTCreatureTeamComponent* TeamOnly = PS ? PS->GetCreatureTeam() : nullptr;
		UPTCreatureTeamComponent* DepotOnly = PS ? PS->GetCreatureDepot() : nullptr;
		UPTCreatureTeamComponent* Team = TeamOnly && TeamOnly->FindRecord(CreatureId) ? TeamOnly
			: DepotOnly && DepotOnly->FindRecord(CreatureId) ? DepotOnly : TeamOnly;
		UPTInventoryComponent* Inventory = PS ? PS->GetInventory() : nullptr;
		UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(&Player);
		const FPTCreatureInstance* Current = Team ? Team->FindRecord(CreatureId) : nullptr;
		const UPTSpeciesData* From = Current && Catalog ? Catalog->FindLoadedSpecies(Current->SpeciesId) : nullptr;
		const int32 FromId = Current ? Current->SpeciesId : 0;
		FPTEvolveRequest Request;
		Request.bHasRecord = Current != nullptr && Inventory != nullptr;
		Request.Evolution = From ? PTEvolution::FindEvolution(*From, ItemId) : nullptr;
		const UPTSpeciesData* To = Request.Evolution ? Catalog->FindLoadedSpecies(Request.Evolution->ToSpeciesId) : nullptr;
		Request.bTargetKnown = To != nullptr;
		Request.TrainerLevel = PS ? PS->GetTrainerLevel() : 1;
		const UPTGrowthSettings* Growth = GetDefault<UPTGrowthSettings>();
		const int32 TargetStage = To ? GetDefault<UPTDexSettings>()->GetStage(To->SpeciesId) : 1;
		Request.bMeetsGrowth = Current && PTGrowth::CanEvolve(Current->GrowthStep, TargetStage, Growth->EvolveSteps, Growth->bEvolutionNeedsGrowth);
		APTCreatureCharacter* Partner = PS ? PS->GetActivePartner() : nullptr;
		const bool bIsOut = Partner && Partner->GetRecord() && Partner->GetRecord()->InstanceId == CreatureId;
		Request.bInCombat = UPTCombatLibrary::IsInCombat(Player.GetPawn()) || (bIsOut && UPTCombatLibrary::IsInCombat(Partner));
		const EPTEvolveResult Verdict = PTEvolution::Check(Request);
		const int32 ToId = To ? To->SpeciesId : 0;
		if (Verdict != EPTEvolveResult::Evolved)
		{
			OnDone(Verdict, FromId, ToId);
			return;
		}
		// The stone is consumed only now that nothing can refuse the evolution any more.
		if (ItemInstanceId.IsValid() && Inventory->RemoveItem(ItemInstanceId, 1) != EPTItemResult::Ok)
		{
			OnDone(EPTEvolveResult::Invalid, FromId, ToId);
			return;
		}
		// A creature that is out stays out while it glows (the cue below), then goes back to its ball (its bars are
		// written to the record) and comes out again as the new species (EvolveRevealSeconds, at the end).
		const APawn* TrainerPawn = Player.GetPawn();
		FVector Spot = TrainerPawn ? TrainerPawn->GetActorLocation() : FVector::ZeroVector;
		float HalfHeight = 60.f;
		if (bIsOut)
		{
			Spot = Partner->GetActorLocation();
			HalfHeight = Partner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		}
		const FPTCreatureInstance* Stored = Team->FindRecord(CreatureId);
		if (!Stored)
		{
			OnDone(EPTEvolveResult::Invalid, FromId, ToId);
			return;
		}
		FPTCreatureInstance Record = *Stored;
		PTEvolution::Apply(Record, *From, *To);
		Team->ReplaceRecord(Record);
		UE_LOG(LogPTGameplay, Log, TEXT("Evolution: %s's %s evolved from species %d to %d (item %d, trainer level %d)"), *PS->GetPlayerName(), *Record.Describe(),
			FromId, ToId, ItemId, Request.TrainerLevel);

		// For the eye (provisional): a flash where the creature is, on every client that sees the trainer.
		if (UAbilitySystemComponent* TrainerASC = PS->GetAbilitySystemComponent())
		{
			FGameplayCueParameters Cue;
			Cue.Location = Spot;
			Cue.RawMagnitude = HalfHeight;
			TrainerASC->ExecuteGameplayCue(PTTags::GameplayCue_Creature_Evolve, Cue);
		}
		if (UPTGameplayEventSubsystem* Events = UPTGameplayEventSubsystem::Get(&Player))
		{
			FPTEvolvedEvent Evolved;
			Evolved.Creature = Player.GetPawn(); // the creature has no body of its own while it changes: its trainer stands for it
			Evolved.FromSpecies = From->GetPrimaryAssetId();
			Evolved.ToSpecies = To->GetPrimaryAssetId();
			Events->Publish(Evolved);
		}
		if (bIsOut)
		{
			FTimerHandle RevealTimer;
			Player.GetWorldTimerManager().SetTimer(RevealTimer, FTimerDelegate::CreateWeakLambda(&Player, [WeakPlayer = TWeakObjectPtr<APTPlayerController>(&Player), CreatureId]()
			{
				APTPlayerController* Owner = WeakPlayer.Get();
				APTPlayerState* State = Owner ? Owner->GetPlayerState<APTPlayerState>() : nullptr;
				const APTCreatureCharacter* Out = State ? State->GetActivePartner() : nullptr;
				// Only the same body, still out: a creature put away meanwhile simply comes out new next time.
				if (Out && Out->GetRecord() && Out->GetRecord()->InstanceId == CreatureId)
				{
					PTPartner::Recall(*State);
					PTPartner::Release(*Owner, [](EPTReleaseCheck) {}, CreatureId);
				}
			}), FMath::Max(GetDefault<UPTCreatureSettings>()->EvolveRevealSeconds, 0.05f), false);
		}
		OnDone(EPTEvolveResult::Evolved, FromId, ToId);
	}
}

void PTEvolution::TryEvolve(APTPlayerController& Player, const FGuid& ItemInstanceId, const FGuid& CreatureInstanceId,
	TFunction<void(EPTEvolveResult, int32, int32)> OnDone)
{
	APTPlayerState* PS = Player.GetPlayerState<APTPlayerState>();
	UPTCreatureTeamComponent* Team = PS ? PS->GetCreatureTeam() : nullptr;
	UPTInventoryComponent* Inventory = PS ? PS->GetInventory() : nullptr;
	UPTCreatureDataSubsystem* Catalog = UPTCreatureDataSubsystem::Get(&Player);
	if (!Team || !Inventory || !Catalog || !Player.HasAuthority())
	{
		OnDone(EPTEvolveResult::Invalid, 0, 0);
		return;
	}
	// The item: the player's, with it (bag or backpack). No item = an evolution by trainer level alone.
	int32 ItemId = 0;
	if (ItemInstanceId.IsValid())
	{
		const FPTItemInstance* Item = Inventory->FindItem(ItemInstanceId);
		if (!Item || (Item->Location.Kind != EPTContainerKind::Bag && Item->Location.Kind != EPTContainerKind::Backpack))
		{
			OnDone(EPTEvolveResult::Invalid, 0, 0);
			return;
		}
		ItemId = Item->ItemId;
	}
	// The candidates: the one named, else the creature that is out first, then the team in order.
	TArray<FPTCreatureInstance> Candidates;
	if (CreatureInstanceId.IsValid())
	{
		const FPTCreatureInstance* Named = Team->FindRecord(CreatureInstanceId);
		if (!Named && PS->GetCreatureDepot())
		{
			Named = PS->GetCreatureDepot()->FindRecord(CreatureInstanceId);
		}
		if (!Named)
		{
			OnDone(EPTEvolveResult::Invalid, 0, 0);
			return;
		}
		Candidates.Add(*Named);
	}
	else
	{
		Candidates = Team->GetRecords();
		const APTCreatureCharacter* Partner = PS->GetActivePartner();
		const FGuid OutId = Partner && Partner->GetRecord() ? Partner->GetRecord()->InstanceId : FGuid();
		Candidates.StableSort([&OutId](const FPTCreatureInstance& A, const FPTCreatureInstance& B) { return A.InstanceId == OutId && B.InstanceId != OutId; });
	}
	if (Candidates.IsEmpty())
	{
		OnDone(EPTEvolveResult::NothingToEvolve, 0, 0);
		return;
	}
	TArray<int32> SpeciesIds;
	for (const FPTCreatureInstance& Candidate : Candidates)
	{
		SpeciesIds.AddUnique(Candidate.SpeciesId);
	}
	const TWeakObjectPtr<APTPlayerController> WeakPlayer(&Player);
	Catalog->RequestSpecies(SpeciesIds, [WeakPlayer, Candidates, ItemInstanceId, ItemId, OnDone]()
	{
		APTPlayerController* Controller = WeakPlayer.Get();
		UPTCreatureDataSubsystem* Loaded = Controller ? UPTCreatureDataSubsystem::Get(Controller) : nullptr;
		const APTPlayerState* State = Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
		if (!Loaded || !State)
		{
			return; // the player left
		}
		// The first candidate this evolves; one that already meets level and growth goes before one that does not.
		const FPTCreatureInstance* Chosen = nullptr;
		const FPTEvolution* ChosenEvolution = nullptr;
		bool bChosenAllowed = false;
		const UPTGrowthSettings* Growth = GetDefault<UPTGrowthSettings>();
		for (const FPTCreatureInstance& Candidate : Candidates)
		{
			const UPTSpeciesData* Species = Loaded->FindLoadedSpecies(Candidate.SpeciesId);
			const FPTEvolution* Evolution = Species ? PTEvolution::FindEvolution(*Species, ItemId) : nullptr;
			if (!Evolution)
			{
				continue;
			}
			const int32 TargetStage = GetDefault<UPTDexSettings>()->GetStage(Evolution->ToSpeciesId);
			const bool bAllowed = State->GetTrainerLevel() >= Evolution->MinTrainerLevel
				&& PTGrowth::CanEvolve(Candidate.GrowthStep, TargetStage, Growth->EvolveSteps, Growth->bEvolutionNeedsGrowth);
			if (!Chosen || (bAllowed && !bChosenAllowed))
			{
				Chosen = &Candidate;
				ChosenEvolution = Evolution;
				bChosenAllowed = bAllowed;
			}
		}
		if (!Chosen)
		{
			OnDone(EPTEvolveResult::NothingToEvolve, Candidates[0].SpeciesId, 0);
			return;
		}
		const FGuid CreatureId = Chosen->InstanceId;
		Loaded->RequestSpecies({ static_cast<int32>(ChosenEvolution->ToSpeciesId) }, [WeakPlayer, ItemInstanceId, CreatureId, ItemId, OnDone]()
		{
			if (APTPlayerController* Ready = WeakPlayer.Get())
			{
				Finish(*Ready, ItemInstanceId, CreatureId, ItemId, OnDone);
			}
		});
	});
}
