// Copyright TamerOnline. All Rights Reserved.

#include "Targeting/PTFocusComponent.h"
#include "Framework/Application/SlateApplication.h"
#include "Materials/MaterialInterface.h"
#include "Interaction/PTInteractableComponent.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "Characters/PTCreatureCharacter.h"
#include "PTGameplayTags.h"
#include "Engine/StreamableManager.h"
#include "Engine/AssetManager.h"
#include "Camera/CameraComponent.h"
#include "Characters/PTTrainerCharacter.h"
#include "Targeting/PTFocusMath.h"
#include "Targeting/PTFocusSubsystem.h"
#include "Combat/PTCombatLibrary.h"
#include "Interaction/PTInteractionChecks.h"
#include "Interaction/PTInteractionSettings.h"
#include "PTGameplay.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

namespace PTFocusComponentPrivate
{
	TAutoConsoleVariable<bool> CVarFocusDebug(
		TEXT("pt.Focus.Debug"),
		false,
		TEXT("Logs what the local focus sees, once per second: every candidate with its distance, range, score and line of sight."),
		ECVF_Cheat);

	FPTFocusRules RulesFromSettings()
	{
		const UPTInteractionSettings* Settings = GetDefault<UPTInteractionSettings>();
		FPTFocusRules Rules;
		Rules.FrontConeHalfAngleDeg = Settings->FrontConeHalfAngle;
		Rules.CloseRadius = Settings->CloseRadius;
		Rules.AnglePenalty = Settings->AnglePenalty;
		Rules.SwitchMargin = Settings->SwitchMargin;
		return Rules;
	}
}

UPTFocusComponent::UPTFocusComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(false);
}

APlayerController* UPTFocusComponent::GetLocalController() const
{
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	return PC && PC->IsLocalController() ? PC : nullptr;
}

void UPTFocusComponent::Start()
{
	UWorld* World = GetWorld();
	if (!World || !GetLocalController() || UpdateTimer.IsValid())
	{
		return;
	}
	const float Interval = GetDefault<UPTInteractionSettings>()->FocusInterval;
	World->GetTimerManager().SetTimer(UpdateTimer, this, &ThisClass::UpdateFocus, Interval, /*bLoop*/ true);
}

void UPTFocusComponent::Stop()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(UpdateTimer);
	}
	ClearAll();
}

void UPTFocusComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Stop();
	Super::EndPlay(EndPlayReason);
}

UObject* UPTFocusComponent::GetFocus(EPTFocusChannel Channel) const
{
	return Channel < EPTFocusChannel::Count ? Focus[static_cast<int32>(Channel)].Get() : nullptr;
}

UObject* UPTFocusComponent::GetHovered(EPTFocusChannel Channel) const
{
	return Channel < EPTFocusChannel::Count ? Hovered[static_cast<int32>(Channel)].Get() : nullptr;
}

void UPTFocusComponent::RefreshNow()
{
	UpdateFocus();
}

bool UPTFocusComponent::HasLineOfSightTo(const APawn& Pawn, const IPTFocusCandidate& Candidate) const
{
	return !Candidate.NeedsLineOfSight()
		|| PTInteraction::HasLineOfSight(GetWorld(), Pawn.GetPawnViewLocation(), Candidate.GetFocusLocation(), &Pawn, Candidate.GetFocusActor());
}

TArray<UPTFocusComponent::FScoredCandidate> UPTFocusComponent::GatherScored(EPTFocusChannel Channel, const APlayerController& Player, const APawn& Pawn) const
{
	TArray<FScoredCandidate> Scored;
	UPTFocusSubsystem* Registry = UWorld::GetSubsystem<UPTFocusSubsystem>(GetWorld());
	if (!Registry)
	{
		return Scored;
	}
	const FPTFocusRules Rules = PTFocusComponentPrivate::RulesFromSettings();
	const FVector Origin = Pawn.GetActorLocation();
	const FVector Forward = Pawn.GetActorForwardVector();
	for (IPTFocusCandidate* Candidate : Registry->GetCandidates(Channel))
	{
		if (!Candidate->IsFocusableBy(Player))
		{
			continue;
		}
		const float Score = PTFocusMath::Score(Origin, Forward, Candidate->GetFocusLocation(), Candidate->GetFocusRange(), Rules);
		if (Score >= 0.f)
		{
			Scored.Add({ Cast<UObject>(Candidate), Candidate, Score });
		}
	}
	Scored.Sort([](const FScoredCandidate& A, const FScoredCandidate& B) { return A.Score < B.Score; });
	return Scored;
}

