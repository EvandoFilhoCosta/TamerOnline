// Copyright TamerOnline. All Rights Reserved.

#include "Creatures/PTCapture.h"
#include "Quests/PTQuests.h"
#include "Creatures/PTCreatureVariants.h"
#include "AbilitySystemComponent.h"
#include "Characters/PTCreatureCharacter.h"
#include "Combat/PTCombatLibrary.h"
#include "Combat/PTStatus.h"
#include "Dungeons/PTDungeon.h"
#include "Components/CapsuleComponent.h"
#include "Creatures/PTCreatureSettings.h"
#include "Creatures/PTCreatureStats.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Creatures/PTSpeciesData.h"
#include "Events/PTGameplayEventSubsystem.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "Interaction/PTInteractionSettings.h"
#include "Items/PTLootSubsystem.h"
#include "Items/PTInventoryComponent.h"
#include "Items/PTItemCatalog.h"
#include "PTGameplay.h"
#include "PTGameplayTags.h"
#include "Systems/PTRandomSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "TimerManager.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
#if !UE_BUILD_SHIPPING
	// Debug (server): every throw ends this way, whatever the roll says. A staff player sets its own with PTForceCapture.
	TAutoConsoleVariable<int32> CVarForceCapture(TEXT("PT.Capture.ForceResult"), 0,
		TEXT("Server, debug: 0 = roll as usual, 1 = every capture succeeds, 2 = every capture fails."), ECVF_Cheat);
#endif
}

float PTCapture::Chance(const FPTCaptureOdds& Odds, const UPTCreatureSettings& Settings)
{
	// The modifiers the book's formula does not have are neutral (1) by default: a ball only reaches a fainted body.
	const float Health = FMath::Lerp(Settings.CaptureLowHealthMultiplier, 1.f, FMath::Clamp(Odds.HealthFraction, 0.f, 1.f));
	const float Raw = Odds.SpeciesRate * Odds.BallMultiplier * (Odds.bShiny ? Settings.CaptureShinyMultiplier : 1.f)
		* Settings.CaptureTrainerBonus * Health * (Odds.bHasStatus ? Settings.CaptureStatusMultiplier : 1.f);
	return FMath::Clamp(Raw, Settings.CaptureMinChance, FMath::Max(Settings.CaptureMinChance, Settings.CaptureMaxChance));
}

EPTCaptureResult PTCapture::Check(const FPTCaptureRequest& Request)
{
	if (Request.SecondsSinceLastThrow < Request.Cooldown)
	{
		return EPTCaptureResult::OnCooldown;
	}
	if (!Request.bBodyExists)
	{
		return EPTCaptureResult::NoBody; // it was removed while the request travelled
	}
	if (!Request.bWildBody || !Request.bHasBall)
	{
		return EPTCaptureResult::Invalid;
	}
	if (!Request.bCapturable)
	{
		return EPTCaptureResult::NotCapturable;
	}
	if (Request.bBeingCaptured)
	{
		return EPTCaptureResult::Busy;
	}
	if (!Request.bOpenToPlayer)
	{
		return EPTCaptureResult::NotYours;
	}
	if (Request.Distance > Request.Range)
	{
		return EPTCaptureResult::TooFar;
	}
	if (Request.MaxHeightDelta > 0.f && FMath::Abs(Request.HeightDelta) > Request.MaxHeightDelta)
	{
		return EPTCaptureResult::OtherLevel;
	}
	if (!Request.bInSight)
	{
		return EPTCaptureResult::NotInSight;
	}
	return Request.bHasRoom ? EPTCaptureResult::Ok : EPTCaptureResult::NoRoom;
}

bool PTCapture::IsBodyOpenTo(bool bHasOwner, bool bIsOwner, double Now, double OpenTime)
{
	return !bHasOwner || bIsOwner || Now >= OpenTime;
}

EPTPotentialTier PTCapture::PickPotential(TConstArrayView<float> Weights, float Value)
{
	const int32 Index = PTRandom::PickIndex(Weights, Value);
	return Index == INDEX_NONE ? EPTPotentialTier::Regular
		: static_cast<EPTPotentialTier>(FMath::Min(Index, static_cast<int32>(EPTPotentialTier::Count) - 1));
}