void UPTFocusComponent::UpdateFocus()
{
	const APlayerController* PC = GetLocalController();
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	UPTFocusSubsystem* Registry = UWorld::GetSubsystem<UPTFocusSubsystem>(GetWorld());
	// No body, or a dead one: nothing to focus (Fainted joins here in Vol. 2).
	if (!Pawn || !Registry || UPTCombatLibrary::IsDead(Pawn))
	{
		ClearAll();
		return;
	}

	const UPTInteractionSettings* Settings = GetDefault<UPTInteractionSettings>();
	const FPTFocusRules Rules = PTFocusComponentPrivate::RulesFromSettings();
	if (PTFocusComponentPrivate::CVarFocusDebug.GetValueOnGameThread())
	{
		LogDebugState(*PC, *Pawn, Rules);
	}

	// The mouse cursor, only while it is shown (keyboard and mouse).
	const AActor* HoverActor = nullptr;
	if (PC->ShouldShowMouseCursor())
	{
		FHitResult Hit;
		if (PC->GetHitResultUnderCursor(ECC_Visibility, false, Hit))
		{
			HoverActor = Hit.GetActor();
		}
	}

	for (const EPTFocusChannel Channel : TEnumRange<EPTFocusChannel>())
	{
		const int32 Index = static_cast<int32>(Channel);

		// Hover: any focusable candidate of the hovered actor, in range or not (a click walks to it).
		IPTFocusCandidate* Hover = nullptr;
		if (HoverActor)
		{
			for (IPTFocusCandidate* Candidate : Registry->GetCandidates(Channel))
			{
				if (Candidate->GetFocusActor() == HoverActor && Candidate->IsFocusableBy(*PC))
				{
					Hover = Candidate;
					break;
				}
			}
		}
		Hovered[Index] = Cast<UObject>(Hover);

		// A hovered candidate in range and in sight wins outright.
		if (Hover && FVector::Dist(Pawn->GetActorLocation(), Hover->GetFocusLocation()) <= Hover->GetFocusRange() && HasLineOfSightTo(*Pawn, *Hover))
		{
			SetFocus(Channel, Cast<UObject>(Hover), false);
			continue;
		}

		const TArray<FScoredCandidate> Scored = GatherScored(Channel, *PC, *Pawn);

		// The current focus: still valid (scored and in sight)?
		UObject* Current = Focus[Index].Get();
		float CurrentScore = -1.f;
		if (const FScoredCandidate* Entry = Scored.FindByPredicate([Current](const FScoredCandidate& S) { return S.Object == Current; }))
		{
			CurrentScore = HasLineOfSightTo(*Pawn, *Entry->Candidate) ? Entry->Score : -1.f;
		}
		if (bManualFocus[Index] && CurrentScore >= 0.f)
		{
			continue; // the player's pick stays while it is valid
		}

		// The best candidate in sight, trying at most MaxLineOfSightChecks traces.
		const FScoredCandidate* Best = nullptr;
		int32 Traces = 0;
		for (const FScoredCandidate& Entry : Scored)
		{
			if (Entry.Object == Current && CurrentScore >= 0.f)
			{
				Best = &Entry;
				break;
			}
			if (Entry.Candidate->NeedsLineOfSight() && ++Traces > Settings->MaxLineOfSightChecks)
			{
				break;
			}
			if (HasLineOfSightTo(*Pawn, *Entry.Candidate))
			{
				Best = &Entry;
				break;
			}
		}

		const float BestScore = Best ? Best->Score : -1.f;
		if (PTFocusMath::ShouldSwitch(CurrentScore, BestScore, Rules.SwitchMargin))
		{
			SetFocus(Channel, Best ? Best->Object : nullptr, false);
		}
	}
	ApplyCursor();
}

void UPTFocusComponent::CycleFocus(EPTFocusChannel Channel)
{
	const APlayerController* PC = GetLocalController();
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (!Pawn || Channel >= EPTFocusChannel::Count || UPTCombatLibrary::IsDead(Pawn))
	{
		return;
	}
	TArray<UObject*> InSight;
	for (const FScoredCandidate& Entry : GatherScored(Channel, *PC, *Pawn))
	{
		if (HasLineOfSightTo(*Pawn, *Entry.Candidate))
		{
			InSight.Add(Entry.Object);
		}
	}
	const int32 Next = PTFocusMath::NextInCycle(InSight, GetFocus(Channel));
	if (Next != INDEX_NONE)
	{
		SetFocus(Channel, InSight[Next], true);
	}
}