float PTCapture::SequenceSeconds(int32 Shakes, const UPTCreatureSettings& Settings)
{
	return Settings.BallThrowSeconds + Settings.CaptureAbsorbSeconds + FMath::Max(Shakes, 0) * Settings.CaptureShakeSeconds;
}

FPTCreatureInstance PTCapture::MakeRecord(const UPTSpeciesData& Species, TConstArrayView<EPTPotentialTier> Potential, int32 BallItemId, bool bShiny, const FDateTime& Now)
{
	FPTCreatureInstance Record = PTCreatureStats::MakeNewRecord(Species, EPTPotentialTier::Regular, EPTCreatureOrigin::Capture);
	for (int32 Stat = 0; Stat < static_cast<int32>(EPTPotentialStat::Count); ++Stat)
	{
		Record.Potential[Stat] = Potential.IsValidIndex(Stat) ? Potential[Stat] : EPTPotentialTier::Regular;
	}
	// The potential changes the maximums: a caught creature arrives with its bars full.
	PTCreatureStats::ComputeMaxVitals(Species, Record, Record.CurrentHP, Record.CurrentMP);
	Record.bShiny = bShiny;
	Record.BallType = BallItemId;
	Record.CaughtAt = Now;
	Record.Binding = EPTBinding::Free;
	return Record;
}

UPTCaptureSubsystem* UPTCaptureSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UPTCaptureSubsystem>() : nullptr;
}

bool UPTCaptureSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPTCaptureSubsystem::SetForcedResult(const APlayerController& Player, int32 Forced)
{
	ForcedResults.Add(&Player, FMath::Clamp(Forced, 0, 2));
}