void UPTFocusComponent::LogDebugState(const APlayerController& Player, const APawn& Pawn, const FPTFocusRules& Rules)
{
	const double Now = GetWorld()->GetRealTimeSeconds();
	if (Now - LastDebugLogTime < 1.0)
	{
		return;
	}
	LastDebugLogTime = Now;

	UPTFocusSubsystem* Registry = UWorld::GetSubsystem<UPTFocusSubsystem>(GetWorld());
	for (const EPTFocusChannel Channel : TEnumRange<EPTFocusChannel>())
	{
		const TArray<IPTFocusCandidate*> Candidates = Registry ? Registry->GetCandidates(Channel) : TArray<IPTFocusCandidate*>();
		UE_LOG(LogPTGameplay, Log, TEXT("Focus[%s] %s: pawn at %s facing %s, cursor %s, %d candidates, focus %s"),
			*UEnum::GetValueAsString(Channel), *Player.GetName(), *Pawn.GetActorLocation().ToCompactString(),
			*Pawn.GetActorForwardVector().ToCompactString(), Player.ShouldShowMouseCursor() ? TEXT("on") : TEXT("off"),
			Candidates.Num(), *GetNameSafe(GetFocus(Channel)));
		for (const IPTFocusCandidate* Candidate : Candidates)
		{
			const FVector Location = Candidate->GetFocusLocation();
			UE_LOG(LogPTGameplay, Log, TEXT("  %s at %s: distance %.0f, range %.0f, score %.0f, focusable %d, sight %d"),
				*GetNameSafe(Candidate->GetFocusActor()), *Location.ToCompactString(), FVector::Dist(Pawn.GetActorLocation(), Location),
				Candidate->GetFocusRange(), PTFocusMath::Score(Pawn.GetActorLocation(), Pawn.GetActorForwardVector(), Location, Candidate->GetFocusRange(), Rules),
				Candidate->IsFocusableBy(Player) ? 1 : 0, HasLineOfSightTo(Pawn, *Candidate) ? 1 : 0);
		}
	}
}

void UPTFocusComponent::SetFocus(EPTFocusChannel Channel, UObject* NewFocus, bool bManual)
{
	const int32 Index = static_cast<int32>(Channel);
	bManualFocus[Index] = bManual && NewFocus;
	UObject* Old = Focus[Index].Get();
	if (Old == NewFocus)
	{
		return;
	}
	UE_LOG(LogPTGameplay, Verbose, TEXT("%s: focus[%s] %s -> %s"), *GetNameSafe(GetOwner()), *UEnum::GetValueAsString(Channel),
		*GetNameSafe(Old), *GetNameSafe(NewFocus));
	Focus[Index] = NewFocus;
	OnFocusChanged.Broadcast(Channel, Old, NewFocus);
}

void UPTFocusComponent::ClearAll()
{
	for (const EPTFocusChannel Channel : TEnumRange<EPTFocusChannel>())
	{
		Hovered[static_cast<int32>(Channel)].Reset();
		SetFocus(Channel, nullptr, false);
	}
	ApplyCursor();
}

void UPTFocusComponent::UpdateHighlight()
{
	EnsureOutlinePostProcess();
	const APlayerController* PC = GetLocalController();
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	UPTFocusSubsystem* Registry = UWorld::GetSubsystem<UPTFocusSubsystem>(GetWorld());
	for (const EPTFocusChannel Channel : TEnumRange<EPTFocusChannel>())
	{
		const int32 Index = static_cast<int32>(Channel);
		TArray<UObject*> Wanted;
		if (UObject* Hover = Hovered[Index].Get())
		{
			Wanted.Add(Hover); // the mouse's pick, in range or not
		}
		if (Channel == EPTFocusChannel::Interact && PC && Pawn && Registry && !UPTCombatLibrary::IsDead(Pawn))
		{
			// The user's night block 5: every usable thing within its range shows (ADR-020), plus the focused one.
			for (IPTFocusCandidate* Candidate : Registry->GetCandidates(Channel))
			{
				if (Candidate->IsFocusableBy(*PC) && FVector::Dist(Pawn->GetActorLocation(), Candidate->GetFocusLocation()) <= Candidate->GetFocusRange())
				{
					Wanted.AddUnique(Cast<UObject>(Candidate));
				}
			}
			if (UObject* Focused = Focus[Index].Get())
			{
				Wanted.AddUnique(Focused);
			}
		}
		// ADR-013: a target is lit only while hovered; the selection ring marks the chosen one.
		for (const TWeakObjectPtr<UObject>& Old : Highlighted[Index])
		{
			if (IPTFocusCandidate* OldCandidate = Cast<IPTFocusCandidate>(Old.Get()); OldCandidate && !Wanted.Contains(Old.Get()))
			{
				OldCandidate->SetFocusHighlight(false);
			}
		}
		TArray<TWeakObjectPtr<UObject>> Now;
		for (UObject* Object : Wanted)
		{
			const bool bWasLit = Highlighted[Index].ContainsByPredicate([Object](const TWeakObjectPtr<UObject>& Old) { return Old.Get() == Object; });
			if (IPTFocusCandidate* NewCandidate = Cast<IPTFocusCandidate>(Object); NewCandidate && !bWasLit)
			{
				NewCandidate->SetFocusHighlight(true);
			}
			Now.Add(Object);
		}
		Highlighted[Index] = MoveTemp(Now);
	}
}