EPTCaptureResult UPTCaptureSubsystem::TryCapture(APTPlayerController& Player, APTCreatureCharacter* Body, const FGuid& BallInstanceId)
{
	UWorld* World = GetWorld();
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	APTPlayerState* PS = Player.GetPlayerState<APTPlayerState>();
	const APawn* Trainer = Player.GetPawn();
	UPTInventoryComponent* Inventory = PS ? PS->GetInventory() : nullptr;
	const UPTItemSubsystem* Items = UPTItemSubsystem::Get(this);
	UPTRandomSubsystem* Random = UPTRandomSubsystem::Get(this);
	if (!World || World->GetNetMode() == NM_Client || !Trainer || !Inventory || !Items || !Random || UPTCombatLibrary::IsDead(Trainer))
	{
		return EPTCaptureResult::NoBody; // no body to throw from: nothing happens
	}

	// The facts, from the server's own state; the client only said which body and which ball.
	const double Now = World->GetTimeSeconds();
	const double* Last = LastThrow.Find(&Player);
	const FPTItemInstance* Ball = Inventory->FindItem(BallInstanceId);
	const FPTItemDefinition* BallDef = Ball ? Items->FindItem(Ball->ItemId) : nullptr;
	const UPTCreatureTeamComponent* Team = PS->GetCreatureTeam();
	const UPTCreatureTeamComponent* Depot = PS->GetCreatureDepot();
	FPTCaptureRequest Request;
	Request.SecondsSinceLastThrow = Last ? Now - *Last : 1000.0;
	Request.Cooldown = Settings->CaptureCooldown;
	Request.bBodyExists = IsValid(Body);
	Request.bHasBall = BallDef && BallDef->IsBall() && (Ball->Location.Kind == EPTContainerKind::Bag || Ball->Location.Kind == EPTContainerKind::Backpack);
	Request.bHasRoom = (Team && Team->Num() < Team->GetCapacity()) || (Depot && Depot->Num() < Depot->GetCapacity());
	Request.Range = Settings->CaptureRange + GetDefault<UPTInteractionSettings>()->ServerRangeTolerance;
	if (Request.bBodyExists)
	{
		Request.bWildBody = Body->IsBody() && Body->GetSpecies() != nullptr;
		// No capture inside a dungeon (ADR-034): a player in a run can't catch anything, its bodies or any other.
		const UPTDungeonSubsystem* Dungeons = UPTDungeonSubsystem::Get(this);
		Request.bCapturable = (!Body->GetSpecies() || Body->GetSpecies()->CanBeCaught()) && PTCreatureVariants::IsCapturable(Body->GetVariant())
			&& !(Dungeons && Dungeons->IsRunning(&Player));
		Request.bBeingCaptured = Body->IsBeingCaptured();
		Request.bOpenToPlayer = Body->IsBodyCaptureOpenTo(PS);
		Request.Distance = FVector::Dist(Trainer->GetActorLocation(), Body->GetActorLocation());
		// The same level and a clear way (the owner, 18/10): not from the top of a cliff, not through a wall.
		Request.HeightDelta = Body->GetActorLocation().Z - Trainer->GetActorLocation().Z;
		Request.MaxHeightDelta = Settings->CaptureMaxHeightDelta;
		FCollisionQueryParams Sight(SCENE_QUERY_STAT(PTCaptureSight), false, Trainer);
		Sight.AddIgnoredActor(Body);
		if (AActor* Partner = PS->GetActivePartner())
		{
			Sight.AddIgnoredActor(Partner);
		}
		const FVector Eye = Trainer->GetActorLocation() + FVector(0.f, 0.f, Settings->CaptureSightHeight);
		const FVector Aim = Body->GetActorLocation() + FVector(0.f, 0.f, Settings->CaptureSightHeight * 0.5f);
		Request.bInSight = !World->LineTraceTestByChannel(Eye, Aim, ECC_Visibility, Sight);
	}
	const EPTCaptureResult Verdict = PTCapture::Check(Request);
	if (Verdict == EPTCaptureResult::Invalid)
	{
		// Which fact failed (the Reject that follows says only "body or ball").
		UE_LOG(LogPTGameplay, Warning, TEXT("Capture: %s refused for %s: body %s (is a body %d, species %d), ball %s (found %d, item %d, a ball %d, where %d)"),
			*GetNameSafe(Body), *PS->GetPlayerName(), Request.bWildBody ? TEXT("ok") : TEXT("NOT OK"),
			Request.bBodyExists && Body->IsBody() ? 1 : 0, Request.bBodyExists && Body->GetSpecies() ? 1 : 0,
			Request.bHasBall ? TEXT("ok") : TEXT("NOT OK"), Ball ? 1 : 0, Ball ? Ball->ItemId : 0, BallDef && BallDef->IsBall() ? 1 : 0,
			Ball ? static_cast<int32>(Ball->Location.Kind) : -1);
	}
	if (Verdict != EPTCaptureResult::Ok)
	{
		return Verdict;
	}

	// The ball is consumed whatever happens next (Vol. 2 ch. 11.1).
	const UPTSpeciesData* Species = Body->GetSpecies();
	const int32 BallItemId = BallDef->ItemId;
	const bool bShiny = Body->IsShiny();
	FPTCaptureOdds Odds;
	Odds.SpeciesRate = Species->CatchRate;
	Odds.BallMultiplier = BallDef->BallMultiplier;
	Odds.bShiny = bShiny; // much harder to catch (CaptureShinyMultiplier)
	if (const UAbilitySystemComponent* ASC = Body->GetAbilitySystemComponent())
	{
		Odds.bHasStatus = ASC->HasAnyMatchingGameplayTags(PTStatus::GetAll());
	}
	if (Inventory->RemoveItem(BallInstanceId, 1) != EPTItemResult::Ok)
	{
		return EPTCaptureResult::Invalid;
	}
	LastThrow.Add(&Player, Now);

	// Decided now, on the server; what the clients see afterwards is only the sequence.
	const float Chance = PTCapture::Chance(Odds, *Settings);
	const FString Subject = FString::Printf(TEXT("%s, %s (species %d), ball %d"), *PS->GetPlayerName(), *Body->GetName(), Body->GetSpeciesId(), BallItemId);
	bool bSuccess = Random->RollChance(TEXT("Capture.Chance"), Chance, Subject);
#if !UE_BUILD_SHIPPING
	const int32 PlayerForced = ForcedResults.FindRef(&Player);
	const int32 Forced = PlayerForced != 0 ? PlayerForced : CVarForceCapture.GetValueOnGameThread();
	if (Forced == 1 || Forced == 2)
	{
		bSuccess = Forced == 1;
		UE_LOG(LogPTGameplay, Log, TEXT("Capture: %s: the result was FORCED to %s (debug)"), *Subject, bSuccess ? TEXT("success") : TEXT("failure"));
	}
#endif
	// The shakes are cosmetic: a capture always shakes to the end, a failure breaks somewhere before it.
	const int32 Shakes = bSuccess ? Settings->CaptureMaxShakes : FMath::RandRange(1, FMath::Max(Settings->CaptureMaxShakes - 1, 1));
	Body->SetBeingCaptured(true);
	// One chance (captura.md 8): the ball gives up the loot, win or lose.
	if (UPTLootSubsystem* Loot = UPTLootSubsystem::Get(this))
	{
		Loot->DropLoot(*Body);
	}
	if (UAbilitySystemComponent* TrainerASC = PS->GetAbilitySystemComponent())
	{
		FGameplayCueParameters Parameters;
		Parameters.Location = Body->GetActorLocation();
		Parameters.RawMagnitude = Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		Parameters.NormalizedMagnitude = static_cast<float>(Shakes);
		Parameters.GameplayEffectLevel = bSuccess ? 1 : 0;
		TrainerASC->ExecuteGameplayCue(PTTags::GameplayCue_Capture_Throw, Parameters);
	}
	UE_LOG(LogPTGameplay, Log, TEXT("Capture: %s: chance %.3f (species %.2f x ball %.2f%s): %s, %d shakes"), *Subject, Chance, Odds.SpeciesRate,
		Odds.BallMultiplier, bShiny ? TEXT(" x shiny") : TEXT(""), bSuccess ? TEXT("caught") : TEXT("the ball breaks"), Shakes);

	FTimerHandle Timer;
	World->GetTimerManager().SetTimer(Timer, FTimerDelegate::CreateWeakLambda(this,
		[this, WeakPlayer = TWeakObjectPtr<APTPlayerController>(&Player), WeakBody = TWeakObjectPtr<APTCreatureCharacter>(Body),
			StrongSpecies = TStrongObjectPtr<const UPTSpeciesData>(Species), BallItemId, bShiny, bSuccess]()
		{
			Finish(WeakPlayer, WeakBody, StrongSpecies.Get(), BallItemId, bShiny, bSuccess);
		}), FMath::Max(PTCapture::SequenceSeconds(Shakes, *Settings), UE_KINDA_SMALL_NUMBER), false);
	return EPTCaptureResult::Ok;
}