void UPTFocusComponent::EnsureOutlinePostProcess()
{
	const APTPlayerController* PC = Cast<APTPlayerController>(GetLocalController());
	APTTrainerCharacter* Body = PC ? PC->GetTrainerBody() : nullptr;
	if (!Body || OutlinePawn.Get() == Body || !PTInteraction::UseOutline(GetWorld()) || OutlineHandle.IsValid())
	{
		return;
	}
	const TSoftObjectPtr<UMaterialInterface> Material = GetDefault<UPTInteractionSettings>()->OutlineMaterial;
	OutlineHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(Material.ToSoftObjectPath(),
		FStreamableDelegate::CreateWeakLambda(this, [this, WeakBody = TWeakObjectPtr<APTTrainerCharacter>(Body), Material]()
		{
			OutlineHandle.Reset();
			APTTrainerCharacter* Loaded = WeakBody.Get();
			UMaterialInterface* Outline = Material.Get();
			if (Loaded && Outline && Loaded->GetCamera())
			{
				Loaded->GetCamera()->PostProcessSettings.AddBlendable(Outline, 1.f);
				OutlinePawn = Loaded;
			}
		}));
}

EPTCursor UPTFocusComponent::PickCursor(bool bOverTarget, bool bPartnerOut, bool bOverUsable, bool bUsableIsTalk, bool bUsableIsBody, bool bHasBall)
{
	if (bOverTarget)
	{
		return bPartnerOut ? EPTCursor::Attack : EPTCursor::Blocked;
	}
	if (!bOverUsable)
	{
		return EPTCursor::Default;
	}
	return bUsableIsTalk ? EPTCursor::Talk : (bUsableIsBody && bHasBall ? EPTCursor::Capture : EPTCursor::Take);
}

void UPTFocusComponent::ApplyCursor()
{
	UpdateHighlight();
	APlayerController* PC = GetLocalController();
	if (!PC)
	{
		return;
	}
	// Each cursor of the pack sits on one engine cursor slot (DefaultEngine.ini HardwareCursors): Crosshairs the sword,
	// SlashedCircle "blocked", Hand "take", GrabHand "talk", EyeDropper the ball.
	const bool bOverTarget = Hovered[static_cast<int32>(EPTFocusChannel::Target)].IsValid();
	const UPTInteractableComponent* Usable = Cast<UPTInteractableComponent>(Hovered[static_cast<int32>(EPTFocusChannel::Interact)].Get());
	const bool bOverUsable = Hovered[static_cast<int32>(EPTFocusChannel::Interact)].IsValid();
	const APTPlayerController* Owner = Cast<APTPlayerController>(PC);
	const APTPlayerState* OwnerState = Owner ? Owner->GetPlayerState<APTPlayerState>() : nullptr;
	const APTCreatureCharacter* UsableBody = Usable ? Cast<APTCreatureCharacter>(Usable->GetOwner()) : nullptr;
	EMouseCursor::Type Wanted = PC->DefaultMouseCursor.GetValue();
	switch (PickCursor(bOverTarget, OwnerState && OwnerState->GetActiveInstanceId().IsValid(), bOverUsable,
		Usable && Usable->GetInteractionType() == PTTags::Interaction_Talk, UsableBody && UsableBody->IsBody(), Owner && Owner->GetSelectedBallKind() > 0))
	{
	case EPTCursor::Attack: Wanted = EMouseCursor::Crosshairs; break;
	case EPTCursor::Blocked: Wanted = EMouseCursor::SlashedCircle; break;
	case EPTCursor::Take: Wanted = EMouseCursor::Hand; break;
	case EPTCursor::Talk: Wanted = EMouseCursor::GrabHand; break;
	case EPTCursor::Capture: Wanted = EMouseCursor::EyeDropper; break;
	default: break;
	}
	if (Owner && Owner->IsAimingBall())
	{
		Wanted = EMouseCursor::EyeDropper; // the ball's aim: the ball cursor everywhere until the click
	}
	else if (Owner && Owner->IsAimingItem())
	{
		Wanted = EMouseCursor::Crosshairs; // an item from the bag: aimed at the creature that takes it
	}
	if (Wanted == AppliedCursor)
	{
		return;
	}
	AppliedCursor = Wanted;
	PC->CurrentMouseCursor = Wanted;
	// Slate only asks for the cursor when the mouse moves: ask now, so a key (the ball's aim) changes it at once.
	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().QueryCursor();
	}
}