void UPTCaptureSubsystem::Finish(TWeakObjectPtr<APTPlayerController> Player, TWeakObjectPtr<APTCreatureCharacter> Body, const UPTSpeciesData* Species, int32 BallItemId, bool bShiny, bool bSuccess)
{
	APTCreatureCharacter* BodyActor = Body.Get();
	if (BodyActor)
	{
		BodyActor->SetBeingCaptured(false);
	}
	APTPlayerController* Controller = Player.Get();
	APTPlayerState* PS = Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
	if (!PS || !Species)
	{
		// The player left during the sequence: the ball is gone and so is the body (there is no second ball).
		if (BodyActor)
		{
			BodyActor->Destroy();
		}
		return;
	}
	if (!bSuccess)
	{
		// One chance (captura.md 8): the creature got away; the body is removed.
		Controller->ClientCaptureResult(EPTCaptureResult::Failed, Species->SpeciesId);
		if (BodyActor)
		{
			UE_LOG(LogPTGameplay, Log, TEXT("Capture: %s is gone after the ball broke"), *BodyActor->GetName());
			BodyActor->Destroy();
		}
		return;
	}

	// The potential of every stat is rolled and logged (F15): a Perfect one can be explained afterwards.
	const UPTCreatureSettings* Settings = GetDefault<UPTCreatureSettings>();
	UPTRandomSubsystem* Random = UPTRandomSubsystem::Get(this);
	TArray<EPTPotentialTier> Potential;
	for (int32 Stat = 0; Stat < static_cast<int32>(EPTPotentialStat::Count); ++Stat)
	{
		const int32 Index = Random ? Random->RollWeighted(TEXT("Capture.Potential"), Settings->CapturePotentialWeights,
			FString::Printf(TEXT("%s, species %d, stat %d"), *PS->GetPlayerName(), Species->SpeciesId, Stat)) : INDEX_NONE;
		Potential.Add(Index == INDEX_NONE ? EPTPotentialTier::Regular : static_cast<EPTPotentialTier>(FMath::Min(Index, static_cast<int32>(EPTPotentialTier::Count) - 1)));
	}
	const FPTCreatureInstance Record = PTCapture::MakeRecord(*Species, Potential, BallItemId, bShiny, FDateTime::UtcNow());

	// The team first; the seventh goes to the creature depot (Vol. 2 ch. 11.1).
	EPTCaptureResult Result = EPTCaptureResult::Captured;
	UPTCreatureTeamComponent* Team = PS->GetCreatureTeam();
	if (!Team || Team->AddCreature(Record) != EPTTeamAddResult::Added)
	{
		UPTCreatureTeamComponent* Depot = PS->GetCreatureDepot();
		if (!Depot || Depot->AddCreature(Record) != EPTTeamAddResult::Added)
		{
			// Room was checked before the throw; it can only have been taken during the sequence.
			UE_LOG(LogPTGameplay, Warning, TEXT("Capture: %s caught %s but has no room left; the creature is lost"), *PS->GetPlayerName(), *Record.Describe());
			Controller->ClientCaptureResult(EPTCaptureResult::NoRoom, Species->SpeciesId);
			return;
		}
		Result = EPTCaptureResult::CapturedToDepot;
	}
	++CapturedCount;
	PS->GetQuests()->Notify(EPTQuestGoal::Event, TEXT("Capture"));
	// The achievements of one species ("Capture.<SpeciesId>", Tools/unreal/species_achievements.py).
	PS->GetQuests()->Notify(EPTQuestGoal::Event, FName(*FString::Printf(TEXT("Capture.%d"), Species->SpeciesId)));
	UE_LOG(LogPTGameplay, Log, TEXT("Capture: %s caught %s with ball %d (potential %d/%d/%d/%d/%d/%d): %s"), *PS->GetPlayerName(), *Record.Describe(), BallItemId,
		static_cast<int32>(Potential[0]), static_cast<int32>(Potential[1]), static_cast<int32>(Potential[2]), static_cast<int32>(Potential[3]),
		static_cast<int32>(Potential[4]), static_cast<int32>(Potential[5]), Result == EPTCaptureResult::Captured ? TEXT("to the team") : TEXT("to the creature depot"));
	if (UPTGameplayEventSubsystem* Events = UPTGameplayEventSubsystem::Get(this))
	{
		FPTCapturedEvent Captured;
		Captured.Trainer = Controller->GetPawn();
		Captured.Creature = BodyActor;
		Events->Publish(Captured);
	}
	Controller->ClientCaptureResult(Result, Species->SpeciesId);
	if (BodyActor)
	{
		BodyActor->Destroy(); // it is in the ball now
	}
}

int32 PTCapture::PickBallKind(TConstArrayView<int32> OwnedKinds, int32 Selected)
{
	return OwnedKinds.Contains(Selected) ? Selected : (OwnedKinds.IsEmpty() ? 0 : OwnedKinds[0]);
}

int32 PTCapture::NextBallKind(TConstArrayView<int32> OwnedKinds, int32 Current)
{
	if (OwnedKinds.IsEmpty())
	{
		return 0;
	}
	const int32 Index = OwnedKinds.IndexOfByKey(Current);
	return Index == INDEX_NONE ? OwnedKinds[0] : OwnedKinds[(Index + 1) % OwnedKinds.Num()];
}
